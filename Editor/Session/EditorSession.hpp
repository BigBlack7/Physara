#pragma once

/// @file
/// @brief Editor 在宿主线程上的会话入口. 从窗口输入发布生成 CPU UI 帧.
/// 会话应用领域意图后向 Runtime 交付视口像素请求及独立的宿主请求.
/// 接入 renderer 时, 同一份封存 UI 还用于准备图内上传与合成, 会话不保存本帧 GraphId.
/// 装配 Scene 后还拥有单文档操作与选择, 文件结果在 CPU 输入边界整体发布.

#include <array>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

#include <Core/Error.hpp>
#include <DeviceHost.hpp>
#include <FolderPicker.hpp>
#include <Renderer/Picking.hpp>

#include "UiFrame.hpp"
#include "Diagnostics.hpp"
#include "SceneDocumentTypes.hpp"
#include "ScreenshotTypes.hpp"

namespace Physara::Editor
{
    struct FrameStatistics;

    /// @brief 一次 Advance 的值结果. 暂停轮次也可以请求归还光标.
    /// closeWindow 优先于 hasDrawData 和其余请求. 确认退出的批次可能已经封存 UI, 不再用于录制.
    struct EditorFrame
    {
        std::optional<bool> screenTiming; ///< 统计面板的采集请求, 由宿主在同一轮消费.
        DiagnosticsDemand diagnostics; ///< 本次布局的值请求. 即使未取得帧槽, 也可更新日志等 CPU 展示.
        bool hasDrawData = false; ///< 本轮是否封存了新帧, 暂停期间为 false.
        bool pickProject{}; ///< 宿主交还本次呈现后, 再打开系统目录选择器.
        bool closeWindow = false; ///< 本轮已确认退出. Runtime 归还尚未录制的呈现取得并停止推进.
        /// @brief 请求相对捕获或归还. 只有归还成功后在等待或轮询前通知会话.
        std::optional<Platform::HostRequest> hostRequest;
        std::optional<Platform::SetWindowTitle> titleRequest; ///< 本轮确认的标题, 消费前保有正文.
        std::optional<Platform::SetWindowVSync> vsyncRequest;
        /// @brief 无可测量布局时为空. 有布局但像素换算失败时, 零范围供 View 报告拒绝.
        std::optional<Renderer::ViewportRequest> viewport; ///< 本轮主 View 与可见布局匹配时发布, 单位为离屏像素.
        bool showOverlays = true; ///< 本会话当前编辑叠加请求. 实际交付还取决于颜色模式与可用资源.
        std::optional<Renderer::SurfacePreviewRequest> surfacePreview; ///< 只用于当前封存 UI 的会话选择.
        ScreenshotActions screenshots; ///< 菜单和详情的截图意图, 未取得帧槽时也可消费.
    };

    /// @brief 仅在当前 CPU 编辑边界之后, 借用同一模型驻留请求及其已验证的 Scene 事务.
    struct ModelAssetPreparation
    {
        std::uint64_t request;
        const Scene::Change *change;
        const Asset::ModelRecord *model;
    };

    /// @brief Runtime 消费的候选退休通知, 请求身份限定可解除的 Renderer owner.
    struct ReleasedModelPreparation
    {
        std::uint64_t request;
        bool adopted; ///< 成功采用的存储转给活动 Scene, 局部撤销则释放准备拥有权.
    };

    /// @brief Fixed 使用默认内存布局, 保留正常 UI 合成与窗口状态, 隔离用户的交互输入.
    /// 模式在创建时选定, 不限制 Runtime 经文档接口发起的显式 Open.
    enum class WorkspaceMode { Interactive, Fixed };

    /// @brief 拥有单窗口 UI context, 工作区, 文档与编辑历史, 输入适配和可选的 RHI renderer.
    /// @note 在宿主 owner 线程创建, 推进和销毁. 会话必须在宿主关闭前析构以恢复原回调.
    class EditorSession final
    {
    public:
        using CreateResult = std::variant<std::unique_ptr<EditorSession>, Core::BoundedText>;

