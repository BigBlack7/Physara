# Proposal

## Why

D16-T02 要让编辑器在保存、关闭和重新打开后继续创作同一静态场景。现有 v1 已分批接入场景数据和主 View 请求，D16-T01 也已签收模型源恢复合同。当前工作区还缺少关闭场景和跨启动恢复停靠的入口，已固定的外置覆盖图或环境源消失时，保存也可能写入无法定位的引用。 [D16-T02](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t02) · [D16-T01](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t01)

## What Changes

- 完善一个 `Assets/Scenes/*.scene.json` 的往返，覆盖稳定实体、层级/local TRS、静态物体参数、灯与相机、实例源、已支持的材质和纹理覆盖、环境与雾，以及主 View 的导航、可选相机实体、物理镜头/曝光和全部已支持的 requested 设置。沿用现有 v1 键名、可选值默认合同和只读 glTF/GLB 引用。
- 以同一串行文档流程交付 New、Open、Save、Save As 和 Close Scene。关闭成功后进入空的未命名文档。替换前处理未保存修改，打开继续支持冻结和取消，保存继续用独立快照并允许编辑。失败交付可定位原因，活动文档和已有目标文件保持可用。
- 保存前通过既有受控文件入口核对捕获的模型及其实际依赖，并核对外置覆盖图和环境路径仍能从项目根定位。打开候选按 v1 恢复并校验必要 CPU 资产。模型冲突继续使用 D16-T01 的显式恢复入口。
- 正常工作区使用本机用户目录恢复 ImGui 主窗口停靠布局。选择和历史跟随会话及文档身份，主视口显隐继续由现有编辑入口管理。场景文件用于共享创作数据，额外 View 仍归各自会话所有。
- 本次工作包止于 D16-T02。Gizmo 和选择叠加、拾取、截图及阶段端到端验收分别由 D16 后续工作包承接。 [D16 后续工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t03)

## Capabilities

### New Capabilities

### Modified Capabilities

- `scene-document-persistence` 规定 v1 的组合往返、项目根资产引用以及工作区 Close Scene 和未保存处置。
- `editor-session-input` 规定主窗口布局使用本机 ImGui 设置恢复及局部设置失败时的工作区行为。
- `editor-domain-edits` 将关闭场景纳入旧文档历史、选择和待实例化导入的退役合同。

## Impact

- `Editor/Session` 负责 JSON、文件作业和 Scene/View 整体发布。`Engine/Scene` 和 `Engine/Renderer/View` 提供各自的类型化创作值与快照，资产引用沿 `Engine/Asset` 和 Core 文件合同核对。
- `Editor/Panels` 接入关闭动作及复用的未保存提示。Editor 的 ImGui 接入管理本机布局寿命。Runtime 继续在 CPU 边界推进和收拢文件作业。产品操作说明随实施更新。 [架构 2.3](../../../../Docs/Architecture.md#edits) · [架构 3.4](../../../../Docs/Architecture.md#asset-persistence) · [架构 12.3](../../../../Docs/Architecture.md#project-docs) · [构建与操作](../../../../Docs/Build.md)
