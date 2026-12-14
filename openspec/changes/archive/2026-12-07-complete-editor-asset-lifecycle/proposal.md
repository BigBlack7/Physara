# Proposal

## Why

[D16-T01 · 完成资产浏览、重导入与卸载](../../../../Docs/History/Initial.md#d16-t01) 以 D15 已验收的正常渲染入口为基础。现在可以按路径导入模型并固定实例版本，编辑器还缺少浏览项目资产、确认采用新源及释放目录持有资源的完整流程。源文件变化后，用户需要知道正在编辑哪个版本，以及怎样恢复可保存、可重开的场景。

## What Changes

- 在现有工作区加入可停靠的资产浏览面板。按类型和路径过滤模型、普通纹理和环境，使用有界的异步目录与缩略图，显示当前加载状态、固定版本及相关源诊断。
- 将模型重导入接到同一 CPU 资产服务。候选先验证同源实例的源节点、Primitive 和材质槽及现有覆盖，再按现有图与驻留预算准备 GPU 资源。明确确认后，在帧边界为同一文档组一次采用候选，保留兼容的创作内容。
- 为无法证明映射的模型提供可定位的冲突和显式重新实例化入口。将待重导入资产与当前可用版本同时呈现，并通过现有场景文件边界报告仍引用旧源的保存冲突。
- 提供显式卸载，解除资产服务与浏览器的拥有引用，撤销过期待处理动作。活动实例、快照和 GPU 在途资源按各自寿命继续有效，重新加载取得安全的版本身份。
- 本 change 交付 D16-T01。D16-T02 承接场景字段与工作区持久化，后续视口、拾取、截图和全流程验收由原工作包交付。场景文件继续使用 v1 与只读 glTF/GLB 引用合同。

## Capabilities

### New Capabilities

- `editor-asset-browser` — 工作区浏览与过滤、按需缩略图、资产状态和源诊断，以及重导入、确认、冲突解决和卸载意图。

### Modified Capabilities

- `cpu-asset-publication` — 区分源失效与显式卸载，释放目录持有的载荷，确保被撤销的结果和重新加载的身份安全。
- `static-scene` — 经证明的固定模型版本换绑、同组提交、显式重新实例化及失配处理。
- `static-gpu-residency` — 候选静态资源的图内准备、真实接受资格、旧代保护及回收。
- `render-graph-contract` — 将已导入顶点页和索引页的精确版本与范围交给后继绘制，作为候选几何上传的真实图尾消费者。
- `scene-document-persistence` — 将现有固定源校验接入重导入恢复，明确同源分组和激活后保存、重开的可观察结果。

## Impact

- `Engine/Asset` 与 `Engine/Core` 提供受控目录和只读版本状态。导入继续沿用设备无关的 CPU 作业。
- `Engine/Scene` 提供类型化源绑定事务。EditorSession 连接现有文档与编辑历史、选择和浏览动作，面板消费快照并提交意图。
- `Engine/Renderer` 与 Runtime 在正式 RenderGraph 中准备并确认精确的候选驻留范围，复用 UI token 及实际提交后的资源保活。
- 采用 [资产](../../../../Docs/Architecture/Scene.md#asset-types)、[持久化](../../../../Docs/Architecture/Scene.md#asset-persistence)、[GPU 驻留](../../../../Docs/Architecture/Frame.md#gpu-residency) 和 [编辑输出](../../../../Docs/Architecture/Output.md#editor-output) 合同。现有 OpenGL profile 与公开 RHI 为实现边界。
