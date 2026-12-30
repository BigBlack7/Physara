#include "EditorIcons.hpp"

/// @file
/// @brief 将程序自带 PNG 逐张缩成系统窗口和工作区需要的像素. 不经过项目目录或缩略图队列.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

#include <imgui.h>
#include <Asset/AssetManager.hpp>
#include <Core/Diagnostics.hpp>
#include <DeviceHost.hpp>
#include "Session/UiFrame.hpp"

namespace Physara::Editor::Detail
{
    static constexpr std::array IconNames{
        "file", "folder", "info", "light", "panel", "rotation", "scale", "scene", "shortcut", "translate",
        "mesh", "texture"};
    static_assert(IconNames.size() == static_cast<std::size_t>(Icon::Count));

    // 加载时按角色拼出相对于程序的文件名. 绘制只读取可用标记, 不重复报告.
    static void ReportIcon(const UiIconSource &source, const char *role, std::string_view reason)
    {
        Core::BoundedText message("Resources/Editor/icon_");
        message.Append(role);
        message.Append(".png: ");
        message.Append(reason);
        static_cast<void>(source.diagnostics.Write(Core::Severity::Warning, message.View()));
    }

    // 只接受随包的固定尺寸和格式. 每次只保留一张大图, 文件名只能来自内部清单.
    static std::optional<Asset::Rgba8Image> ReadIcon(const UiIconSource &source, const char *role)
    {
        constexpr std::uint32_t Edge = 1254;
        try
        {
            const auto path = source.directory / (std::string("icon_") + role + ".png");
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            const std::streamoff length = file.tellg();
            if (length <= 0 || length > 2 * 1024 * 1024)
            {
                ReportIcon(source, role, length < 0 ? "cannot open icon" : "icon outside encoded size limit");
                return std::nullopt;
            }
            std::vector<std::byte> bytes(static_cast<std::size_t>(length));
            if (!file.seekg(0).read(reinterpret_cast<char *>(bytes.data()), length))
            {
                ReportIcon(source, role, "incomplete icon read");
                return std::nullopt;
            }
            auto result = Asset::DecodeImage(bytes, Edge * Edge * 4);
            if (const auto *failure = std::get_if<Asset::AssetFailure>(&result))
            {
                ReportIcon(source, role, failure->description.View());
                return std::nullopt;
            }
            auto &image = std::get<Asset::Rgba8Image>(result);
            if (image.encoding != Asset::ImageEncoding::Png || image.width != Edge ||
                image.height != Edge || !image.hasSourceAlpha)
            {
                ReportIcon(source, role, "expected a 1254x1254 PNG with alpha");
                return std::nullopt;
            }
            return std::move(image);
        }
        catch (const std::exception &error)
        {
            ReportIcon(source, role, error.what());
            return std::nullopt;
        }
    }

    // 将还原成直通颜色的单个线性通道编码成 sRGB 字节. alpha 单独按面积求平均.
    static unsigned char EncodeIconChannel(float linear)
    {
        const float value = linear <= 0.0031308f ? 12.92f * linear : 1.055f * std::pow(linear, 1.f / 2.4f) - 0.055f;
        return static_cast<unsigned char>(std::clamp(std::lround(value * 255.f), 0L, 255L));
    }

