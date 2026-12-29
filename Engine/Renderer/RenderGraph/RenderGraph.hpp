#pragma once

/// @file
/// @brief 提供帧内图的声明入口, 持有导入和延迟 Pass 数据, 并限制执行期的资源查询权限.
/// Seal 固定编译所需的记录. 回调由执行方按编译顺序调用, 物理资源由执行方解析.

#include "GraphResources.hpp"

#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "Core/FrameArena.hpp"

namespace Physara::RHI
{
    class GraphRecording;
}

namespace Physara::Renderer
{
    class RenderGraph;
    class PassPreparation;
    namespace Detail
    {
        class GraphCompiler;
        class GraphExecutor;
    }

    /// @brief 从执行入口观察该设备 callback 的同步 Error/Fatal, 借用调用方当次诊断区间.
    /// @note IsClear 返回自取样起是否仍无 Error/Fatal. 观察函数保持非抛出, 只读, 并可在各阶段反复调用.
    struct GraphExecutionDiagnostics
    {
        const void *scope = nullptr;
        bool (*isClear)(const void *) noexcept = nullptr;

        /// @brief 分项计时回调的调用方状态, 借用至本次图执行返回.
        void *timerOwner = nullptr;
        /// @brief 在每个存活 Pass 前传回声明时的 PassId. 回调通过当前接管对象启动同设备查询.
        /// 无查询且设备诊断干净时继续执行. 非空查询已经开始, 由 Record 结束, 提交后由查询所有者解析.
        RHI::TimerQuery *(*beginPassTimer)(void *, PassId, RHI::GraphRecording &) = nullptr;

        /// @brief 可选的同步观察入口. 仅显式经过 PassResources::SetGraphicsState 的命令会通知观察者.
        /// @note owner 借用至录制返回, Pipeline 仅在本次回调内借用. 收到通知不能证明命令已成功提交.
        void *pipelineOwner = nullptr;
        void (*observePipeline)(void *, PassId, const RHI::GraphicsPipeline *) noexcept = nullptr;

        [[nodiscard]] bool IsClear() const noexcept { return !isClear || isClear(scope); }
    };

    /// @brief 执行方提供的物理资源查询, 输入为当前 Pass 已授权的版本, 用途和规范范围.
    class PassResourceResolver
    {
    public:
        virtual ~PassResourceResolver() = default;
        /// @return 返回与声明匹配的物理对象, 尚不可用时返回空指针.
        /// @note access 只在本次调用期间有效, 解析方保活对象至 execute 返回.
        [[nodiscard]] virtual RHI::Texture *Resolve(const TextureAccess &access) noexcept = 0;
        [[nodiscard]] virtual RHI::Buffer *Resolve(const BufferAccess &access) noexcept = 0;
    };

    /// @brief 当前 Pass 的查询入口. 一条同版本且同用途的声明必须覆盖所请求的完整范围.
    /// @note 查询结果借用至回调返回. 首次查询失败后, Resolve 和 BindingSet 返回空, 错误由调用入口报告.
    class PassResources final
    {
    public:
        /// @brief 透传一次图形状态设置. 可选观察只登记该 Pass 的使用, 提交成功另由出口回执确认.
        /// @pre commands 是本次执行回调借用的列表. 原生错误仍由执行器在录制边界检查.
        void SetGraphicsState(RHI::CommandList &commands, const RHI::GraphicsState &state) const
        {
            commands.SetGraphicsState(state);
            if (m_Diagnostics.observePipeline)
            {
                m_Diagnostics.observePipeline(m_Diagnostics.pipelineOwner, m_Pass.id, state.pipeline);
            }
        }

        PassResources(const PassResources &) = delete;
        PassResources &operator=(const PassResources &) = delete;

        /// @brief 查询已授权的纹理或缓冲. 省略 range 表示资源的整个图内允许范围.
        /// @return 借用的 RHI 对象, 身份, 范围, 权限或解析失败时返回空指针.
        /// @note 查询已声明的写用途还须持有该版本的写权限. 回调对返回对象的访问限于该用途和范围.
        [[nodiscard]] RHI::Texture *Resolve(TextureId id, GraphUsage usage,
                                            std::optional<TextureRange> range = std::nullopt) noexcept;
        [[nodiscard]] RHI::Buffer *Resolve(BufferId id, GraphUsage usage,
                                           std::optional<RHI::BufferRange> range = std::nullopt) noexcept;

