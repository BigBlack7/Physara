#include "ScreenshotEncoding.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <limits>
#include <span>
#include <string_view>
#include <variant>

#define NOMINMAX
#include <Windows.h>

#include <miniz.h>
#include <tinyexr.h>

namespace Physara::Runtime
{
    /// @brief stb 的 STBIW_ZLIB_COMPRESS 回调. 失败返回空指针, 成功将 malloc 缓冲交给 stb.
    static unsigned char *CompressPng(unsigned char *data, int length, int *outputLength, int quality) noexcept
    {
        // 过滤行总长不超过 64 MiB. 用两段上界避免 miniz 在 Windows 上以 32 位 long 计算 length * 110 溢出.
        auto size = 2 * mz_compressBound((static_cast<mz_ulong>(length) + 1) / 2);
        std::unique_ptr<unsigned char, decltype(&std::free)> output(
            static_cast<unsigned char *>(std::malloc(size)), std::free);
        if (!output || mz_compress2(output.get(), &size, data, static_cast<mz_ulong>(length), quality) != MZ_OK)
        {
            return nullptr;
        }
        *outputLength = static_cast<int>(size);
        return output.release();
    }
}

// stb 负责行过滤和 PNG 容器. miniz 用错误码处理压缩分配失败.
#define STBIW_ZLIB_COMPRESS Physara::Runtime::CompressPng
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

/// @file
/// @brief 将已完成复制的物理 HDR 或 sRGB 存储色编码到本机文件.
/// CPU 作业以文件提交裁决为取消边界.

namespace Physara::Runtime
{
    static constexpr std::size_t EncodedLimit = 128u * 1024 * 1024; // 限制交给文件层的整份编码结果.
    using Encoded = std::variant<std::vector<std::byte>, Core::BoundedText>;

    std::filesystem::path ScreenshotDirectory()
    {
        const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
        if (!length)
        {
            return {};
        }
        std::wstring directory(length, L'\0');
        const auto written = GetEnvironmentVariableW(L"LOCALAPPDATA", directory.data(), length);
        if (!written || written >= length)
        {
            return {};
        }
        directory.resize(written);
        const std::filesystem::path base(directory);
        return base.is_absolute() && base.has_root_name() && base.root_name().native().size() == 2 ?
            base / L"Physara" / L"Screenshots" : std::filesystem::path{};
    }

    std::filesystem::path ScreenshotDestination(const std::filesystem::path &directory,
                                               Editor::ScreenshotActivity request, const Editor::ScreenshotTitle &title)
    {
        const wchar_t *kind = L"FrameOutput";
        const wchar_t *extension = L".png";
        if (request.source == Editor::ScreenshotSource::SceneHdr)
        {
            kind = L"SceneHDR";
            extension = L".exr";
        }
        else if (request.source == Editor::ScreenshotSource::ViewOutput)
        {
            kind = L"ViewOutput";
        }
        // 只清理作品片段. 截短后可能露出尾点或空格, 剔除后为空才使用未命名标记.
        std::wstring work(title.begin(), std::ranges::find(title, L'\0'));
        for (auto &ch : work)
        {
            if (ch < L' ' || std::wstring_view(L"\\/:*?\"<>|").find(ch) != std::wstring_view::npos)
            {
                ch = L'_';
            }
        }
        while (!work.empty() && (work.back() == L'.' || work.back() == L' '))
        {
            work.pop_back();
        }
        if (work.empty())
        {
            work = L"Untitled";
        }
        SYSTEMTIME now{};
        GetLocalTime(&now);
        wchar_t stamp[32]{};
        std::swprintf(stamp, std::size(stamp), L"%04d%02d%02dT%02d%02d%02d", now.wYear, now.wMonth,
                      now.wDay, now.wHour, now.wMinute, now.wSecond);
        return directory / (kind + (L"-" + work) + L"-" + stamp + L"-" +
            std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(request.id) + extension);
    }

    /// @brief 使用共享提交门控制工作取消, 不等到写文件才检查大图转换.
    static bool Cancelled(const ScreenshotJob &job, std::stop_token stop) noexcept
    {
        return stop.stop_requested() || job.commit->IsCancelled();
    }

    /// @brief 读取 binary16 工作色. 指数为零的值从同一精确的二进制单位恢复.
    static float DecodeHalf(const std::byte *sample) noexcept
    {
        std::uint16_t half;
        std::memcpy(&half, sample, sizeof(half));
        const auto magnitude = static_cast<std::uint32_t>(half) & 0x7fffu;
        const auto exponent = magnitude >> 10;
        const auto sign = (static_cast<std::uint32_t>(half) & 0x8000u) << 16;
        if (!exponent)
        {
            const auto value = std::ldexp(static_cast<float>(magnitude), -24);
            return sign ? -value : value;
        }
        const auto floatExponent = exponent == 31 ? 255u : exponent + 112;
        return std::bit_cast<float>(sign | (floatExponent << 23) | ((magnitude & 0x3ffu) << 13));
    }