    // 大幅缩小时将源像素按最近的目标中心分组. 每个像素只累加一次, 透明颜色不参与平均.
    // 原图已验证为正方形且比所有档位大. pitch 是输出每行的字节数.
    static void ReduceIcon(const Asset::Rgba8Image &image, unsigned char *out, int edge, int pitch)
    {
        static const auto Linear = []
        {
            std::array<float, 256> values{};
            for (std::size_t i = 0; i < values.size(); ++i)
            {
                const float v = float(i) / 255.f;
                values[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
            }
            return values;
        }();
        const int width = static_cast<int>(image.width);
        const auto boundary = [=](int i) { return (i * width + edge / 2) / edge; };
        const auto *pixels = image.Pixels().data();
        for (int y = 0; y < edge; ++y)
        {
            const int top = boundary(y), bottom = boundary(y + 1);
            for (int x = 0; x < edge; ++x)
            {
                const int left = boundary(x), right = boundary(x + 1);
                float r = 0.f, g = 0.f, b = 0.f;
                int coverage = 0;
                for (int row = top; row < bottom; ++row)
                {
                    const auto *p = pixels + (row * width + left) * 4;
                    for (int col = left; col < right; ++col, p += 4)
                    {
                        const int a = p[3];
                        if (a)
                        {
                            r += Linear[p[0]] * float(a);
                            g += Linear[p[1]] * float(a);
                            b += Linear[p[2]] * float(a);
                            coverage += a;
                        }
                    }
                }
                auto *dst = out + y * pitch + x * 4;
                const int area = (bottom - top) * (right - left);
                // RGB 除以累计覆盖率. 全透明区域的和为零, 先写黑色再处理边沿.
                const float scale = 1.f / float(std::max(1, coverage));
                dst[0] = EncodeIconChannel(r * scale);
                dst[1] = EncodeIconChannel(g * scale);
                dst[2] = EncodeIconChannel(b * scale);
                dst[3] = static_cast<unsigned char>((coverage + area / 2) / area);
            }
        }
        // 直通 alpha 纹理双线性插值时, 让透明边沿借用附近不透明颜色, 覆盖率仍为零.
        for (int y = 0; y < edge; ++y)
        {
            for (int x = 0; x < edge; ++x)
            {
                auto *dst = out + y * pitch + x * 4;
                if (dst[3])
                {
                    continue;
                }
                const auto *best = dst;
                for (int j = std::max(0, y - 1); j <= std::min(edge - 1, y + 1); ++j)
                {
                    for (int i = std::max(0, x - 1); i <= std::min(edge - 1, x + 1); ++i)
                    {
                        const auto *sample = out + j * pitch + i * 4;
                        if (sample[3] > best[3])
                        {
                            best = sample;
                        }
                    }
                }
                if (best != dst)
                {
                    std::copy_n(best, 3, dst);
                }
            }
        }
    }

    /// @brief 图集内以像素计的正方形. x 和 y 指向有效区左上角, 不包括间隔.
    struct Tile
    {
        int x, y, edge;
    };

    // 10 个小图角色各占一列 32 像素, 末尾两个资产角色各占 64 像素.
    // 各档之间至少留出两个像素, 过滤不会采到别的图块.
    static constexpr int AtlasWidth = 448;
    static constexpr int AtlasHeight = 112;

    // 固定 ImGui 的 Create 会在返回前直接清零. 对可选图集先检查分配结果,
    // 再初始化全图创建所需的元数据. 像素由 ImTextureData 析构时配对调用 MemFree.
    // 只接收初构的空纹理, 沿用其无效 TexID 和空 UsedRect. 首传覆盖整图, UpdateRect 不含局部更新.
    static bool AllocateAtlas(ImTextureData &image)
    {
        constexpr std::size_t Bytes = AtlasWidth * AtlasHeight * 4;
        auto *pixels = static_cast<unsigned char *>(ImGui::MemAlloc(Bytes));
        if (!pixels)
        {
            return false;
        }
        std::fill_n(pixels, Bytes, 0);
        image.Format = ImTextureFormat_RGBA32;
        image.Width = AtlasWidth;
        image.Height = AtlasHeight;
        image.BytesPerPixel = 4;
        image.Pixels = pixels;
        image.UpdateRect = {0xffff, 0xffff, 0, 0};
        image.SetStatus(ImTextureStatus_WantCreate);
        return true;
    }

    // 缩图写入和采样共用同一布局. 每列上小下大, 角色缺失时仍保留其它列的位置.
    static Tile IconTile(Icon role, bool large) noexcept
    {
        const int index = static_cast<int>(role);
        const int firstAsset = static_cast<int>(Icon::Mesh);
        if (index >= firstAsset)
        {
            return {firstAsset * 32 + (index - firstAsset) * 64 + 2, large ? 48 : 2, large ? 60 : 40};
        }
        return {index * 32 + 2, large ? 24 : 2, large ? 24 : 16};
    }

    void EditorIcons::Load(Platform::DeviceHost &host, const UiIconSource &source)
    {
        // 宿主在返回前消费两个尺寸. 离开此分支即释放标志原图, 后续控件独立加载.
        if (const auto logo = ReadIcon(source, "physara"))
        {
            std::array<unsigned char, 16 * 16 * 4> small;
            std::array<unsigned char, 32 * 32 * 4> large;
            ReduceIcon(*logo, small.data(), 16, 16 * 4);
            ReduceIcon(*logo, large.data(), 32, 32 * 4);
            if (auto error = host.ApplyWindowIcon(small, large))
            {
                ReportIcon(source, "physara", error->context.description.View());
            }
        }

        // 固定版 ImGui 先增加引用再向 UserTextures 追加地址. 首次追加还需分配指针数组.
        // 图集没有局部更新或逐帧销毁请求. 后续准备时 renderer 直接把稳定地址交给 PlanUploads,
        // 无需向 UserTextures 追加地址, 避免其扩容失败中断基础 UI.
        for (std::size_t i = 0; i < IconNames.size(); ++i)
        {
            const auto image = ReadIcon(source, IconNames[i]);
            if (!image)
            {
                continue;
            }
            if (!m_Image.Pixels && !AllocateAtlas(m_Image))
            {
                // 首张有效图片尚未写入. 保持所有图块不可用, 后续面板走文字路径, 本次不再尝试分配.
                static_cast<void>(source.diagnostics.Write(Core::Severity::Warning,
                    "Editor icon atlas allocation failed. Using text controls."));
                return;
            }
            for (const bool large : {false, true})
            {
                const auto tile = IconTile(static_cast<Icon>(i), large);
                auto *dest = m_Image.Pixels + (tile.y * AtlasWidth + tile.x) * 4;
                ReduceIcon(*image, dest, tile.edge, AtlasWidth * 4);
            }
            m_Available[i] = true;
        }
    }

    IconQuad EditorIcons::Quad(Icon role, ImVec2 position, float size)
    {
        // 此处只探测当前窗口的可见性. 全裁剪时也不向备用图块借出图集, 避免触发首次创建.
        const ImVec2 end{position.x + size, position.y + size};
        if (!Available(role) || !ImGui::IsRectVisible(position, end))
        {
            return {};
        }
        // 逻辑边长已随字号缩放. 只换算一次帧缓冲比例, 非等比时按较长的一边选档.
        const auto scale = ImGui::GetIO().DisplayFramebufferScale;
        const float pixels = size * std::max(scale.x, scale.y);
        const auto tile = IconTile(role, pixels > float(IconTile(role, false).edge));
        const ImVec2 uv0{float(tile.x) / AtlasWidth, float(tile.y) / AtlasHeight};
        const ImVec2 uv1{float(tile.x + tile.edge) / AtlasWidth, float(tile.y + tile.edge) / AtlasHeight};
        return {&m_Image, position, end, uv0, uv1, ImGui::GetColorU32(IM_COL32_WHITE)};
    }

    bool EditorIcons::Draw(Icon role, ImVec2 position, float size)
    {
        const auto icon = Quad(role, position, size);
        if (icon.atlas)
        {
            // 首次布局时还没有 TexID. 命令保留图集地址, 供准备阶段识别首用或单独略过装饰.
            ImGui::GetWindowDrawList()->AddImage(icon.atlas->GetTexRef(), icon.start, icon.end,
                                                 icon.uv0, icon.uv1, icon.color);
        }
        // 树和菜单按返回值安排文字起点. 裁剪只影响本次绘制, 不改变有图角色的占位.
        return Available(role);
    }
}