        /// @brief 在就绪宿主上安装唯一活动的 CPU UI 会话并预建字体 atlas.
        /// @return 可推进的独占会话或有界的初始化错误.
        /// @throws std::bad_alloc 会话或内部状态分配失败, 由组合入口统一报告.
        [[nodiscard]] static CreateResult Create(Platform::DeviceHost &host);

        /// @brief 在首个 UI 帧前装配公共 RHI renderer 和固定 ImGui 纹理协议.
        /// @pre renderer.device 为就绪宿主借出的 Device, Shader 包路径在创建期间有效.
        /// @return 成功会话或有界初始化错误. 失败时逆序释放已取得的对象.
        /// @throws std::bad_alloc 会话或 renderer 装配期间的普通 CPU 分配失败.
        [[nodiscard]] static CreateResult Create(Platform::DeviceHost &host, const UiRendererDesc &renderer,
                                                 WorkspaceMode mode = WorkspaceMode::Interactive);
        ~EditorSession();
        EditorSession(const EditorSession &) = delete;
        EditorSession &operator=(const EditorSession &) = delete;

        /// @brief 在首帧前接入实际项目资源根和活动 Scene. 会话拥有 Scene 并负责其整体替换.
        /// @note 只能接入一次, View 须与会话主视口一致. root 取自 Runtime 当前持有的资产服务.
        /// @param remember 允许本机最近记录读写. 固定采样即使传 true 也不启用.
        [[nodiscard]] std::optional<Core::BoundedText>
            AttachSceneDocument(Core::ProjectRoot root, std::unique_ptr<Scene::Scene> scene,
                                const Renderer::View &view, bool remember = false);
        /// @brief 在原生选择器返回后, 下次轮询前交付一次选择. 取消及失败也要隔离返回时的输入.
        void ReceiveProjectChoice(Platform::FolderChoice choice, Renderer::View &view);
        /// @brief 借用活动 Scene, 未接入时为空. 换文档, 切项目成功或会话销毁后失效.
        [[nodiscard]] const Scene::Scene *ActiveScene() const noexcept;
        /// @brief 结束本次活动文档的变更分发, 后续事务从当前内容代开始累积.
        /// @pre Runtime 已将同一活动 Scene 的变更转给全部槽, 包括尚未取得的槽.
        void AcknowledgeSceneRenderChanges() noexcept;
        /// @brief 复制当前文档状态, 主 View 失配或未接入文档时为空.
        /// @note 返回值反映查询时已发布的保存结果和当前创作值. 判断窗口能否退出须使用 RequestWindowClose.
        [[nodiscard]] std::optional<SceneDocumentStatus> SceneStatus(const Renderer::View &view) const;
        /// @brief 借用会话实际建立的 UI 程序内容摘要. 仅 CPU 会话时为空, 跨会话留存须复制.
        [[nodiscard]] std::string_view UiProgramContent() const noexcept;
        /// @brief 返回会话选择, 可包含隐藏实体. 需要对齐已封存面板的绘制方使用 OverlaySelection.
        [[nodiscard]] std::optional<Scene::EntityHandle> Selection() const noexcept;
        /// @brief 仅向本轮图标, 轮廓和手柄交付仍可见且与封存面板一致的选择.
        [[nodiscard]] std::optional<Scene::EntityHandle> OverlaySelection() const noexcept;
        /// @brief 只接受活动 Scene 中仍有效的 handle, 空值清除选择; 选择不改变文档保存版本.
        /// @note 成功重选原实体或再次清空也会撤销旧拾取. 请求无效时不替代已有意图.
        [[nodiscard]] bool Select(std::optional<Scene::EntityHandle> entity) noexcept;

