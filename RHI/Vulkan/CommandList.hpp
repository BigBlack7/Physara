/*
 * Copyright (c) 2014-2021, NVIDIA CORPORATION. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */
#pragma once
/// @file
/// @brief 物理录制随接受批次转移. 列表只保留本次候选, 不持有以前提交过的依赖.
#include <map>
#include <memory>
#include <vector>

#include "../Common/StateTracking.hpp"
#include "../ImmediateGraphics.hpp"
#include "Buffer.hpp"
#include "Texture.hpp"
#include "Preparation.hpp"
#include "Queue.hpp"

namespace Physara::RHI::Vulkan
{

    using State = ResourceStates;

    /// @brief 仅由本次录制持有. 永久声明须和同批前项兼容.
    /// hold 保活资源, buffer 与 texture 仅一个有效. ranges 保存原生访问, required 汇总本包请求过的用途.
    /// observation 供池查询, 不反向持有资源. 主机可映射缓冲的占用由整份录制统一归还.
    struct Usage
    {
        RefCountPtr<Resource> hold;
        BufferImpl *buffer{};
        TextureImpl *texture{};
        std::map<uint64_t, Interval> ranges;
        State required{}, permanent{};
        uint64_t bufferGroup{}; ///< 最近一次直接或图内缓冲请求所属的组. 仅登记前态时为零.
        bool uav = true;
        std::shared_ptr<GraphicsResourceUse> observation;
    };

    /// @brief 提交前的临时副本, 失败时不修改资源.
    /// access 按批内顺序依次吸收各包末态. permanent 包含前项尚未对外发布的永久约束.
    struct Tail
    {
        History access;
        State permanent{};
    };
    using Transitions = std::map<History *, Tail>;

    /// @brief 直到明确放弃或完成才销毁的物理命令存储. prefix 在批预检时衔接各列表入口.
    /// 同池的 cmd 在 Open 到 Close 间记录实际操作, prefix 到提交前才知道各单元的前序布局.
    /// owner 由未提交列表或宿主持有. 已接受包和失效隔离包由队列收拢, 不经逻辑列表重放.
    struct Packet
    {
        Packet(ResourceDevice &device, uint64_t id);
        ~Packet();
        Packet(const Packet &) = delete;
        Packet &operator=(const Packet &) = delete;
        /// @brief 创建本次专用池并开始主录制. 中途失败由包析构释放已经取得的原生对象.
        void Begin();
        /// @brief 在域外命令前配对结束当前动态渲染, 保留后续续画所需的逻辑状态.
        void EndRendering() noexcept;
        /// @brief 解除管线和 push 资格. 动态区域另由 ClearState 重置, 早先的使用记录仍然有效.
        void ClearExecution() noexcept;
        /// @brief 按原生 set 位置重新解析活动资源和版本, 绑定本次执行所需的集合与管线.
        void Bind(NativePipeline &pipeline, const BindingSetVector &sets, VkPipelineBindPoint point);
        /// @brief 按当前帧缓冲开始或继续渲染, 并提交本次绘制所需的动态值.
        void Render();
        /// @brief 仅更新传入的视口或裁剪. 空数组沿用本次录制上一次设置的对应值.
        void SetRegion(const ViewportState &region);
        /// @brief 准备顶点流及可选索引. direct 为空时具体绘制参数留在间接缓冲中.
        void Geometry(bool indexed, const DrawArguments *direct);
        GraphicsState graphics{};
        ComputeState compute{};
        NativePipeline *active{};
        std::optional<VkViewport> viewport;
        std::optional<VkRect2D> scissor;
        bool pushed{};
        /// @brief 按字节起点, 记录条数和单条长度核对间接读取. 不回读由生产者填写的记录.
        void Indirect(Buffer *params, uint32_t offset, uint32_t count, uint32_t stride);
        /// @brief 共用直接与间接绘制的检查顺序. direct 非空时顶点和实例数量来自该参数.
        void DrawBatch(bool indexed, const DrawArguments *direct, uint32_t offset, uint32_t count);
        /// @brief 直接调度使用三轴组数. 间接调度以 x 表示参数缓冲的字节偏移.
        void RunCompute(bool indirect, uint32_t x, uint32_t y, uint32_t z);
        /// @brief 收尾待决用途和观察, 封闭主命令缓冲. 失败后该包不能提交.
        void Close();

