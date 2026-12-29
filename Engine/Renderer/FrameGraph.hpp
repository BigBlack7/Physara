#pragma once

/// @file
/// @brief 产品上传的图声明与存活账单. 本模块不打开列表, 提交或确认纹理请求.
/// CPU 载荷由调用方的本轮稳定存储保活, 编译后的存活 Pass 决定实际上传额度.

#include "RenderGraph/GraphExecutor.hpp"

namespace Physara::Renderer
{
    /// @brief 上传账单按数据来源分类. ForwardDraw 合计各路实例块和间接参数, ForwardView 包含观察及显示常量.
    /// Bloom 常量统计归入 View. EditorOverlay 与 ViewportPick 分别试算旁路各自写入后的额度. UI 与诊断使用 Other.
    enum class GraphUploadSource : std::uint8_t
    {
        Other, ForwardStatic, ForwardView, ForwardDraw, ForwardBloom, EditorOverlay, ViewportPick
    };

    /// @brief 分箱写入的来源标签. 不持有载荷, 不参与上传准入和批次划分.
    /// view 是本次工作集下标, block 按参数, 格头, 有限索引, 全局行号排序.
    /// usefulBytes 只计源数据, 完整绑定的写入量取自同一条 GraphUpload 的 bytes.
    struct FroxelWrite
    {
        std::size_t view{}, block{}, usefulBytes{};
    };

    /// @brief 一次实际 Write 的大小和所属 Pass, 用于按编译顺序核算共享上传池.
    struct GraphUpload
    {
        PassId pass;
        std::size_t bytes = 0;
        bool texture = false;
        GraphUploadSource source{};
        std::size_t gizmoBytes = 0; ///< UI 顶点或索引写入中由视口手柄占用的字节, 包含在 bytes 内.
        std::uint8_t texelBytes = 1; ///< 格式块字节数. 单纹素格式用于上传块内的起点对齐.
        bool wordAligned = true; ///< 源地址与目标字节偏移均为四字节对齐.
        std::optional<FroxelWrite> froxel;
        bool uiGeometry{}; ///< UI 投影, 顶点和索引. 保持 Other 上传分类和实际准入.
    };

    /// @brief 一次纹理写的版本和终结 Pass. 局部更新的终结 Pass 可以是后续复制.
    struct GraphTextureWrite
    {
        TextureId texture;
        PassId pass;
    };

    /// @brief 完整定义颜色纹理的一层 mip 和 array slice, 载荷在执行结束前由帧槽保活.
    /// @pre mip 和 layer 在 target 的范围内, pixels 覆盖完整紧密像素, rowPitch 匹配行宽.
    /// @param recorded 可选的存储代标记, 由调用方保活至回调结束. 回调在调用 WriteTexture 前置位,
    /// 即使随后录制失败也保留该值. 上传版本的接受由调用方依据完整图回执确认.
    /// @note 声明成功才追加账单. 返回错误或存储分配抛出后放弃候选图, 不在部分图上重试.
    [[nodiscard]] GraphResult<GraphTextureWrite> AddTextureUpload(
        RenderGraph &graph, TextureId target, std::span<const std::byte> pixels, std::size_t rowPitch,
        std::vector<GraphUpload> &uploads, std::uint32_t mip = 0, std::uint32_t layer = 0, bool *recorded = nullptr);
    /// @brief 写入指定偏移处的实际字节区间, 后续消费者须声明所读的有效范围.
    /// @param recorded 可选的拥有者标记, 执行尝试写入时锁存, 与完整图的接受状态独立.
    /// @param offset 从物理 Buffer 起点计的字节偏移, 导入页子区间时也使用同一坐标.
    /// @pre bytes 非空, 位于 target 的允许范围内, 底层字节在图执行结束前保持地址及内容稳定.
    /// @note 同一 Pass 对应一次 WriteBuffer. 几何缓冲的剩余容量不属于本次已初始化内容.
    [[nodiscard]] GraphResult<BufferId> AddBufferUpload(
        RenderGraph &graph, BufferId target, std::span<const std::byte> bytes, std::vector<GraphUpload> &uploads,
        std::uint64_t offset = 0, bool *recorded = nullptr);
    /// @brief 只从同图代的存活计划判断生产者, 不将声明成功当成执行成功.
    [[nodiscard]] bool IsLivePass(const CompiledGraphPlan &plan, PassId pass) noexcept;
    /// @brief 按精确版本借用首条纹理出口, 指针有效期随 outputs.
    /// @note 同版本的不同范围, 用途和更新权都按声明顺序保存. 需要指定交接合同的调用方须一并匹配这些字段.
    [[nodiscard]] const GraphTextureOutput *FindTextureExport(const GraphExecutionOutputList &outputs,
                                                              TextureId id) noexcept;
    /// @brief 按版本, 范围, 用途和更新权匹配出口, 供跨帧 owner 确认自己的交接.
    /// @return 完全匹配时借用 outputs 的记录, 缺少该出口时返回空. 提交票据由接收方另行确认.
    [[nodiscard]] const GraphTextureOutput *FindTextureExport(const GraphExecutionOutputList &outputs,
                                                              const TextureExport &expected) noexcept;
    /// @brief 借用该版本的物理纹理, 供同录制操作或对象身份比较. 跨帧所有者从出口取得持有.
    [[nodiscard]] RHI::Texture *FindTextureOutput(const GraphExecutionOutputList &outputs, TextureId id) noexcept;

    /// @brief 按存活 Pass 排序的写入清单. 顺序为纹理后接缓冲, 尺寸均为单笔有效字节数.
    /// texels 与 textures 同下标, aligned 与 buffers 同下标. 试算删减写入时要一起更新对应条件.
    struct GraphUploadBudget
    {
        std::vector<std::size_t> textures = std::vector<std::size_t>(0);
        std::vector<std::size_t> buffers = std::vector<std::size_t>(0);
        std::vector<std::uint8_t> texels, aligned;

        /// @brief 追加一笔写入及其对齐条件. bytes 可扣除被省去的几何, 后端仍按这一笔的最终长度选择上传方式.
        /// @note 分配失败时放弃整份临时清单, 不以部分写入继续准入.
        void Append(const GraphUpload &write, std::size_t bytes)
        {
            if (write.texture)
            {
                textures.push_back(bytes);
                texels.push_back(write.texelBytes);
            }
            else
            {
                buffers.push_back(bytes);
                aligned.push_back(write.wordAligned ? 1u : 0u);
            }
        }
    };
    /// @brief 从实际计划筛选写入. 拒绝 Buffer 之后的纹理写, 避免准入次序与执行次序不同.
    /// @pre uploads 来自本图的上传声明, 每个写 Pass 恰有一个账单项.
    /// @param omit 试算撤去某种独立生产者后的写入.
    /// @param omitGizmo 从对应的 UI 写入中扣除手柄字节, 保留其它 UI 和写入顺序.
    /// @note 结果只供 Open 前的容量预检, 不是 GPU 额度预留或请求完成证明.
    /// 录制前仍须检查重建图的实际账单.
    [[nodiscard]] GraphResult<GraphUploadBudget> CollectGraphUploads(
        const CompiledGraphPlan &plan, std::span<const GraphUpload> uploads,
        std::optional<GraphUploadSource> omit = std::nullopt, bool omitGizmo = false);
}