        /// @brief 借用为本 Pass 准备的附件对象. 没有附件的 Pass 或独立 InvokePass 返回空.
        [[nodiscard]] RHI::Framebuffer *Framebuffer() const noexcept { return m_Framebuffer; }
        /// @brief 按本 Pass prepare 的创建次序借用 BindingSet. 未准备的索引使本 Pass 失败.
        [[nodiscard]] RHI::BindingSet *BindingSet(std::size_t index) noexcept;

    private:
        friend class RenderGraph;
        friend class PassPreparation;
        friend class Detail::GraphExecutor;
        PassResources(const RenderGraph &graph, const PassDeclaration &pass, PassResourceResolver &resolver) noexcept
            : m_Graph(graph), m_Pass(pass), m_Resolver(resolver)
        {
        }

        template <typename Id, typename Range, typename Declaration, typename Use, typename ResolveFn>
        auto ResolveDeclared(Id id, GraphUsage usage, const std::optional<Range> &range,
                             const std::deque<Declaration> &resources, ResolveFn resolve, Range *resolvedRange) noexcept;
        [[nodiscard]] RHI::Texture *ResolveTexture(TextureId id, GraphUsage usage,
                                                   const std::optional<TextureRange> &range,
                                                   TextureRange *resolvedRange) noexcept;
        [[nodiscard]] RHI::Buffer *ResolveBuffer(BufferId id, GraphUsage usage,
                                               const std::optional<RHI::BufferRange> &range,
                                               RHI::BufferRange *resolvedRange) noexcept;
        void Fail(GraphErrorCode code, std::string_view stage, std::string_view resource, std::string_view reason,
                  std::optional<std::uint32_t> version = std::nullopt) noexcept;

        const RenderGraph &m_Graph;
        const PassDeclaration &m_Pass;
        PassResourceResolver &m_Resolver;
        RHI::Framebuffer *m_Framebuffer = nullptr;
        std::span<const RHI::BindingSetHandle> m_BindingSets;
        GraphExecutionDiagnostics m_Diagnostics;
        std::string_view m_RhiStage;
        GraphFailure m_Failure;
    };

    /// @brief 同步 setup 借用的声明入口, 暂存读写和导出直至 Pass 整体成功.
    /// @note 合同拒绝时返回 false 或空身份并保留首个诊断. Builder 只在该次 setup 内有效.
    /// 容器存储异常由 AddPass 处理. 省略范围时使用整个允许范围, 显式范围须非空且完整位于其中.
    class PassBuilder final
    {
    public:
        PassBuilder(const PassBuilder &) = delete;
        PassBuilder &operator=(const PassBuilder &) = delete;

        /// @brief 核对用途与内容后登记指定版本的读取.
        /// @note 纹理复制及普通阶段的联合用途由编译器核对, 包括 packed depth/stencil 的传输范围.
        [[nodiscard]] bool Read(TextureId id, GraphUsage usage, std::optional<TextureRange> range = std::nullopt);
        [[nodiscard]] bool Read(BufferId id, GraphUsage usage, std::optional<RHI::BufferRange> range = std::nullopt);

        /// @brief 已初始化结构化表只声明实际索引的行, 同时授权精确的完整表绑定.
        /// @param rows 从物理 Buffer 起点计的连续完整记录, 决定内容依赖和 PassResources 的可查询范围.
        /// @param binding 同一字节坐标下的 SSBO 绑定区间, 由编译器核对设备对齐和大小.
        /// @pre 调用方已按本次提交的索引证明所有实际访问的行. 绑定区间须由初始导入内容覆盖.
        [[nodiscard]] bool ReadIndexedRows(BufferId id, RHI::BufferRange rows, RHI::BufferRange binding);

