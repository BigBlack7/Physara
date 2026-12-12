# Proposal

## Why

[D17-T05 · 完成可重建运行包与用户入口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t05) 是 OpenGL 基线的最后一个工作包。[T01 覆盖表](../2026-12-11-verify-opengl-baseline-conformance/coverage.md#coverage-build) 和 [T04 压力验收](../2026-12-12-verify-opengl-soak-and-resource-pressure/tasks.md#a-final-verify) 已有正式产品证据，当前工程仍缺少把程序、同配置 Shader、运行库和有授权的资源一起交给用户的安装入口，单独复制 exe 无法还原可编辑的工作区。

## What Changes

- 在当前 Windows x64 / MSVC 工程提供可从空构建目录复现的安装流程。分开交付 Release 用户运行包与供本机验证的 Debug 布局，均可整体换目录，在没有源码、开发工具路径或旧缓存的环境启动。
- 将同次构建的唯一产品、基础 UI、全部可按需请求的 Shader、必要运行库和[四份 Forward 参考输入](../../../../Assets/README.md#forward-参考场景)纳入交付。随包提供离线可读的使用说明、来源和许可，排除开发产物及许可未确认的素材。
- 保持空文档和可见编辑器为默认入口。明确从安装副本定位资源、用户数据及显式开发源码的边界，区分基础 UI 启动失败与场景资源不可用时的可恢复诊断。
- 用实际安装副本验证启动、打开、物理受光、编辑、另存、重开和退出。按候选身份核对三路径、AA、目标静态 glTF/GLB profile、已测设备和既有基线证据，形成 D17 出口依据。

## Capabilities

### New Capabilities

### Modified Capabilities

- `project-baseline` 增加按配置重建与安装、运行依赖与授权材料、使用说明和交付验收要求。
- `runtime-lifecycle` 增加安装后资源定位及资源故障在正式入口的可观察结果。

## Impact

涉及根及模块 CMake、[Runtime 资源装配](../../../../Runtime/Resources.cpp)、Editor 和 Renderer 的既有包消费者、[构建与运行说明](../../../../Docs/Build.md)及 [D17 当前阶段](../../../../Docs/Developments/Developments.md#current-stage)。沿用 Shader 构建与热重载、场景文档、参考资产和 RHI 合同。覆盖 T05 全部目标，保留当前开发构建入口与命令行兼容性。范围止于可搬移目录及其验收，不引入安装器、自动更新、对外发布、第二个程序入口、额外渲染 profile 或 Vulkan。
