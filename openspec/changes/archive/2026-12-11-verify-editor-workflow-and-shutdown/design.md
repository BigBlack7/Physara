# Design

## Context

D16-T01 至 T06 已归档。当前产品在 `RunEditor` 的终止判断中直接消费 `closeRequested`，工作区内的 `Close Scene` 另由 `DocumentPanel` 解释。`SceneDocuments` 已串行化文件工作，维护 Scene 和主 View 的保存版本，支持带版本的放弃授权和保存后继续。Host 已有 `SetCloseRequested` 请求，可在回调之外清除原生关闭标记。 [提案](proposal.md) · [主循环](../../../../Runtime/Main.cpp) · [文档面板](../../../../Editor/Panels/DocumentPanel.cpp) · [文档 owner](../../../../Editor/Session/SceneDocuments.cpp) · [原生输入合同](../../../specs/window-input/spec.md#requirement-publish-close-intent-without-destroying-the-window)

当前 `RunEditor` 和 `RunProduct` 结束时收拢应用持有者，宿主随后接手 RHI 包的退休。`DrainWork` 可区分实际完成、受控退出收拢和 context 不可用。`FinishTimer` 已在 `Present` 前登记已接受输出，关闭统计仍需核对实际终态。D05 的失败证据、D06 的资产到窗口回放与 D16 的分功能验收提供已有判据。 [RHI 收拢](../../../../RHI/OpenGL/Submission.cpp) · [已接受帧](../../../../Runtime/Frame.cpp) · [D05 失败验收](../2026-11-15-handle-frame-graph-failures/tasks.md) · [D06 原生回放](../2026-11-17-verify-static-asset-to-window/tasks.md) · [D16-T06 最终验证](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md#a-final-verify)

## Goals / Non-Goals

**Goals**

- 固定一条能定位输入、当前文档、实际画面和持久化结果的产品回放，以真实退出状态证明关闭合同。
- 复用文档事务、输入、帧槽、图和后端完成协议。功能修改限于窗口关闭确认及本包证据复现的合同缺口。

**Non-Goals**

- 支持矩阵、可复用性能与压力基准、运行包交付由 D17 分阶段验收。 [开发计划](../../../../Docs/History/Initial.md#dev-d17)

## Decisions

<a id="editor-replay"></a>
### 1. 沿工作区输入与接受帧回放

在 `build/d16-t07/` 部署配置匹配的产品、包和测试资源副本，使用 exe 所在目录作为项目根。在副本中变更源和另存文档，为回放进程设置独立的 `LOCALAPPDATA`，收集截图和 `imgui.ini`。采用已获授权的 `ForwardReference` 场景与同组 glTF、几何和环境。记录活动设备/驱动、实际窗口与 framebuffer 尺寸、视口布局、相机、采样/效果配置及资产和执行输入身份。操作借助正式工作区控件或原生输入进入。直接调用领域命令的检查可补充定界，焦点、菜单和全局快捷键的验收取自实际编辑输入。 [参考资产与许可](../../../../Assets/README.md#forward-参考场景) · [产品入口与操作](../../../../Docs/Build.md) · [资源定位](../../../../Runtime/Resources.cpp)

| 顺序 | 固定操作 | 可区分的结果 |
| --- | --- | --- |
| 打开与导航 | File > Open Scene 打开参考文档，选择导航相机与 Physical Lighting。用视口导航手势改变取景，等待 Forward 正常受光色接受。 | 文档版本及路径与打开结果匹配。取景变化可由相机姿态及同场景的标记位置检出。 |
| 领域编辑 | 修改 `receiver` 的一项基色覆盖，将 `day` 的强度由 96 lux 改为 48 lux，用 Gizmo 沿正 X 平移 `receiver`。通过 Ctrl+Z 与 Ctrl+Y 重放一次拖动。 | 逐次编辑、撤销和重做的状态与接受帧相符，以使用同一源节点的 `receiver-copy` 对照实例覆盖的隔离。灯的变更单独取前后帧。预设色样、位移、光照响应和像素容差在采样前冻结。 |
| 切换与消费 | 依次请求 Forward+ 与 Deferred，在受支持的单样本 Physical Lighting 下启用 Bloom Low，以自发光标样观察效果。对一个可见标样进行拾取，从相同受光流程请求 ViewOutput PNG，并在等待时继续一个具备资格的输入轮次。 | 受理配置与实际接受帧分开核对，匹配的路径与效果有新输出及可辨像素。拾取更新对应的 Hierarchy 选择。解码截图符合生产帧身份、像素范围和颜色源，文件发布在读回完成后。其它截图出口复用 T05 分源证据。 |
| 保存与重开 | Save Scene As 到副本的另一路径，等到保存成功后 Close Scene，再在同一工作区打开已保存文档。选择 Physical Lighting 后取得新接受帧。 | 从 JSON 按稳定 ID 核对本地 TRS、覆盖与灯参数，核对主 View 姿态及已保存的请求。实际路径与效果重新接受，旧选择、历史和手势退役，文件来源原始字节可复核。 |

阶段出口再用一个兼容的源刷新验证 `Refresh source` 到 `Adopt candidate` 的衔接，使用受控的完成时序观察旧版画面和新版接纳。待消费的旧文档拾取与受影响的截图在切换文档前布置，观察过期及请求退休。可用同一次重开核对旧结果的失效。面板可见性、票据与预算归属检查以本次会话定位，隐藏成本优先引用 T06 的签收配对证据，核对当前改动是否触及其测量输入。 [资产刷新](../../../specs/editor-asset-browser/spec.md#requirement-control-model-refresh-and-observe-the-effective-binding) · [截图失效](../../../specs/editor-screenshot-capture/spec.md#requirement-preserve-request-identity-through-cancellation-and-target-changes) · [T06 配对测量](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md#signed-comparison)

<a id="close-intent"></a>
### 2. 在 CPU 输入边界确认窗口关闭

Runtime 先检查终止性的 poll limit 与运行失败，然后解释原生关闭意图。已有未保存内容时，经 Host 请求边界回置原生关闭标记，让真实呈现链继续服务确认界面。工作区的关闭提示持有活动文档身份及 Scene、主 View 的持久化版本。任一版本更新时，旧确认交互失效，提示保留路径草稿并要求重新选择。EditorSession 在当轮领域编辑之后复查确认的完整版本，再向 Runtime 返回退出决定。`Close Scene` 仍是安装空 Scene 的文件动作。窗口暂停时继续有限事件等待，待工作区恢复交互后显示尚有效的决定。 [Runtime 合同](specs/runtime-lifecycle/spec.md#requirement-separate-event-decisions-from-idle-waiting) · [Host 请求](../../../../Platform/Input.hpp) · [当前文档状态](../../../../Editor/Session/SceneDocumentTypes.hpp)

取消消费该意图并保留当前文档。放弃在应用边界重新匹配确认版本。保存后关闭将退出跟进绑定到串行文件 owner 接受的保存操作和捕获版本，由同一保存完成分支确认结果。保存仍可继续编辑，文件失败、取消、新编辑或切换文档使该跟进结束，状态显示实际保存结果与尚未处理的修改。已有的在途操作继续按串行规则结算，待定关闭复用现有提示并避免重复发起写入。即时确认在录制前给 Runtime；若当轮已经取得呈现，则通过现有取消边界释放。只依赖某轮 `modified` 变为 false 会把无关保存或文档替换当成关闭授权。 [文件发布合同](../../../specs/scene-document-persistence/spec.md#requirement-acknowledge-only-the-saved-document-and-operation)

<a id="shutdown-order"></a>
### 3. 在停止发布后按所有权收拢

用 CPU 退出决定统一截断下一轮接单、发布、准备及提交。在等待任何 worker 前，由文档和截图 owner 撤销尚未取得文件提交资格的写入。各 owner 通过现有取消和 join 收拢资产、文档、Shader 与截图作业。尚未取得提交资格的临时结果按各自提交边界清理，已进入提交的工作记录真实文件结果。临时回放通过门控让确实已开始的作业跨过关闭决定，并在等待 join 时释放测试门控。 [资产关闭](../../../../Engine/Asset/AssetManager.cpp) · [Shader reload](../../../../Engine/Shader/Reload.cpp) · [截图生命周期](../../../../Runtime/ScreenshotReadbacks.cpp) · [关闭合同](../../../../Docs/Architecture/Lifetime.md#shutdown)

退出按 FrameSlot、图输出和活动呈现的实际阶段处理。已发 GPU 访问由原生工作包继续持有。Editor、Renderer 和帧局部对象交还逻辑引用与输入回调后，Host 按现有预检收拢物理依赖，未完成的原生包、上传和删除队列仍由正确的 context 保活。可用设备先按有效完成证明收拢，只有丢失可靠完成证明时才使用退出专用 `glFinish` 路径。首次故障发生在退出等待时，成功收拢后仍继续原生删除，原始故障保留到退出结果。后续清理新失败或设备已确认不可用时，完成 CPU 侧释放并将剩余原生对象交给 context 销毁。观测从停止提交延伸至释放 validation、raw device、context/window、GLFW 和 Diagnostics。部分初始化和重复关闭按相同的逆依赖原则核对。 [帧槽合同](specs/frame-slot-lifecycle/spec.md) · [宿主设备交接](../../../../Platform/RhiDeviceHost.cpp) · [后端排空](../../../../RHI/OpenGL/Submission.cpp)

<a id="failure-replay"></a>
### 4. 在实际生产边界复验故障

沿 D05 的 native 检查入口选代表性故障，必要的注入只影响开发回放。保留错误首因、实际处理分支、票据、现有资源引用与结果终态。普通帧和安全图使用实际合成窗口。观察原生删除发生在合适的 context 与完成边界，线程退出由 join 和工作状态确认，宿主释放另用同进程重新创建核对。 [架构验证合同](../../../../Docs/Architecture/Lifetime.md#tests) · [原生宿主释放合同](../../../specs/native-window-host/spec.md#requirement-release-native-ownership-completely-and-repeatably)

| 边界 | 原生验证判据 |
| --- | --- |
| 部分初始化 | 隔离运行包中让必需 UI 包加载失败，核对已取得宿主等 owner 逆序释放、有界首错、退出 1。支持首次字体上传的既有失败检查按实际输入复用或复跑。 |
| 主图与安全图 | 主图在 Open 前失败，确认安全 UI 可接受且不会确认失败场景。再让安全图也拒绝，观察同一取得仅取消一次且不发生新录制、复制或交换，后继正常帧可接受，正常关闭返回 0。对已经发命令的失败沿既有前缀退休检查复验。 |
| fence 创建、查询 | 各在一笔确实已发的原生工作上触发一次，分别核对创建失败无成功票据、查询失败保留原票据但不标为正常完成。用有真实有效 context 的 Fatal 核对等待有效 fence 或退出收拢，以及证明完成前无资源复用。 |
| 接受后交换失败 | 核对已接受 View 与相应统计仍按原票据结算，代表性未完成查询保留 `closed` 空时长，原交换错误可辨且退出 1。 [既有接受后呈现检查](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification) |
| 原生不可用 | 在隔离原生宿主回放取得确实不可重新绑定的 owner context 或原生 reset/loss 事实。可在关闭边界解除测试专属的 WGL context 绑定并撤销该 context，使宿主的恢复调用取得实际原生失败。观察此后没有 GL 录制、等待、映射或删除，CPU owner 和宿主销毁完成。受控 `GL_CONTEXT_LOST` 返回值可复验运行中的锁存分支，单独记载为注入覆盖。 |

## Risks / Trade-offs

- 旧图或占位可能掩盖导航、编辑和路径没有生效。记录实际被采样的画面与接受票据，使用可区分的标样，与源内参数和文件双向核对。
- 同一个关闭结果可能来自工作已结束或期间被取消。关闭前记录 job、文件提交阶段、读回提交和待完成证据，关闭后核对最终文件、引用、原生名字、回调和 worker 状态。区分真实 native 调用结果与人为推迟观察。
- 自然 GPU reset 的可用性取决于环境。原生不可用路径需要实际平台事实，注入结果注明边界。相关环境缺失时保留待验收项并记明限制。 [验证停止条件](../../../../.agents/skills/physara-verification/SKILL.md#测试预算与停止条件)

## Migration Plan

沿现有产品入口、资源目录与场景 v1 进行验证，既有文档作为打开和往返用例。将原生关闭的确认方式更新到构建与运行说明，阶段验收与回放证据随 change tasks 留存。 [文件合同](../../../specs/scene-document-persistence/spec.md) · [构建与运行说明](../../../../Docs/Build.md)
