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
        Platform::PresentationToken presentation; ///< 仅窗口源使用, 记录实际取得身份, 不延长呈现目标借用.
        Renderer::ViewImageRect sourceRect; ///< 源纹理内左上起算的像素矩形. 拷出后紧密像素从原点排列.
        RHI::Format format = RHI::Format::UNKNOWN;
        float preExposure = 1.f; ///< 仅 SceneHDR 反解时使用生产帧的有限正值. 两种 PNG 保持存储色码.
        Editor::ScreenshotTitle title{}; ///< 选中生产帧时固定, 不从后续活动文档取名.
    };

    /// @brief 像素, 源帧元数据和目标路径随作业移交给单个 worker. 宿主只共享文件提交的裁决对象.
    struct ScreenshotJob
    {
        Editor::ScreenshotActivity request;
        ScreenshotImage image;
        std::filesystem::path destination;
        std::shared_ptr<Core::ResourceCommit> commit;
        std::vector<std::byte> pixels; ///< 左上起行的紧密 RGBA, 来自结束映射后的确定矩形.
    };

    /// @brief 解析本机用户目录下的固定截图位置. 无可用盘符绝对路径时返回空值, 不创建目录或试写.
    [[nodiscard]] std::filesystem::path ScreenshotDirectory();
    /// @brief 将取源帧的作品名清理为单个文件名片段, 拼入类型, 本机时间, 进程号和请求号.
    /// @pre directory 为解析成功的截图目录. 返回路径尚未占用文件名, 重名由写盘时的无覆盖提交裁决.
    [[nodiscard]] std::filesystem::path ScreenshotDestination(const std::filesystem::path &directory,
                                                            Editor::ScreenshotActivity request,
                                                            const Editor::ScreenshotTitle &title);
    /// @brief 在 worker 编码并发布文件. 只有提交成功才交回自持路径, 像素尺寸和原复制票据.
    /// @pre job 自持完整紧密像素, 对应的来源元数据及提交对象. 调用期间宿主可竞争撤销发布资格.
    /// @note 编码或写盘失败返回诊断. 已接受的取消与过期由宿主收回结果时按原槽结算.
    [[nodiscard]] Editor::ScreenshotResult SaveScreenshot(const ScreenshotJob &job, std::stop_token stop) noexcept;
}