    /// @brief 以 TinyEXR 的固定属性表结构借用当前编码调用的值存储.
    static EXRAttribute ExrAttribute(std::string_view name, std::string_view type,
                                     std::span<unsigned char> bytes) noexcept
    {
        EXRAttribute attribute{};
        std::memcpy(attribute.name, name.data(), name.size());
        std::memcpy(attribute.type, type.data(), type.size());
        attribute.value = bytes.data();
        attribute.size = static_cast<int>(bytes.size());
        return attribute;
    }

    /// @brief 以原复制的生产曝光反解 FLOAT RGB. 透明覆盖 alpha 不属于辐亮度通道.
    static Encoded EncodeExr(const ScreenshotJob &job, std::stop_token stop)
    {
        const auto &extent = job.image.sourceRect.extent;
        const auto pixels = std::size_t(extent.width) * extent.height;
        const auto exposure = job.image.preExposure;
        if (job.image.format != RHI::Format::RGBA16_FLOAT || !std::isfinite(exposure) || exposure <= 0)
        {
            return Core::BoundedText("SceneHDR requires a finite positive source exposure and RGBA16_FLOAT");
        }
        // staging 为交错 RGBA HALF. 按 EXR 头的 B,G,R 顺序排入三个连续 FLOAT 平面.
        std::vector<float> planes(3 * pixels);
        const auto scale = 1.0 / static_cast<double>(exposure);
        for (std::size_t y = 0; y < extent.height; ++y)
        {
            if (Cancelled(job, stop))
            {
                return Core::BoundedText("Screenshot cancelled");
            }
            const auto row = y * extent.width;
            for (std::size_t x = 0; x < extent.width; ++x)
            {
                const auto pixel = row + x;
                for (std::size_t channel = 0; channel < 3; ++channel)
                {
                    const auto value = DecodeHalf(job.pixels.data() + pixel * 8 + channel * 2) * scale;
                    if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max())
                    {
                        return Core::BoundedText("SceneHDR contains a non-representable scene-linear value");
                    }
                    planes[(2 - channel) * pixels + pixel] = static_cast<float>(value);
                }
            }
        }
        if (Cancelled(job, stop))
        {
            return Core::BoundedText("Screenshot cancelled");
        }

        std::array<unsigned char *, 3> imagePlanes{reinterpret_cast<unsigned char *>(planes.data()),
            reinterpret_cast<unsigned char *>(planes.data() + pixels),
            reinterpret_cast<unsigned char *>(planes.data() + 2 * pixels)};
        EXRImage image;
        InitEXRImage(&image);
        image.images = imagePlanes.data();
        image.width = static_cast<int>(extent.width);
        image.height = static_cast<int>(extent.height);
        image.num_channels = 3;

