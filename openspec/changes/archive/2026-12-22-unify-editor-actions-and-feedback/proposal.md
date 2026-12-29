# Proposal

## Why

[I01-D01-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04) 承接已归档并提交的 [T03](../2026-12-21-integrate-editor-icons/tasks.md#archive-result)。用户展开阴影选项时，准备消息会改变上方内容高度，场景、帧和截图结果分散在不同菜单里，Vulkan 的 VSync 勾选还会让人以为能关闭 FIFO。

## What Changes

- 同一动作在菜单、已有工具栏或底栏和快捷键上共享资格与结果。保留文本、模态、手柄、导航和工作区的输入次序，禁用原因可查。
- 一条稳定的英文摘要指向可展开的详情。区分文档、导入、截图和主视口的当前进度、失败、只读旧图与已恢复历史。让用户能定位、复制原因，并在目标仍有效时经原操作重试。
- 等待、成功、失败和恢复交替出现时，展开项、活动字段及其点击目标保持稳定。截图进度在收起 File 后仍可查，取消只作用于原请求。
- Window 中按后端展示真实同步条件。Vulkan 固定 FIFO 只读，区分已确认和暂不可用。OpenGL 保留请求开关，另示实际区间与拒因。窗口标题独立可编辑。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-session-input` — 同一动作的入口一致性、交互期间的布局和输入归属。
- `editor-diagnostics` — 工作区摘要、详情与恢复依据，区分当前故障和原文档历史，说明窗口同步能力。
- `editor-screenshot-capture` — 捕获菜单以外的请求反馈、取消目标和终态归属。

## Impact

涉及 [Workspace](../../../../Editor/Panels/Workspace.cpp)、[EditorSession](../../../../Editor/Session/EditorSession.cpp)、现有领域面板及 [Runtime 帧结果](../../../../Runtime/Frame.cpp) 到编辑器的交接。同步 [运行指南](../../../../Runtime/Runtime.md) 和 [构建验收入口](../../../../Docs/Build.md#runtime-install)。沿用原生宿主、图提交、文档、截图文件与个人布局合同。Vulkan 界面移除不可兑现的切换，保留已有非界面请求的拒绝行为。无新依赖。

按[试用 16、19](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)和 [D01 整体验收](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01)检查。沿用 [T02 英文范围](../2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)和 T03 窗口图标边界。新键位、诊断面板重组归 D02，文件与导出工作流归 I02，首轮渲染耗时及停滞分析归 I03。