        /// @brief 只在驱动确认接受后发布, 不分配内存. 完成观察仍为 false.
        void Accept(uint64_t value) noexcept;
        /// @brief 真实时间线覆盖本批之后发布可读代, 随后物理包释放原生依赖.
        void Complete() noexcept;
        /// @brief 一对时间戳必须落在同一物理录制. Close 前检查配对, 接受或弃用时解除录制占用.
        void Timestamp(TimerQuery *timer, bool begin);
        void CheckTimers() const;
        void RetireTimers(bool abandon) noexcept;
        std::vector<TimerQueryHandle> queries;
        /// @brief 兑现待决纹理布局并结束当前请求组. 缓冲按实际 Use 的字节区间同步, 不从组号推导访问.
        void Commit();
        /// @brief 按本次提交顺序在临时 tail 上准备衔接, 失败不污染资源状态.
        void Prefix(Transitions &batch);
        /// @brief 首次登记取得强引用, 缓冲同时占用映射互斥计数. 重复登记共享本包的历史.
        Usage &Track(BufferImpl &b);
        Usage &Track(TextureImpl &t);
        /// @brief 核对原生归属及当前可访问性, 返回调用方仍持有的对象. 保活另由 Track 负责.
        BufferImpl &Owned(Buffer *b);
        TextureImpl &Owned(Texture *t);
        /// @brief 按实际访问的字节或子资源范围核对授权并登记物理依赖.
        /// internal 表示后端独占的传输或已预检的内部步骤, 不得从 Pass 直接选择.
        void Use(BufferImpl &b, BufferRange range, State state, StorageAccess storage = StorageAccess::None,
                 bool internal = false);
        void Use(TextureImpl &t, TextureSubresourceSet range, State state, StorageAccess storage = StorageAccess::None,
                 bool internal = false);
        /// @brief 以半开区间追加访问. 缓冲以字节计, 图像以 layer * mipLevels + mip 编号.
        void AccessRange(Usage &use, uint64_t start, uint64_t size, Access access);
        /// @brief 图内按当前阶段检查精确范围和访问方向. 不在此建立布局转换或跨阶段权限.
        void Authorize(TextureImpl &t, TextureSubresourceSet range, State state, StorageAccess storage);
        void Authorize(BufferImpl &b, BufferRange range, State state, StorageAccess storage);
        /// @brief 一个已认领的常量槽. object 由 uses 持有, size 是从版本起点写入的有效字节数.
        struct Version
        {
            BufferImpl *object;
            uint32_t slot;
            uint64_t size;
        };
        /// @brief 每个 staging 切片分别记录最新请求和队列实际最后写入. 二者可能因倒序提交而不同.
        /// @note 两个编号都取自切片内的录制顺序. 同一批次中的多次覆盖共享票据, 仍需逐次区分.
        struct Readback
        {
            uint64_t requested{}, accepted{};
            bool ready{};
        };
        /// @brief 物理包持有 staging, 切片地址固定. 图允许交付且最后写入正是本次请求才能在完成时置位.
        struct Download
        {
            Readback *target;
            uint64_t generation;
            bool publish; ///< 直接复制在登记时取得资格, 图内复制待所属图成功归还后才取得资格.
        };
        std::vector<Download> downloads;
        size_t graphBegin{};
        std::vector<Version> versions;
        uint64_t uploadCharge{};
        /// @brief 为本次写入取得独占槽. 按录制内的写入顺序保留全部版本, 逆序选择最新一份.
        void WriteVersion(BufferImpl &b, const void *data, size_t bytes);
        /// @brief 上传块中一段连续数据的原生起点, 有效期由包含它的物理录制覆盖.
        struct Slice
        {
            VkBuffer buffer;
            VkDeviceSize offset;
        };
        BufferImpl *chunk{};
        uint64_t chunkSize{}, cursor{};
        /// @brief 从 CPU 每隔 stride 字节取 row 字节, 紧排 rows 行到本包持有的上传块.
        /// @param texel 图像格式的单纹素字节数, 用于对齐块内起点. 普通缓冲使用默认值.
        Slice Upload(const void *data, size_t stride, size_t row, size_t rows, size_t texel = 1);
        std::map<Resource *, Usage> uses;
        bool automatic = true, dirty{}, graph{};
        uint64_t requestGroup = 1; ///< 只在整组 Commit 后推进, 让未产生转换的同态读也参与组内合并.
        std::vector<GraphTextureUse> textures;
        std::vector<GraphBufferUse> buffers;