        /// @brief 将本 Pass 已声明的同版本, 同范围 CopySource 读取标记为图内读回.
        /// @note 省略范围时选择整个允许范围. 重复标记共用索引, 无匹配读取时拒绝候选 Pass.
        /// 标记随 Pass 发布, 由编译器作为活性根消费. 请求与结果的寿命由读回消费方管理.
        [[nodiscard]] bool MarkReadback(TextureId id, std::optional<TextureRange> range = std::nullopt);
        [[nodiscard]] bool MarkReadback(BufferId id, std::optional<RHI::BufferRange> range = std::nullopt);

        /// @brief 从当前版本写入, 返回本次 setup 内可引用的新版本. 纹理写的内容由 ops 说明.
        /// @note 候选版本随 Pass 一起发布, AddPass 失败后不得使用候选身份.
        /// @note Buffer 的 CopyDestination 和 StorageWrite 完整定义声明区间. StorageReadWrite 先读取该区间的旧内容.
        /// 纹理的 StorageWrite 使用 Discard 和完整覆盖, StorageReadWrite 使用 Load. 读改写绑定通过返回的新版本查询.
        [[nodiscard]] TextureId Write(TextureId id, GraphUsage usage, const TextureWriteOps &ops,
                                      std::optional<TextureRange> range = std::nullopt);
        [[nodiscard]] BufferId Write(BufferId id, GraphUsage usage,
                                     std::optional<RHI::BufferRange> range = std::nullopt);

        /// @brief 核对外部用途与内容后, 将指定版本和范围登记为外部消费根.
        /// @param ownerWrite 给 ShaderRead 纹理的拥有者保留后继更新权限, 用于 UI 托管图像.
        /// @note 导出随本 Pass 一起发布, 回调查询权限来自 Read 和 Write.
        [[nodiscard]] bool Export(TextureId id, ExportUsage usage, std::optional<TextureRange> range = std::nullopt,
                                  bool ownerWrite = false);
        [[nodiscard]] bool Export(BufferId id, ExportUsage usage, std::optional<RHI::BufferRange> range = std::nullopt);

    private:
        friend class RenderGraph;
        PassBuilder(const RenderGraph &graph, PassId id, std::string_view name);

        template <typename Id, typename Range, typename Declaration, typename Use>
        [[nodiscard]] std::optional<Range> Validate(Id id, const std::optional<Range> &requested,
                                                     const std::deque<Declaration> &resources);
        template <typename Id, typename Declaration, typename Use>
        [[nodiscard]] std::size_t LatestVersion(Id id, const Declaration &resource) const noexcept;
        template <typename Use, typename Id, typename Range, typename Declaration>
        [[nodiscard]] bool RequireContent(Id id, const Range &range, const Declaration &resource);
        /// @brief Buffer 读的共同校验入口, 可核对预先定义的结构化绑定与实际行之间的关系.
        [[nodiscard]] bool ReadBuffer(BufferId id, GraphUsage usage, std::optional<RHI::BufferRange> requested,
                                      std::optional<RHI::BufferRange> indexedBinding);
        template <typename Use, typename Id, typename Range, typename Declaration>
        [[nodiscard]] bool MarkReadbackUse(Id id, const std::optional<Range> &requested,
                                           const std::deque<Declaration> &resources);
        bool Fail(GraphErrorCode code, std::string_view name, std::uint32_t version, std::string_view reason) noexcept;

        const RenderGraph &m_Graph;
        PassId m_Id;
        std::string_view m_Name;
        std::vector<PassUse> m_Uses = std::vector<PassUse>(0);
        std::vector<GraphExport> m_Exports = std::vector<GraphExport>(0);
        std::vector<std::size_t> m_ReadbackUses = std::vector<std::size_t>(0);
        GraphFailure m_Failure;
    };