        /// @brief CPU 编辑边界的类型化入口. 当前文档的有效修改和历史共享同一提交路径.
        /// @note Open 冻结期间拒绝文档编辑. 删除或撤销后退役无效选择, 相机回退由同一历史事务处理.
        /// 本地显隐变化保留选择, 同步撤销旧图的拾取资格. 已发出的复制仍由 Runtime 回收.
        [[nodiscard]] std::optional<Core::BoundedText>
            EditScene(Scene::SceneId scene, Renderer::View &view, const Scene::Command &command);
        /// @brief 对活动文档提交完整的主 View 请求. 冻结, 身份失效或预检失败时保留原请求和历史.
        /// @param cameraCut 离散取景传 true, 使相机来源与位姿随同一条历史跳转.
        [[nodiscard]] std::optional<Core::BoundedText>
            EditMainView(Scene::SceneId scene, Renderer::View &view, Renderer::ViewDocumentRequests requests,
                         bool cameraCut = false);
        /// @brief 为活动文档和主 View 撤销或重做会话历史.
        /// @note Open 期间可重放会话显隐. 冻结的文档条目保留原状态和历史游标.
        /// 隐藏视口立即撤销原图命中和未完成的选择意图, 恢复显隐后须等新图呈现.
        /// 显隐本身保留当前选择. 已提交的拾取仍由读回方按原票据回收.
        /// @return 成功, 无可重放记录或文档条目被 Open 门控时返回空, 后两者不移动游标.
        /// 身份失配, 会话停机或领域重放失败时返回原因.
        [[nodiscard]] std::optional<Core::BoundedText>
            ReplayEdit(Scene::SceneId scene, Renderer::View &view, bool undo);

        /// @brief 接收本轮文件意图. 打开和保存的异步结果由 CPU 输入边界推进.
        /// @note New/Close 成功返回时已安装新文档, 调用前从 ActiveScene 借用的指针随即失效.
        /// @return 空值表示意图已接受, 不代表异步 I/O 已成功; 后续进度和错误由 SceneStatus 返回.
        [[nodiscard]] std::optional<Core::BoundedText>
            RequestSceneFile(const SceneFileRequest &request, Renderer::View &view);
        /// @brief 保存当前快照后尝试指定的 New/Open/Close. 仅实际成功且版本匹配才继续.
        /// @pre 调用者已核对本次决定对应的文档和版本. replacement 中的打开目标独立于保存路径.
        /// @param overwrite 未命名文档确认覆盖时传入同名冲突号. 普通保存或首次尝试传零.
        /// @note 已有路径时使用当前路径, 否则使用 saveAs. 接受返回不表示原替换已经完成.
        /// 保存期间的新编辑使继续意图失效, 后续原因由 SceneStatus 返回.
        [[nodiscard]] std::optional<Core::BoundedText> SaveBeforeReplacing(SceneFileRequest replacement,
            const std::filesystem::path &saveAs, Renderer::View &view, std::uint64_t overwrite = 0);
        /// @brief 按操作编号请求取消, 进入替换提交后返回不可取消原因.
        [[nodiscard]] std::optional<Core::BoundedText> CancelSceneFile(std::uint64_t operation) noexcept;
        /// @brief 为当前可编辑文档请求静态模型. 成功准入后由 CPU 边界提交实例.
        [[nodiscard]] std::optional<Core::BoundedText> RequestModelImport(Asset::AssetManager &assets,
            Scene::SceneId scene, const std::filesystem::path &path, std::optional<std::uint32_t> sourceScene = {});
        [[nodiscard]] const SceneImportStatus &ImportStatus() const noexcept;
        /// @brief 取消匹配的实例意图, 其它消费者可继续使用共享解码结果.
        [[nodiscard]] bool CancelModelImport(std::uint64_t operation) noexcept;
        /// @brief 解释原生关闭意图. 无修改且不受在途保存或可回退预览影响时可直接退出, 否则交工作区决策.
        /// @pre 已接入文档时传入其主 View. Runtime 在推进当轮文件结果及 UI 之前调用.
        /// @return false 时宿主应清除原生关闭标记并继续运行; 重复关闭保留已提示或正在保存的决定.
        /// 后续放弃由 EditorFrame::closeWindow 交回, 保存后退出由 AdvanceSceneDocument 交回.
        [[nodiscard]] bool RequestWindowClose(const Renderer::View &view);
        /// @brief 在资产发布后推进文档, 模型实例和待应用的纹理或环境来源, 窗口暂停时也可调用.
        /// @note 先处理文档替换与冻结, 再将仍属于活动 Scene 的候选交给共享编辑历史. 活动手势期间等待.
        /// @return 仅当窗口等待的保存成功且文档仍为捕获版本时返回 true. Runtime 应在取得帧槽前退出.
        /// @param assets Runtime 拥有的当前项目服务. 成功切换时一起替换, 调用前借用不得跨越此边界.
        bool AdvanceSceneDocument(std::unique_ptr<Asset::AssetManager> &assets, Renderer::View &view);
        /// @brief 将模型候选借给持有安全槽的 Runtime. 候选退出后由 TakeReleasedModelAssets 交回原请求.
        [[nodiscard]] std::optional<ModelAssetPreparation> AcquireModelAssets() noexcept;
        /// @brief 发布匹配请求的完整接受或本轮等待/失败原因.
        void ReportModelAssets(std::uint64_t request, Renderer::ViewSettingReason reason,
                               Core::BoundedText detail = {}) noexcept;
        /// @brief 提交, 取消或计划变化后, 在下一次正常准备之前转交退休动作.
        [[nodiscard]] std::optional<ReleasedModelPreparation> TakeReleasedModelAssets() noexcept;
        /// @brief 停止文档操作和结果发布, 撤销未取得提交资格的写入. 须在等待其它作业前调用.
        void StopSceneFilePublication() noexcept;
        /// @brief 停止并等待文档 worker, 同时退役会话对模型和交互的请求.
        void ShutdownSceneDocument() noexcept;
        /// @brief 正常退出时提交本机工作区停靠设置. 失败不影响场景文档或 Runtime 的退出结果.
        [[nodiscard]] std::optional<Core::BoundedText> SaveWorkspaceLayout() const noexcept;