        ResourceDevice &owner;
        const uint64_t recording;
        TextureHandle windowTarget; ///< 本包持有的实际图像. 保留引用不能延长取得的操作权限.
        uint64_t acquisition{}; ///< 授权时复制的取得序号, 访问时与图像当前授权配对. 零表示离屏包.
        bool windowCleared{}; ///< 本包已记录过窗口整图清除. 不表示已接受或已完成.
        uint64_t ticket{};
        VkCommandPool pool{};
        VkCommandBuffer prefix{}, cmd{};
        CommandListResourceStateTracker tracker;
        // closed 表示录制窗口已结束. invalid 禁止提交, quarantined 表示丢失后仍须保留在途责任.
        bool quarantined{}, rendering{}, closed{}, invalid{}, prefixUsed{};
        std::vector<RefCountPtr<Resource>> holds; ///< 当前状态被替换后, 先前的原生引用仍须活到整批退休.
    };

    /// @brief 一个逻辑列表只持有一份未提交录制. Execute 接管物理记录后才能独立重用.
    /// 即时列表在打开期间独占队列的即时资格. 普通列表重开会放弃尚未提交的已关闭录制.
    /// void 操作的失败经设备回调报告. 命令缓冲借用到录制结束, 不能用它自行提交或重置池.
    class Commands final : public RefCounter<CommandList>, public ImmediateGraphicsRecording
    {
      public:
        Commands(ResourceDevice &dev, const CommandListParameters &params) : owner(&dev), desc(params) {}
        ~Commands() override;
        Object GetNativeObject(ObjectType type) override;
        /// @brief 即使录制中途失效, 也要由 owner 关闭后才能解除占用. 本查询不授予执行资格.
        bool HasOpenRecording() const noexcept override { return packet && !packet->closed; }
        /// @brief 与 Record 失败一致, 保留全部已录引用到弃包, 不允许重设管线后用回旧常量.
        void RejectConstantWrite() noexcept override
        {
            if (packet && !packet->closed)
            {
                packet->invalid = true;
            }
        }
        /// @brief 供 Validation 在 Close 或提交失败后核对本包, 整批的设备归属和状态冲突仍由队列判断.
        bool HasUnsubmittedRecording() const noexcept override { return packet && packet->closed && !packet->invalid; }
        void Open() override;
        void Close() override;
        /// @brief 撤销两类候选与动态区域, 不撤销上传版本, 访问历史或已经记录的命令.
        void ClearState() override;
        /// @brief 按数值类型清除选中的整组子资源. 深度入口只处理 D32 的深度分量.
        void ClearTextureFloat(Texture *t, TextureSubresourceSet subresources, const Color &clearColor) override;
        void ClearDepthStencilTexture(Texture *t, TextureSubresourceSet subresources, bool clearDepth, float depth,
                                      bool clearStencil, uint8_t stencil) override;
        void ClearTextureUInt(Texture *t, TextureSubresourceSet subresources, uint32_t clearColor) override;
        /// @brief 两个切片分别定位各自矩形. staging 方向由创建参数固定, 读回还须等完成后映射.
        void CopyTexture(Texture *dest, const TextureSlice &destSlice, Texture *src,
                         const TextureSlice &srcSlice) override;
        void CopyTexture(StagingTexture *dest, const TextureSlice &destSlice, Texture *src,
                         const TextureSlice &srcSlice) override;
        void CopyTexture(Texture *dest, const TextureSlice &destSlice, StagingTexture *src,
                         const TextureSlice &srcSlice) override;
        /// @brief 在调用期间复制指定层和 mip 的源行. pitch 以字节计, 不上传行间填充.
        void WriteTexture(Texture *dest, uint32_t arraySlice, uint32_t mipLevel, const void *data, size_t rowPitch,
                          size_t depthPitch) override;
        void ResolveTexture(Texture *dest, const TextureSubresourceSet &dstSubresources, Texture *src,
                            const TextureSubresourceSet &srcSubresources) override;
        /// @brief 普通缓冲按字节区间更新. volatile 仅写零起点的非空前缀, 每次写入另占版本.
        void WriteBuffer(Buffer *b, const void *data, size_t dataSize, uint64_t destOffsetBytes) override;
        void ClearBufferUInt(Buffer *b, uint32_t clearValue) override;
        void CopyBuffer(Buffer *dest, uint64_t destOffsetBytes, Buffer *src, uint64_t srcOffsetBytes,
                        uint64_t dataSizeBytes) override;
        void ClearSamplerFeedbackTexture(SamplerFeedbackTexture *texture) override;
        void DecodeSamplerFeedbackTexture(Buffer *buffer, SamplerFeedbackTexture *texture,
                                          Physara::RHI::Format format) override;
        void SetSamplerFeedbackTextureState(SamplerFeedbackTexture *texture, ResourceStates stateBits) override;
        /// @brief 当前管线需要 push 时须在每次设定候选后提供完整范围, 由原生录制复制数据.
        void SetPushConstants(const void *data, size_t byteSize) override;
        /// @brief 设置图形候选并替换计算候选. 绘制时才消费集合, 几何与附件, 开启动态渲染.
        void SetGraphicsState(const GraphicsState &state) override;
        void Draw(const DrawArguments &args) override;
        void DrawIndexed(const DrawArguments &args) override;
        void DrawIndirect(uint32_t offsetBytes, uint32_t drawCount) override;
        void DrawIndexedIndirect(uint32_t offsetBytes, uint32_t drawCount) override;
        void DrawIndexedIndirectCount(uint32_t paramOffsetBytes, uint32_t countOffsetBytes,
                                      uint32_t maxDrawCount) override;
        /// @brief 设置计算候选并结束当前渲染域. 间接调度参数由本次候选指定.
        void SetComputeState(const ComputeState &state) override;
        void Dispatch(uint32_t groupsX, uint32_t groupsY, uint32_t groupsZ) override;
        void DispatchIndirect(uint32_t offsetBytes) override;
        void SetMeshletState(const MeshletState &state) override;
        void DispatchMesh(uint32_t groupsX, uint32_t groupsY, uint32_t groupsZ) override;
        void DispatchMeshIndirect(uint32_t offsetBytes, uint32_t maxDrawCount) override;
        void DispatchMeshIndirectCount(uint32_t paramOffsetBytes, uint32_t countOffsetBytes,
                                       uint32_t maxDrawCount) override;
        void SetRayTracingState(const RT::State &state) override;
        void DispatchRays(const RT::DispatchRaysArguments &args) override;
        void BuildOpacityMicromap(RT::OpacityMicromap *omm, const RT::OpacityMicromapDesc &desc) override;
        void BuildBottomLevelAccelStruct(RT::AccelStruct *as, const RT::GeometryDesc *pGeometries, size_t numGeometries,
                                         RT::AccelStructBuildFlags buildFlags) override;
        void CompactBottomLevelAccelStructs() override;
        void CopyRaytracingAccelerationStructure(RT::AccelStruct *destination, RT::AccelStruct *source) override;
        void BuildTopLevelAccelStruct(RT::AccelStruct *as, const RT::InstanceDesc *pInstances, size_t numInstances,
                                      RT::AccelStructBuildFlags buildFlags) override;
        void ExecuteMultiIndirectClusterOperation(const RT::Cluster::OperationDesc &desc) override;
        void BuildTopLevelAccelStructFromBuffer(RT::AccelStruct *as, Physara::RHI::Buffer *instanceBuffer,
                                                uint64_t instanceBufferOffset, size_t numInstances,
                                                RT::AccelStructBuildFlags buildFlags) override;
        void ConvertCoopVecMatrices(CoopVec::ConvertMatrixLayoutDesc const *convertDescs, size_t numDescs) override;
        /// @brief 在同一录制内成对记录. 不同计时对象可交错, 未结束的区间会阻止关闭成功.
        void BeginTimerQuery(TimerQuery *query) override;
        void EndTimerQuery(TimerQuery *query) override;
        void BeginMarker(const char *name) override;
        void EndMarker() override;
        /// @brief 模式开关与直接状态操作由图外调用方使用. 切换前必须提交待决用途.
        void SetEnableAutomaticBarriers(bool enable) override;
        void SetResourceStatesForBindingSet(BindingSet *bindingSet) override;
        void SetEnableUavBarriersForTexture(Texture *texture, bool enableBarriers) override;
        void SetEnableUavBarriersForBuffer(Buffer *buffer, bool enableBarriers) override;
        /// @brief BeginTracking 声明已知前态. Set 请求用途, Commit 消费依赖, 永久声明待队列接受才发布.
        void BeginTrackingTextureState(Texture *texture, TextureSubresourceSet subresources,
                                       ResourceStates stateBits) override;
        void BeginTrackingBufferState(Buffer *buffer, ResourceStates stateBits) override;
        void SetTextureState(Texture *texture, TextureSubresourceSet subresources, ResourceStates stateBits) override;
        void SetBufferState(Buffer *buffer, ResourceStates stateBits) override;
        void SetAccelStructState(RT::AccelStruct *as, ResourceStates stateBits) override;
        void SetPermanentTextureState(Texture *texture, ResourceStates stateBits) override;
        void SetPermanentBufferState(Buffer *buffer, ResourceStates stateBits) override;
        void CommitBarriers() override;
        ResourceStates GetTextureSubresourceState(Texture *texture, ArraySlice arraySlice, MipLevel mipLevel) override;
        ResourceStates GetBufferState(Buffer *buffer) override;
        Device *GetDevice() override { return owner.Get(); }
        const CommandListParameters &GetDesc() override { return desc; }