    /// @brief 帧内声明图. 图持有资源描述, 导入引用和延迟 Pass 对象, 只读记录供后续编译使用.
    /// @pre 调用方在创建前预留专用 arena, 并在图销毁后再复用. 图独占从构造游标起的尾部.
    /// @note 图操作由同一调用方串行调度, 包括 const 的 InvokePass. setup 和 execute 均同步完成.
    class RenderGraph final
    {
    public:
        /// @brief 取得一张独立的图代并记住专用 arena 的初始游标.
        /// @param importDevice 受保留出口所属的设备身份, 借用至图销毁. 纯 CPU 构图可省略.
        /// @throws std::bad_alloc 无法建立声明表时.
        explicit RenderGraph(Core::FrameArena &arena, RHI::Device *importDevice = nullptr);
        /// @brief 逆序销毁拥有型 Pass 对象, 再将 arena 游标退回图构造时的位置.
        ~RenderGraph();
        RenderGraph(const RenderGraph &) = delete;
        RenderGraph &operator=(const RenderGraph &) = delete;

        /// @brief 创建无内容的逻辑资源. 成功返回版本 0, 失败时图不新增身份.
        [[nodiscard]] GraphResult<TextureId> CreateTexture(const RHI::TextureDesc &desc);
        [[nodiscard]] GraphResult<BufferId> CreateBuffer(const RHI::BufferDesc &desc);

        /// @brief 持有已存在的 RHI 对象. 同一对象只接受等价的规范范围, 状态和内容声明.
        /// @pre 调用方传入外部 owner 使用的规范 RHI 对象.
        /// @note 省略 range 导入整个资源. defined 提供允许范围内的部分有效内容, 与整范围简写互斥.
        /// 等价导入始终返回版本 0, 冲突时保留原记录.
        [[nodiscard]] GraphResult<TextureId> ImportTexture(const RHI::TextureHandle &texture, ImportState states,
            std::optional<TextureRange> range = std::nullopt, std::span<const TextureRange> defined = {});
        /// @brief 部分有效的 Buffer 通过借用区间声明, 图复制并规范化其覆盖.
        /// @pre contentDefined 为 true 时, 通过整范围简写声明, 不同时提供已定义区间.
        /// @note defined 的起点相对物理 Buffer. 覆盖恰好铺满 range 时与整段有效的简写共用版本 0.
        [[nodiscard]] GraphResult<BufferId> ImportBuffer(const RHI::BufferHandle &buffer, ImportState states,
            std::optional<RHI::BufferRange> range = std::nullopt,
            std::span<const RHI::BufferRange> defined = {});

        /// @brief 重新导入该设备的已接受 ShaderRead 出口. 使用实际接受状态和已有的精确有效范围.
        /// @note 省略 range 使用完整出口. ownerWrite 仅适用于已明确允许 owner 更新的纹理.
        /// 默认返回只读引用. 同一内容版本可被多个调用方读取, 各自的写权限随本次导入确定.
        /// 等价导入共用版本 0. 图在其生命周期内持有传入的固定快照, Pass 的访问仍限于声明范围.
        [[nodiscard]] GraphResult<TextureId> ImportTexture(const GraphRetainedResource &retained,
            RHI::ResourceStates final, std::optional<TextureRange> range = std::nullopt, bool ownerWrite = false);
        [[nodiscard]] GraphResult<BufferId> ImportBuffer(const GraphRetainedResource &retained,
            RHI::ResourceStates final, std::optional<RHI::BufferRange> range = std::nullopt);

        /// @brief 标记外部读用途. 省略 range 表示资源的整个图内允许范围.
        /// @return 成功时为空. 拒绝时保留此前的导出记录.
        [[nodiscard]] GraphFailure Export(TextureId id, ExportUsage usage,
                                          std::optional<TextureRange> range = std::nullopt, bool ownerWrite = false);
        [[nodiscard]] GraphFailure Export(BufferId id, ExportUsage usage,
                                          std::optional<RHI::BufferRange> range = std::nullopt);

        /// @brief 在专用 arena 构造 Data 后同步运行 setup, 成功才发布声明与延迟回调.
        /// @tparam Data 可默认初始化且析构不抛异常, 对齐不超过 FrameArena 的能力.
        /// @param name 诊断名称, 字符在本次调用期间有效, 成功后由图保存副本.
        /// @param setup 返回 true 表示接受候选 Pass. setup 取得的 Builder 和 Data 引用限于本次调用.
        /// @param execute 为无捕获的函数入口. Data 必须拥有延迟使用的值或引用寿命足够的帧存储.
        /// @note 构图期候选失败后放弃该图, 已发布记录可用于诊断. 回调不得重入声明或消费操作.
        template <typename Data, typename Setup>
        [[nodiscard]] GraphResult<PassId> AddPass(std::string_view name, Setup &&setup,
                                                 GraphFailure (*execute)(PassResources &, const Data &) noexcept)
        {
            return AddStoredPass<Data>(name, std::forward<Setup>(setup), execute, nullptr);
        }

