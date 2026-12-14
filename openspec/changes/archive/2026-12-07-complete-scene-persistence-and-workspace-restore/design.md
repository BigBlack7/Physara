# Design

## Context

当前 `SceneDocuments` 已持有活动 `Scene`、主 View 身份、路径、两类已保存 revision 和单文件作业槽。它在后台读取和构造候选，在会话边界预检 View 并安装完整文档。读写器已覆盖 v1 的扩展材质和 D15 View 字段。当前 `SaveSnapshot` 核对模型及其固定依赖，外置实例纹理和环境则直接编码路径。 [文件事务](../../../../Editor/Session/SceneDocuments.cpp) · [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [v1 写入](../../../../Editor/Session/SceneDocumentWrite.cpp)

`DocumentPanel` 和工作区现有四个文件动作及未保存模态。直接请求通过 `EditorSession::RequestSceneFile` 清理待应用意图，保存后继续则由 `SceneDocuments::Advance` 发起，关闭也需要走统一的文档切换资格。`GlfwPlatform` 在创建 ImGui context 时把 `IniFilename` 置空，目前只在内存保留停靠状态。 [会话装配](../../../../Editor/Session/EditorSession.cpp) · [文件面板](../../../../Editor/Panels/DocumentPanel.cpp) · [ImGui 接入](../../../../Editor/ImGui/GlfwPlatform.cpp)

## Goals / Non-Goals

**Goals**

- 由 Scene 和主 View 分别提供类型化创作值，由一个会话事务协调恢复、保存确认和旧文档退役。兼容已发布 v1，且旧版文档可从同一工作区入口打开后继续保存。
- 明确受控项目资产、各文档版本和本机布局各自的生命周期。沿原生 Windows 产品入口验证真实文件和工作区行为。 [场景架构](../../../../Docs/Architecture/Scene.md#asset-persistence) · [领域编辑](../../../../Docs/Architecture/Scene.md#edits)

**Non-Goals**

- 视口 Gizmo、选择叠加、异步读回和阶段出口按后续 D16 工作包交付。窗口关闭和运行计数上限由 Runtime 的终止合同处理。跨会话由用户通过 File 打开要继续编辑的场景。 [D16 后续范围](../../../../Docs/History/Initial.md#d16-t03) · [受控退出](../../../../Docs/Architecture/Lifetime.md#shutdown)

## Decisions

### 1. 沿现有领域记录补齐 v1 往返<a id="document-roundtrip"></a>

保留 `Scene::EntityRecord`、稀疏覆盖、`SceneEnvironment`、`HeightFogMedium` 和 `ViewDocumentRequests` 作为创作权威。Editor 文件边界分别核对读取、写入、缺省及领域校验。按这组直接消费者核对实际组合，修正有证据的遗漏或不对称。引入新文档版本需要迁移规则，通用反射还会把 Runtime 字段纳入序列化边界。这里的已有类型和键名足以表达本工作包内容。 [实体与场景记录](../../../../Engine/Scene/Scene.hpp) · [实例覆盖](../../../../Engine/Scene/SceneMaterial.hpp) · [主 View 请求](../../../../Engine/Renderer/View.hpp)

| v1 记录 | 本轮逐项核对 |
| --- | --- |
| `entities` | 稳定 `id`、名称、可空父级、local TRS（含合法非均匀及有符号缩放）、`visible`、`meshRenderer.castsShadow`。检查方向灯、点灯、聚光灯各自已支持参数，及透视/正交投影。透视 `far: null` 保留无限远，世界数据和运行期 handle 在恢复时重建。 |
| 实例源与材质 | 核对路径、所选 glTF scene、`sourceVersion`、`sourceRef`、Primitive 槽和保存后的实体集合。材质覆盖含核心 PBR、alpha、双面、emissive strength、IOR/specular、clearcoat、sheen、anisotropy、iridescence、transmission、volume、dispersion。省略字段继承，显式零、false、等于源值和显式无限继续各自表达。合法配方按多个 Primitive 或独立实例覆盖。 |
| 纹理槽 | 核对五个核心槽及 `specular`、`specularColor`、`clearcoat`、`clearcoatRoughness`、`clearcoatNormal`、`sheenColor`、`sheenRoughness`、`anisotropy`、`iridescence`、`iridescenceThickness`、`transmission`、`volumeThickness`。对照槽索引、用途、外置路径和源图像继承。保存稀疏 `texCoord`、sampler 的过滤和环绕、`offset`、`scale`、`rotation`。 |
| `environment` | 按需合并路径、xyzw 朝向、强度、独立 lighting/sky 和高度雾介质。只雾、只环境和并存沿各自选项合同。环境标定从当前 CPU 源获得。 |
| `mainView` | 保存导航 `cameraPose` 与可空 `cameraEntityId`。计划中的 `physicalLens` 由现有 `requested.physicalCamera` 的七个物理镜头与曝光字段表达。其它 requested 字段为 `renderScale`、`antiAliasing`、`opaquePath`、`dispersionQuality`、`ambientOcclusion`、`contactShadows`、`screenSpaceReflections`、`heightFog`、`depthOfField`、`bloom`、`colorGrading`。恢复缺省沿新建 View 的相应请求合同。 |

按候选 Scene 解析实体相机，实体投影来自已验证的组件，导航位姿和物理镜头请求始终随文档恢复。使用 `PrepareDocumentUpdate` 在 Scene 发布前完成 View 预检，再在同一个编辑边界安装两者。由 View 在得知新 Scene 身份后按实际正常帧确认输出。预览诊断、GPU 就绪状态、票据、历史纹理、其它 View 和窗口设置由各自 owner 管理。 [类型化恢复](../../../../Engine/Renderer/View.hpp) · [完整 v1 合同](../../../specs/scene-document-persistence/spec.md) · [本轮增量](specs/scene-document-persistence/spec.md)

### 2. 核对保存快照的版本证据与路径证据

Save/Save As 在现有 owner 边界捕获自持实体、主 View 请求、环境及雾，记录文档身份、两个 revision 和目标。文件 worker 保留按固定模型核对实际依赖字节的路径，沿 D16-T01 的同组判定、Windows 别名和旧 v1 摘要合同。外置实例纹理与环境存的是路径。对快照内这两类引用复用 Core 的词法校验及实际普通文件定位，按引用和允许目录合并重复查询，缺失或越界时在编码提交前返回对应资源诊断。 [资产输入](../../../../Editor/Session/SceneDocumentAssets.cpp) · [受控文件接口](../../../../Engine/Core/ResourceIO.hpp) · [T01 前置](../../../../Docs/History/Initial.md#d16-t01)

模型摘要用于证明其 node 和 Primitive 定位仍成立。给外置图和环境也写摘要会把现有路径语义改成版本绑定，给每次保存重新解码又会重复资产作业。选择检查保存时的可定位性，Open 再由已有 Asset 和候选验证取得届时可用的 CPU 内容。两次操作之间磁盘变化按 Open 的真实结果处理。保存继续由 `ResourceCommit` 裁决取消和同目录安全替换的提交顺序。 [资产核对](../../../../Engine/Asset/SourceVerification.hpp) · [安全替换](../../../../Engine/Core/ResourceIO.cpp)

### 3. 复用单文档准入、继续和退役路径<a id="document-retirement"></a>

File 菜单为 Close Scene 产生与 New/Open 同源的替换意图。无修改时可以直接关闭。有修改时复用 Save and Continue、Discard、Cancel，未命名场景在保存阶段接受 Save As 路径。放弃绑定确认时的文档身份和两个 revision。保存后继续绑定原动作，成功登记捕获的保存版本和路径后，仅在该版本仍匹配当前文档时应用原请求。保存中的其它编辑可照常提交。

Close Scene 与 New 共享空 Scene 及缺省文档请求的构建和安装，新空文档有独立身份且无路径。空文档使已有始终可编辑的工作区及 Runtime 装配继续有有效输入，引入无 Scene 运行状态会波及每个产品消费者。统一直接替换和保存后继续触发的会话退役。接受 Open 后冻结持久化编辑和相应 Undo，处理依赖结果期间只收拢属于旧文档的待应用意图。成功安装才退役选择及旧历史，Open 失败或取消仍保留旧文档可编辑状态。Close Scene 结束旧文档的在途导航、普通导入、浏览器采用及属性编辑资格，并清理与旧文档关联的文件错误及恢复提示。共享 Asset 作业及 GPU 引用由其现有 owner 决定继续和退休。 [会话入口](../../../../Editor/Session/EditorSession.hpp) · [编辑历史](../../../../Editor/Commands/EditHistory.cpp) · [退役合同增量](specs/editor-domain-edits/spec.md)

关闭场景与退出程序分开处理。Runtime 终止轮次停止接收文档工作，先取消或收拢文件 worker，再释放 Asset、View 及其发布目标。已进入文件提交的操作按真实结果结束。终止后的作业完成只供收拢。 [Runtime 入口](../../../../Runtime/Main.cpp) · [运行期合同](../../../specs/runtime-lifecycle/spec.md)

### 4. 在 ImGui 接入边界恢复本机停靠布局<a id="workspace-layout"></a>

规划默认路径为 `%LOCALAPPDATA%/Physara/imgui.ini`，由 Windows 当前用户的绝对本机设置位置解析。ImGui 接入持有该本机设置路径和 context。首次 `NewFrame` 前，把有界读取取得的布局交给 ImGui；正常退出时在 context 销毁前由 ImGui 导出实际布局。使用稳定的面板 ID 和首次使用的缺省停靠规则。对未建立布局的会话保留已有设置，写入失败作为可恢复的本机布局问题处理。产品测试使用隔离的本机设置目录。 [主窗口停靠](../../../../Docs/Architecture/Scene.md#editor-input) · [布局增量](specs/editor-session-input/spec.md)

沿 ImGui 内置设置格式，只在平台/UI 边界读写必要的本机文件。读入限制与导出上限一致，读取失败或无可用记录时使用缺省停靠。保存先完成独占的同目录暂存写入并检查关闭，再替换上一份本机布局；有多个会话时以最后一次成功关闭为准。场景的 Core IO 仍以 `Assets` 为入口。若把布局置于场景目录，切换文档会改变共享文件且把机器路径带入创作流程；采用每用户文件能让同一安装在不同工作目录中恢复布局。各面板显隐、选择、模态草稿和 Undo 在新会话按原 owner 建立缺省状态，当前会话换场景只更新与旧文档关联的身份。 [面板和稳定 ID](../../../../Editor/Panels/Workspace.cpp) · [文档边界](../../../../Docs/Architecture/Scene.md#asset-persistence)

## Risks / Trade-offs

- 同一实例成功打开却在再次保存时丢掉显式覆盖或源定位 → 两次写出间以独立预期核对持久化字段和生效覆盖，利用多个合法配方使各槽各有可区分的值。
- 保存前源变化或 Open 沿用旧缓存 → 分别保留模型内容证据和外置引用路径证据。失败保留活动版本和目标文件，已保存的新路径由匹配回执确认。
- 关闭继续意图、迟到文件回执或导入写入切换后的文档 → 用活动 Scene 身份、两个 revision 和文件操作编号约束从准入到发布的全程，由统一边界收拢旧文档意图。
- 无权限、缺席或读到不完整的本机布局 → 默认工作区可用，布局通过独立的可失败边界发布。文件错误不挪用场景保存结果。

## Migration Plan

既有 v1 可直接打开，已有省略字段按各自缺省恢复。用同一写入器继续编辑保存即可；部署初次使用由 ImGui 创建该用户的布局。需回退程序版本时，场景仍以已发布的 v1 键名和源约束读取，本机布局是独立文件。 [v1 主规格](../../../specs/scene-document-persistence/spec.md) · [构建与产品入口](../../../../Docs/Build.md)