        /// @brief 消费继续运行的输入, 封存 UI 后应用本会话的字段编辑.
        /// @pre 调用方已处理终止条件. input 由本会话借用的宿主发布, 每批按发布顺序最多调用一次.
        /// events 在调用期间有效. 会话只将接入后到达的事件用于交互路由.
        /// @param view 可借用本会话登记的主 View. 面板取快照, 会话应用比例后生成本轮像素请求.
        /// 缺省或身份失配时仍可封存 UI, 可见视口由合成器显示占位.
        /// @param assets 供本轮模型和物理资源路径请求使用. 已准入的结果由 AdvanceSceneDocument 推进.
        /// @param window 可借用活动宿主的窗口设置, 供本轮菜单生成请求和显示回执.
        /// @param statistics 仅在本次布局借用. 宿主轮次, 已接受场景, 异步区间和图明细各有自己的身份.
        /// @param screenshots 借用队列推进前的状态. 返回值只携带新截图来源和指定取消的请求号.
        /// @return 当前 CPU 帧状态, 本轮离屏及独立宿主请求. 暂停时保留待显示的关闭提示, hasDrawData 为 false.
        /// @note 切项目成功或进入下一次 Advance 均结束前一轮封存数据的借用, 并取消未确认的离屏准备值.
        /// 返回后再按本批更新的选择意图处理读回. 图例消费开合操作, 仍匹配的先前点击可以完成.
        [[nodiscard]] EditorFrame Advance(const Platform::HostFrameInput &input, Renderer::View *view = nullptr,
            const Platform::WindowSettings *window = nullptr, Asset::AssetManager *assets = nullptr,
            const FrameStatistics *statistics = nullptr, const ScreenshotSnapshot *screenshots = nullptr);