        /// @brief 保留无回调声明的拒绝路径, nullptr 无需指定回调签名.
        template <typename Data, typename Setup>
        [[nodiscard]] GraphResult<PassId> AddPass(std::string_view name, Setup &&setup, std::nullptr_t)
        {
            using Execute = GraphFailure (*)(PassResources &, const Data &) noexcept;
            return AddStoredPass<Data>(name, std::forward<Setup>(setup), Execute{}, nullptr);
        }

        /// @brief 声明借用即时命令列表的 Pass. prepare 可选, 在清除前建立本 Pass 的绑定集合.
        /// @note 执行器管理本次接管和状态请求. 调用方持有列表的打开, 关闭和提交职责.
        /// execute 同步借用列表及已准备对象, 按声明的版本和范围发出命令. 录制用途由执行器提交和撤销.
        /// Indexed Draw 的逐顶点索引值由数据提供方保证对应的读取落在声明范围内.
        template <typename Data, typename Setup>
        [[nodiscard]] GraphResult<PassId> AddPass(
            std::string_view name, Setup &&setup,
            GraphFailure (*execute)(PassResources &, const Data &, RHI::CommandList &) noexcept,
            GraphFailure (*prepare)(PassPreparation &, const Data &) = nullptr)
        {
            return AddStoredPass<Data>(name, std::forward<Setup>(setup), execute, prepare);
        }

        /// @brief 结束声明, 固定供编译和回调消费的记录.
        /// @return 封存成功时为空. 已拒绝候选 Pass 的图无法封存, 原记录仍可读取.
        /// @note 封存只切换阶段. 用途组合, 依赖和存储预算由 CompileRenderGraph 检查.
        [[nodiscard]] GraphFailure Seal() noexcept;

        /// @brief 独立调用已封存且空闲的图中无需命令列表的 Pass.
        /// @note 执行方负责按计划选择 Pass 并准备物理资源. 此入口检查图代与阶段, 并限制本次查询权限.
        /// @return 返回首个查询错误或 execute 自身的结果. 失败后调用方负责停止后续消费.
        [[nodiscard]] GraphFailure InvokePass(PassId id, PassResourceResolver &resolver) const noexcept;

        /// @brief 借用图内记录. 用途, 版本索引和导出在构建期间可能失效, Seal 后稳定至图销毁.
        [[nodiscard]] const std::deque<TextureDeclaration> &Textures() const noexcept { return m_Textures; }
        [[nodiscard]] const std::deque<BufferDeclaration> &Buffers() const noexcept { return m_Buffers; }
        [[nodiscard]] std::span<const GraphExport> Exports() const noexcept { return m_Exports; }
        [[nodiscard]] const std::deque<PassDeclaration> &Passes() const noexcept { return m_Passes; }
        /// @brief 构图时即取得身份, 即使声明或编译被拒绝仍可用作诊断关联.
        [[nodiscard]] std::uint64_t Generation() const noexcept { return m_Generation; }

    private:
        friend class PassBuilder;
        friend class PassResources;
        friend class Detail::GraphCompiler;
        friend class Detail::GraphExecutor;

        /// @brief 阻止 setup 或消费期间重入图操作, 作用域结束时恢复调用边界.
        struct Activity
        {
            explicit Activity(bool &active) noexcept : flag(active) { flag = true; }
            ~Activity() { flag = false; }
            bool &flag;
        };

        using Invoke = GraphFailure (*)(void *, PassResources &, RHI::CommandList *) noexcept;
        using Prepare = GraphFailure (*)(void *, PassPreparation &);

        /// @brief 将 arena 中的具体 Pass 类型与图的统一回调表连接. 每项随同索引的 Pass 发布.
        struct PassCallback
        {
            void *data;
            void (*destroy)(void *) noexcept;
            Invoke invoke;
            Prepare prepare;
            bool requiresCommands;
        };

