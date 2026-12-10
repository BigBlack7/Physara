#pragma once

/// @file
/// @brief 截图 worker 的独立像素输入. 仅传递复制回执和 CPU 数据.

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stop_token>
#include <vector>

#include <Core/ResourceIO.hpp>
#include <DeviceHost.hpp>
#include <Renderer/View.hpp>
#include <Session/ScreenshotTypes.hpp>

namespace Physara::Runtime
{
    /// @brief 实际复制的颜色身份及栅格. 引用的所有身份均为值, GPU 对象由原提交保活.
    struct ScreenshotImage
    {
        std::uint64_t submission{};
        Scene::SceneId scene;
        Renderer::ViewId view;
        std::uint64_t generation{}; ///< 捕获的 ViewOutput 代, 普通帧继续发布时仍属于原图.
        Platform::PresentationToken presentation;
        Renderer::ViewImageRect sourceRect;
        RHI::Format format = RHI::Format::UNKNOWN;
        float preExposure = 1.f;
    };

    /// @brief 像素、源帧元数据和目标路径随作业移交给单个 worker. 宿主只共享文件提交的裁决对象.
    struct ScreenshotJob
    {
        Editor::ScreenshotActivity request;
        ScreenshotImage image;
        std::filesystem::path destination;
        std::shared_ptr<Core::ResourceCommit> commit;
        std::vector<std::byte> pixels; ///< 左上起行的紧密 RGBA, 来自结束映射后的确定矩形.
    };

    /// @brief 解析应用本机输出位置. 无可用绝对目录时返回空值.
    [[nodiscard]] std::filesystem::path ScreenshotDirectory();
    /// @brief 按请求生成目标文件名. 实际写盘时仍以无覆盖提交承诺新文件.
    [[nodiscard]] std::filesystem::path ScreenshotDestination(const std::filesystem::path &directory,
                                                            Editor::ScreenshotActivity request);
    /// @brief 编码并独立发布文件. 在 worker 上运行, 返回值拥有 UI 路径或诊断.
    [[nodiscard]] Editor::ScreenshotResult SaveScreenshot(const ScreenshotJob &job, std::stop_token stop) noexcept;
}