        /// @brief 冻结两套布局, 场景身份及内容/相机版本, View 文档代和预览模式, 供正常合成匹配候选.
        /// @pre 非空输入来自本次 Advance 后的 View 准备.
        void SetPreparedViewport(const Renderer::PreparedView *prepared) noexcept;
        /// @brief 记录本轮由正常图实际采样并发布的图像依据. 空值使旧输入映射失效.
        /// @pre 非空输入来自本轮实际接受的正常输出, View 已发布该颜色且宿主已确认窗口交换.
        /// @note 只保存关联布局和身份值, 无 PreparedView 或图的借用. 传空同时撤销在途拾取的选择资格.
        /// 候选准备与实际接受分别由 SetPreparedViewport 和本入口管理, 安全 UI 不授予新命中资格.
        /// @param gizmo 本图实际提交的手柄状态. 只有可见命令随正常视口一起接受才可授予新按下资格.
        /// @param icons 仅在实际合成时按绘制顺序移交锚点候选. 空表表示没有候选, 缺席表示没有合成. 遮挡由拾取图确认.
        void SetAcceptedViewport(const Renderer::PreparedView *accepted, const Renderer::View &view,
                                 GizmoPresentation gizmo = GizmoPresentation::Absent,
                                 std::optional<std::vector<Renderer::PickIcon>> icons = std::nullopt) noexcept;

        /// @brief 借用本轮尚未提交的单点请求. 待发落点优先, 已发落点不阻止返回实体拾取.
        /// @note Runtime 在提交或跨轮保存前复制请求. 会话推进, 意图变化或映射退役后须重新查询.
        [[nodiscard]] const Renderer::PickRequest *PendingPick() const noexcept;
        /// @brief 锁存本意图已得到提交, 后续轮只接受相同身份的结果.
        void ObservePickSubmission(std::uint64_t id) noexcept;
        /// @brief 准备, 录制或查询失败时仅收束同号意图并保留具体原因, 选择保持现值.
        void DiscardPick(std::uint64_t id, std::string_view reason) noexcept;
        /// @brief 按复制的真实生产相机结算放置点. 原文档或呈现映射失效时丢弃.
        /// @pre 读回方已确认本次提交完成且映射成功. value 是落点程序写出的原始单像素位型.
        void CompletePlacement(const Renderer::PickRequest &request, std::uint32_t value,
                               const Renderer::View &view) noexcept;
        /// @brief 本轮输入处理完后应用命中或背景, 仍须匹配原请求与当前实体代.
        /// @note 过期背景也不能清空选择. 命中还须确认该实体当前的本地可见性.
        /// @pre 读回方已确认提交和查询完成, 并用该次捕获表解码. 只有合法的零索引传空值.
        /// @return 已应用选择时为 true. 过期结果不覆盖当前选择, 复制资源的退休仍由读回方负责.
        [[nodiscard]] bool CompletePick(const Renderer::PickRequest &request,
            std::optional<Scene::EntityHandle> entity, const Renderer::View &view) noexcept;
        /// @brief 将本轮逻辑窗口位置映射为左上原点的有效图像 UV. 裁掉的区域和留边返回空.
        /// @note 仅在本轮布局有匹配的正常已接受图像时可用; 输入归属由调用者另行判断.
        [[nodiscard]] std::optional<std::array<double, 2>> ViewportImageUv(double x, double y) const noexcept;

        /// @brief 为本轮封存帧准备图内合成, 将几何与上传字节复制到调用方的帧槽存储.
        /// @param extentPixels 与本次输入发布一致的实际像素尺寸. 无帧或零尺寸返回空值.
        /// @pre 在构图和打开列表前调用. 目标格式及像素范围由 BuildGraph 核对.
        /// arena 由调用方持有. 批次借用的字节区段须保持有效至 Finish 或 Cancel.
        /// @param outputs 仅在准备期间借用. 正常候选须匹配 View 身份与比例请求代.
        /// 测试图核对渲染布局, 场景色核对两套布局和本轮准备的生产来源. 失配时改用占位并撤销命中.
        /// @param mode 上传压力模式重建占位; SafeUi 只接受同一 View 的只读旧输出快照或无输出.
        /// 安全图按当前矩形显示旧尺寸并标注恢复状态, 不能把它发布为本轮请求结果.
        /// @param omitGizmo 上传容量不足时, 对同一封存帧省去手柄列表.
        /// 重建候选前须先销毁旧图并取消旧准备值, 然后再清理帧槽载荷和绑定.
        /// @see PreparedUiFrame::BuildGraph
        /// @return 无工作, 可构图的准备值或有界原因. 同时只允许一份活动准备值.
        [[nodiscard]] PrepareUiResult PrepareUiFrame(Platform::WindowExtent extentPixels,
                                                     Core::FrameArena &arena,
                                                     const Renderer::PreparedViewOutput &outputs = {},
                                                     UiFrameMode mode = UiFrameMode::Normal,
                                                     SurfacePreviewInput surface = {}, bool omitGizmo = false);