        /// @brief 以稳定地址存放拥有型数据和类型化执行入口.
        template <typename Data, typename Execute>
        struct StoredPass
        {
            using PrepareData = GraphFailure (*)(PassPreparation &, const Data &);
            Data data{};
            Execute execute;
            PrepareData prepare;
        };

        /// @brief 共用 Pass 构造与发布事务. 回调签名决定消费时是否必须提供列表.
        template <typename Data, typename Setup, typename Execute>
        [[nodiscard]] GraphResult<PassId> AddStoredPass(
            std::string_view name, Setup &&setup, Execute execute,
            typename StoredPass<Data, Execute>::PrepareData prepare)
        {
            using Stored = StoredPass<Data, Execute>;
            constexpr bool RequiresCommands =
                std::is_invocable_v<Execute, PassResources &, const Data &, RHI::CommandList &>;
            static_assert(std::is_nothrow_destructible_v<Data>);
            static_assert(alignof(Stored) <= Core::FrameArena::MaxAlignment);

            const auto stage = std::string_view("AddPass");
            if (auto failure = CheckBuilding(stage, name))
            {
                return *failure;
            }
            if (m_Passes.size() == MaxIndex || !execute)
            {
                m_Poisoned = true;
                const auto code = execute ? GraphErrorCode::OutOfStorage : GraphErrorCode::InvalidUsage;
                const auto reason = execute ? "Pass index space exhausted" : "Missing execute callback";
                return Detail::MakeGraphError(code, stage, name, {}, reason);
            }

            // 失败时先析构候选, 再撤回它占用的 arena 尾部. 已发布 Pass 的地址保持稳定.
            const std::size_t start = m_Arena.Used();
            const auto memory = m_Arena.Allocate(1, sizeof(Stored), alignof(Stored));
            if (memory.empty())
            {
                m_Poisoned = true;
                return Detail::MakeGraphError(GraphErrorCode::OutOfStorage, stage, name, {}, "Pass arena exhausted");
            }

            Activity activity(m_Active);
            struct PendingStorage
            {
                Core::FrameArena &arena;
                std::size_t start;
                bool published = false;

                ~PendingStorage()
                {
                    if (!published)
                    {
                        arena.Rewind(start);
                    }
                }
            } storage{m_Arena, start};

            try
            {
                // 临时 owner 管理已构造的对象, 先于存储回退析构. setup 只积累候选声明.
                std::unique_ptr<Stored, decltype(&DestroyPass<Stored>)> value(
                    ::new (static_cast<void *>(memory.data())) Stored{.execute = execute, .prepare = prepare},
                    &DestroyPass<Stored>);
                const PassId id{static_cast<std::uint32_t>(m_Passes.size()), m_Generation};
                PassBuilder builder(*this, id, name);
                const bool accepted = std::invoke(std::forward<Setup>(setup), builder, value->data);
                if (builder.m_Failure)
                {
                    m_Poisoned = true;
                    return *builder.m_Failure;
                }
                if (!accepted)
                {
                    m_Poisoned = true;
                    return Detail::MakeGraphError(GraphErrorCode::SetupFailed, stage, name, {},
                                                  "Setup rejected this Pass");
                }

                // 发布声明成功后, 对象的析构责任随回调表转给图.
                PublishPass(builder, {value.get(), &DestroyPass<Stored>, &InvokeStoredPass<Data, Execute>,
                                      prepare ? &PrepareStoredPass<Stored> : nullptr, RequiresCommands});
                storage.published = true;
                static_cast<void>(value.release());
                return id;
            }
            catch (const std::bad_alloc &)
            {
                m_Poisoned = true;
                return Detail::MakeGraphError(GraphErrorCode::OutOfStorage, stage, name, {},
                                              "Could not store Pass declarations");
            }
            catch (const std::length_error &)
            {
                m_Poisoned = true;
                return Detail::MakeGraphError(GraphErrorCode::OutOfStorage, stage, name, {},
                                              "Pass declaration table is full");
            }
            catch (...)
            {
                m_Poisoned = true;
                return Detail::MakeGraphError(GraphErrorCode::SetupFailed, stage, name, {},
                                              "Setup or Pass data construction threw");
            }
        }