        std::array<EXRChannelInfo, 3> channels{};
        std::array<int, 3> types{};
        constexpr std::string_view channelNames = "BGR";
        for (std::size_t i = 0; i < channels.size(); ++i)
        {
            channels[i].name[0] = channelNames[i];
            channels[i].pixel_type = TINYEXR_PIXELTYPE_FLOAT;
            channels[i].x_sampling = channels[i].y_sampling = 1;
            types[i] = TINYEXR_PIXELTYPE_FLOAT;
        }
        // OpenEXR 属性值为小端 float. Windows 基线与该布局一致.
        const std::array chromaticities{0.6400f, 0.3300f, 0.3000f, 0.6000f, 0.1500f, 0.0600f, 0.3127f, 0.3290f};
        auto colorBytes = std::bit_cast<std::array<unsigned char, sizeof(chromaticities)>>(chromaticities);
        auto exposureBytes = std::bit_cast<std::array<unsigned char, sizeof(exposure)>>(exposure);
        unsigned char space[] = "scene-linear";
        std::array attributes{
            ExrAttribute("chromaticities", "chromaticities", colorBytes),
            ExrAttribute("physaraColorSpace", "string", std::span(space, sizeof(space) - 1)),
            ExrAttribute("physaraSourcePreExposure", "float", exposureBytes)};
        EXRHeader header;
        InitEXRHeader(&header);
        header.compression_type = TINYEXR_COMPRESSIONTYPE_ZIP;
        header.num_channels = 3;
        header.channels = channels.data();
        header.pixel_types = types.data();
        header.requested_pixel_types = types.data();
        header.num_custom_attributes = static_cast<int>(attributes.size());
        header.custom_attributes = attributes.data();
        unsigned char *memory = nullptr;
        const char *error = nullptr;
        const auto size = SaveEXRImageToMemory(&image, &header, &memory, &error);
        const std::unique_ptr<unsigned char, decltype(&std::free)> buffer(memory, std::free);
        const std::unique_ptr<const char, decltype(&FreeEXRErrorMessage)> message(error, FreeEXRErrorMessage);
        if (!buffer || !size || size > EncodedLimit)
        {
            return Core::BoundedText(error ? error : "EXR encoding failed or exceeded the output budget");
        }
        const auto bytes = std::as_bytes(std::span(buffer.get(), size));
        return std::vector(bytes.begin(), bytes.end());
    }

    /// @brief 保持已编码的 SDR RGB 码值. 只在已定义的 PNG 颜色标记处写入 sRGB.
    static Encoded EncodePng(const ScreenshotJob &job, std::stop_token stop)
    {
        if (job.image.format != RHI::Format::SRGBA8_UNORM)
        {
            return Core::BoundedText("PNG screenshot requires sRGB encoded storage");
        }
        const auto &extent = job.image.sourceRect.extent;
        const auto pixels = std::size_t(extent.width) * extent.height;
        // 逻辑首行在宿主拷出时已确定. 此处仅剥离 alpha, 保留附件的 sRGB 存储码及原行序.
        std::vector<unsigned char> rgb(3 * pixels);
        for (std::size_t y = 0; y < extent.height; ++y)
        {
            if (Cancelled(job, stop))
            {
                return Core::BoundedText("Screenshot cancelled");
            }
            const auto row = y * extent.width;
            for (std::size_t x = 0; x < extent.width; ++x)
            {
                const auto pixel = row + x;
                std::memcpy(rgb.data() + pixel * 3, job.pixels.data() + pixel * 4, 3);
            }
        }
        if (Cancelled(job, stop))
        {
            return Core::BoundedText("Screenshot cancelled");
        }
        int size = 0;
        const std::unique_ptr<unsigned char, decltype(&std::free)> buffer(
            stbi_write_png_to_mem(rgb.data(), static_cast<int>(extent.width * 3), static_cast<int>(extent.width),
                                  static_cast<int>(extent.height), 3, &size), std::free);
        // 固定 stb 编码器先写签名和 IHDR. sRGB 的渲染意图为 0, 固定 CRC 校验类型及该字节.
        constexpr std::size_t HeaderBytes = 33;
        constexpr unsigned char SrgbChunk[]{0, 0, 0, 1, 's', 'R', 'G', 'B', 0, 0xae, 0xce, 0x1c, 0xe9};
        if (!buffer || size <= static_cast<int>(HeaderBytes) ||
            static_cast<std::size_t>(size) > EncodedLimit - std::size(SrgbChunk))
        {
            return Core::BoundedText("PNG encoding failed or exceeded the output budget");
        }
        const auto bytes = std::as_bytes(std::span(buffer.get(), static_cast<std::size_t>(size)));
        const auto srgb = std::as_bytes(std::span(SrgbChunk));
        std::vector<std::byte> result;
        result.reserve(bytes.size() + srgb.size());
        result.insert(result.end(), bytes.begin(), bytes.begin() + HeaderBytes);
        result.insert(result.end(), srgb.begin(), srgb.end());
        result.insert(result.end(), bytes.begin() + HeaderBytes, bytes.end());
        return result;
    }

    Editor::ScreenshotResult SaveScreenshot(const ScreenshotJob &job, std::stop_token stop) noexcept
    {
        auto result = Editor::ScreenshotResult{job.request, {}, {}};
        result.activity.phase = Editor::ScreenshotPhase::Failed;
        try
        {
            auto encoded = job.request.source == Editor::ScreenshotSource::SceneHdr ? EncodeExr(job, stop) :
                EncodePng(job, stop);
            if (const auto *error = std::get_if<Core::BoundedText>(&encoded))
            {
                result.detail = *error;
                return result;
            }
            if (Cancelled(job, stop))
            {
                result.detail = Core::BoundedText("Screenshot cancelled");
                return result;
            }
            // 编码成功后才创建目录. 后续提交即使被撤销也可留下目录, 只清理本次临时文件.
            const auto directory = job.destination.parent_path();
            std::error_code directoryError;
            std::filesystem::create_directories(directory, directoryError);
            if (directoryError)
            {
                result.detail = Core::BoundedText("Cannot create the screenshot output directory");
                return result;
            }
            // 在取得提交资格前分配 UI 路径存储. 成功提交之后只做无异常的值移交.
            const auto utf8 = job.destination.u8string();
            std::string path(utf8.begin(), utf8.end());
            if (const auto failure = Core::WriteNewLocalFile(directory, job.destination.filename(),
                    std::get<std::vector<std::byte>>(encoded), *job.commit, stop))
            {
                result.detail = failure->description;
                return result;
            }
            result.activity.phase = Editor::ScreenshotPhase::Saved;
            result.path = std::move(path);
            result.pixels = job.image.sourceRect.extent;
            result.submission = job.image.submission;
        }
        catch (const std::exception &error)
        {
            result.detail = Core::BoundedText(error.what());
        }
        return result;
    }
}