        /// @brief 只读检查本轮封存的 Viewport token 是否仍有实际像素消费者.
        [[nodiscard]] bool HasViewportSample(Platform::WindowExtent extentPixels) const noexcept;
        /// @brief 检查按本轮栅格拟合后的预览图像是否仍覆盖实际像素.
        [[nodiscard]] bool HasSurfacePreviewSample(Platform::WindowExtent extentPixels,
                                                   Renderer::ViewExtent raster) const noexcept;
        /// @brief 仅记录已接受的预览历史. 本轮占位原因随对应图内采样选择显示.
        void ReportSurfacePreview(const SurfacePreviewStatus &status) noexcept;
        /// @brief 更新主视口编辑叠加的准备或准入原因. Frame 详情显示正文, 空值撤下上次提示.
        void ReportViewportOverlay(std::optional<Core::BoundedText> reason) noexcept;
        /// @brief 基础字体曾由完整有效 UI 提交接受, 用于区分启动必需项失败与普通帧取消.
        [[nodiscard]] bool BaseFontReady() const noexcept;
        /// @brief 记录当前主视口及窗口的独立结果. 失败正文和原文档在本次调用内复制.
        /// @pre 主线程在本轮 Advance 后, 下一次文档推进前调用. view 为本轮主 View.
        /// @param display 本轮实际窗口交接. 无确认时传缺省值, 不复用最近场景的票据.
        /// @param source 本轮有主图错误时传 Viewport, 即使最先失败的是窗口合成.
        /// @note 未呈现或无关输出不能确认主视口恢复. 最迟在下次可绘制的 Advance 中展示.
        void ReportFrameOutcome(const Renderer::View &view, FrameRecovery recovery, FrameDisplay display,
                                const std::optional<Core::BoundedText> &primary,
                                const std::optional<Core::BoundedText> &additional, FrameFailureSource source) noexcept;
        /// @brief 结算当前文档的独立离屏出口. main 仅用于读取原文档路径, 空请求表示该出口已撤回.
        /// @pre 与 ReportFrameOutcome 在同一文档上结算. 请求和错误只借用到本次调用返回.
        /// @note submission 是这个请求实际取得的发布票据, 不能使用窗口提交号代替.
        void ReportOffscreenOutcome(const Renderer::View &main, const Renderer::ViewportRequest *request,
                                    std::uint64_t submission, const std::optional<Core::BoundedText> &error) noexcept;

        /// @brief 注册已初始化的单样本 RGBA8/SRGBA8 二维 SRV, 以实际格式解释采样域.
        /// @pre 资源来自会话的 Device, owner 提供真实状态和定义过的允许采样范围.
        /// @return 本会话的逻辑身份或有界错误. 会话持有纹理, 绑定留到图执行期创建.
        [[nodiscard]] UiTextureResult RegisterUiTexture(RHI::Texture &texture, UiTextureImport imported);

        /// @brief 结束驻留纹理的新解析, 已准备或已发的引用沿各自的 owner 退休.
        /// @return 本次注销有效的驻留条目时为 true.
        [[nodiscard]] bool UnregisterUiTexture(UiTextureId id) noexcept;

        /// @brief 根据本轮 Advance 的窗口末值完成光标归还后的输入恢复.
        /// @pre 本轮归还请求已由宿主确认成功, 调用方尚未等待或轮询下一批事件.
        /// @note 已恢复焦点且可渲染时同步指针并开放输入. 仍失焦或暂停时等待有效发布.
        void CompleteCursorRelease();

    private:
        EditorSession();
        [[nodiscard]] static CreateResult CreateImpl(Platform::DeviceHost &host, const UiRendererDesc *renderer,
                                                     WorkspaceMode mode);

        struct State;
        std::unique_ptr<State> m_State;
    };
}