        template <typename Stored>
        static void DestroyPass(void *value) noexcept
        {
            std::destroy_at(static_cast<Stored *>(value));
        }

        /// @brief 从统一回调表取回具体 Data. 需要命令列表时已由调用入口验证.
        template <typename Data, typename Execute>
        [[nodiscard]] static GraphFailure InvokeStoredPass(void *value, PassResources &resources,
                                                          RHI::CommandList *commands) noexcept
        {
            const auto &stored = *static_cast<const StoredPass<Data, Execute> *>(value);
            if constexpr (std::is_invocable_v<Execute, PassResources &, const Data &, RHI::CommandList &>)
            {
                return stored.execute(resources, stored.data, *commands);
            }
            else
            {
                return stored.execute(resources, stored.data);
            }
        }

        /// @brief 将同一个拥有型 Data 借给可选的准备阶段.
        template <typename Stored>
        [[nodiscard]] static GraphFailure PrepareStoredPass(void *value, PassPreparation &preparation)
        {
            const auto &stored = *static_cast<const Stored *>(value);
            return stored.prepare(preparation, stored.data);
        }

        /// @brief 使用已建立的 Pass 查询上下文分派回调, 并汇合查询和录制诊断.
        [[nodiscard]] GraphFailure InvokePreparedPass(PassResources &resources, RHI::CommandList *commands)
            const noexcept;

        [[nodiscard]] GraphFailure CheckBuilding(std::string_view stage, std::string_view name) const noexcept;
        void PublishPass(PassBuilder &builder, PassCallback callback);

        /// @brief 合并等价导入承诺的固定内容范围, 保持规范声明的允许范围和本次导入权限独立.
        /// @pre 调用方已核对同一池项和入口事实. 比较保护范围时使用各出口原有的快照范围.
        void KeepImportSnapshot(GraphRetainedResource &current, const GraphRetainedResource &incoming);

        template <typename Id, typename Range>
        [[nodiscard]] GraphFailure ExportResource(Id id, ExportUsage usage, std::optional<Range> range,
                                                  bool ownerWrite = false);
        template <typename Id, typename Declaration>
        [[nodiscard]] GraphResult<Id> DeclareResource(std::string_view stage, std::deque<Declaration> &resources,
                                                      const typename Declaration::Description &desc,
                                                      std::optional<typename Declaration::AccessRange> requested,
                                                      const typename Declaration::ResourceHandle &imported,
                                                      std::optional<ImportState> state,
                                                      std::span<const typename Declaration::AccessRange> defined = {},
                                                      const GraphRetainedResource &retained = {},
                                                      std::shared_ptr<const RHI::GraphicsResourceUse> importUse = {},
                                                      bool writable = true);
        template <typename Id, typename Declaration>
        [[nodiscard]] GraphResult<Id> ImportRetained(std::deque<Declaration> &resources,
            const GraphRetainedResource &retained, RHI::ResourceStates final,
            std::optional<typename Declaration::AccessRange> requested, bool writable);

        static constexpr auto MaxIndex = (std::numeric_limits<std::uint32_t>::max)();

        Core::FrameArena &m_Arena;
        std::size_t m_ArenaStart;
        std::uint64_t m_Generation;
        RHI::Device *m_ImportDevice; ///< 借用设备身份, 仅用于已接受池导入的归属核对.
        std::deque<TextureDeclaration> m_Textures;
        std::deque<BufferDeclaration> m_Buffers;
        /// @brief 同一规范导入可能接管多个不同的快照保护. 主持有放在资源声明中, 其余只在需要时保存.
        std::optional<std::vector<GraphRetainedResource>> m_AdditionalImportSnapshots;
        std::deque<PassDeclaration> m_Passes;
        std::vector<PassCallback> m_Callbacks = std::vector<PassCallback>(0);
        std::vector<GraphExport> m_Exports = std::vector<GraphExport>(0);
        mutable bool m_Active = false;
        bool m_Sealed = false;
        bool m_Poisoned = false;
    };
}
