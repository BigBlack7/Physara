#pragma once

/// @file
/// @brief 用固定的源模型在后台生成方形显示图. 不拥有文档, 主视口或设备资源.

#include <cstddef>
#include <stop_token>
#include <string_view>

#include "PreviewPixels.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 单作业的工作量. 节点, 槽和三角形只在展开层级时计数, 样本测试跨观察方向累加.
    /// @note bytes 记录已分配的节点与样本数组大小, 不含返回像素或源资产. 失败时只保留已计入的部分.
    struct ModelPreviewWork
    {
        static constexpr std::size_t WorkspaceLimit = 8 * 1024 * 1024;
        static constexpr std::size_t NodeLimit = 4096;
        static constexpr std::size_t PrimitiveLimit = 16384;
        static constexpr std::size_t TriangleLimit = 262144;
        static constexpr std::size_t SampleLimit = 16777216;

        std::size_t bytes{}, nodes{}, primitives{}, triangles{}, samples{};
        std::string_view failure; ///< 静态原因, 可随完成包交还 UI 线程.
    };

    /// @brief 后台同步绘制一份已发布的静态源场景. edge 为 64, 128 或 256 个物理像素.
    /// @pre 调用者在返回前固定完整模型, 包括纹理像素. work 由本次调用独占, 入口清空上次统计.
    /// @return 顶行在前的不透明 sRGB 图. 确定性失败返回空图及 work.failure, 观察到取消可只返回空图.
    /// @throws std::bad_alloc 工作区或结果分配失败, 由作业入口转为可延后重试的状态.
    [[nodiscard]] PreviewPixels RenderModelPreview(const Asset::ModelRecord &model, int edge,
                                                   ModelPreviewWork &work, std::stop_token stop);
}
