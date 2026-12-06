#pragma once

/// @file
/// @brief 准备并声明单 View 的 HDR Bloom 子图. 输入和结果均处于该次的预曝光工作域.

#include <array>
#include <cstddef>
#include <cstdint>

#include <Bloom/Data.hpp>

#include "../View.hpp"

namespace Physara::Renderer::PostProcess
{
    using BloomControls = Shader::Generated::Bloom::BloomControls;
    using BloomProgram = Shader::ProductShader;
    inline constexpr std::array BloomPrograms{BloomProgram::BloomPrefilter, BloomProgram::BloomDownsample,
        BloomProgram::BloomUpsample, BloomProgram::BloomComposite};
    inline constexpr std::size_t MaxBloomLevels = 5;
    inline constexpr RHI::Format BloomFormat = RHI::Format::RGBA16_FLOAT;

    using BloomPipelines = std::array<RHI::GraphicsPipeline *, BloomPrograms.size()>;

    /// @brief 已冻结的层级布局与逐级常量. 层 i 表示原图每轴至多 2^(i+1) 像素的区间.
    /// 合成沿用整张 HDR 画布. 容量计算与图声明消费相同的层数及尺寸.
    struct BloomPlan
    {
        ViewExtent canvas;
        std::array<ViewExtent, MaxBloomLevels> extents;
        std::array<BloomControls, MaxBloomLevels> controls;
        std::uint8_t levels = 0;

        /// @brief 汇总所有滤波附件及全画布合成色的逻辑字节, 供该 View 在上游效果准入后扣减余量.
        [[nodiscard]] std::uint64_t AttachmentBytes() const noexcept;

        /// @brief 单层图只使用提取及合成, 不等待该图用不到的程序.
        /// @pre role 来自 BloomPrograms, levels 来自本次 PrepareBloom.
        [[nodiscard]] bool Uses(BloomProgram role) const noexcept
        {
            return levels > 1 || role == BloomProgram::BloomPrefilter || role == BloomProgram::BloomComposite;
        }
    };

    /// @brief 由已校验的有效矩形、Bloom 请求及生产 HDR 的正预曝光准备图参数.
    /// @pre 布局及源画布已通过该 View 的基础附件预算. 请求档位为 Low 或 High, 增益为正.
    [[nodiscard]] BloomPlan PrepareBloom(const ViewImageLayout &layout, const BloomSettings &request,
                                         float preExposure) noexcept;

    /// @brief 当前图中可供显示变换消费的只读 HDR 与实际合成 Pass.
    struct BloomOutput
    {
        TextureId color;
        PassId pass;
    };

    /// @brief 读取已选 HDR, 生成分开的逐级附件并全覆盖写入显示 HDR.
    /// @pre 本图采用 plan 中的布局. 帧槽继续持有常量字节及本图使用的所有 Pipeline 至录制完成.
    /// @return 成功时 ID 只在本图有效, 失败时调用方一并丢弃图尝试和对应上传记录.
    [[nodiscard]] GraphResult<BloomOutput> DeclareBloom(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        TextureId color, const BloomPlan &plan, const BloomPipelines &pipelines);
}