        RefCountPtr<ResourceDevice> owner;
        const CommandListParameters desc;
        std::unique_ptr<Packet> packet;

        /// @brief 仅即时列表可登记池观察. previous 应来自同资源最近一次已接受的录制.
        std::shared_ptr<const GraphicsResourceUse> ObserveResource(Device &, Resource &,
                                                                   const GraphicsResourceUse *) override;
        /// @brief 对选中的二维 RGBA16_FLOAT 颜色链逐级过滤. 基础级的内容由调用方定义.
        bool GenerateMipmaps(Texture *, TextureSubresourceSet) override;

      private:
        /// @brief 接管仅借用当前即时录制. 成功返回物理编号, 归还时按编号撤销权限和可执行状态.
        uint64_t BeginGraphManaged(Device &) override;
        bool EndGraphManaged(uint64_t, bool) noexcept override;
        void TrackGraphTexture(Texture &, TextureSubresourceSet, State) override;
        void TrackGraphBuffer(Buffer &, State) override;
        void RequestGraphTexture(Texture &, TextureSubresourceSet, State) override;
        void RequestGraphBuffer(Buffer &, State) override;
        /// @brief 复制执行器给出的单阶段权限. 上层可在返回后释放传入的范围表.
        void CommitGraphUses(std::span<const GraphTextureUse>, std::span<const GraphBufferUse>) override;
        void RevokeGraphPipelineState() noexcept override;
        void RevokeGraphUses() noexcept override;
        bool TryBeginGraphTimer(TimerQuery &) override;
        /// @brief 公共调用只在所属线程及有效的物理录制中推进. 记录中途失败后禁止提交局部状态.
        template <class F> bool Record(const char *name, F action)
        {
            if (!owner->queue->OnThread() || !owner->Ready())
            {
                return false;
            }
            if (!packet || packet->closed || packet->invalid)
            {
                owner->Report("command requires open recording");
                return false;
            }
            bool ok = Prepare(*owner, name, [&] {
                action(*packet);
                return !packet->tracker.HasErrors();
            });
            if (!ok)
            {
                packet->invalid = true;
            }
            return ok;
        }
        /// @brief 只归还本列表实际取得的即时资格, 不改变尚未提交的物理包.
        void ReleaseClaim() noexcept;
        bool m_Claim{};
    };
}
