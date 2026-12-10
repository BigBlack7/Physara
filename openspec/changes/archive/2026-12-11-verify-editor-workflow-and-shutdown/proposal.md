# Proposal

## Why

[D16-T07](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07) 是 D16 的阶段出口。T01 至 T06 已交付资产操作、场景持久化、操纵器、GPU 拾取、截图和诊断，本包需要证明这些功能能在同一编辑会话中协作，并验证失败或退出时仍能收拢在途工作。当前 Runtime 收到原生关闭意图后直接退出，活动文档有未保存修改时需要先由编辑器处理用户选择。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [关闭合同](../../../../Docs/Architecture.md#shutdown)

## What Changes

- 固定一条 Windows x64 / OpenGL 4.6 静态场景回放。在正常工作区打开、导航、编辑实例材质与灯、用 Gizmo 修改静态物体并撤销重做，切换实际渲染路径与效果，拾取和截图，保存后重开。以接受的视口画面、请求回执及重新读取的文档核对同一条链路。 [验证合同](../../../../Docs/Architecture.md#tests) · [功能闭环](../../../../Docs/Architecture.md#feature-closure)
- 将原生窗口关闭接入未保存版本的确认。取消后继续当前工作区，显式放弃仅授权关闭确认过的版本，保存后关闭取决于匹配版本的实际保存成功。 [既有文档合同](../../../specs/scene-document-persistence/spec.md#requirement-operate-scene-documents-from-the-product-workspace)
- 验证关闭与尚在执行的资产、文档、Shader、截图和 GPU 查询交错时的停止、取消、提交与退休。覆盖部分初始化、主图与安全图失败、fence 创建与完成查询失败、提交已接受但呈现失败，以及原生设备不可用。沿各 owner 修复当前回放证实的缺口，核对运行结果、首错和真实释放顺序。 [关闭与失败](../../../../Docs/Architecture.md#shutdown) · [异步消费](../../../../Docs/Architecture.md#readbacks)

## Capabilities

### New Capabilities

### Modified Capabilities

- `scene-document-persistence` 增加正常编辑工作区从打开、编辑与消费输出到保存重开的组合合同。
- `runtime-lifecycle` 增加原生关闭的文档确认合同，细化已接受与未获可靠完成证明的 GPU 工作在正常、Fatal 与设备不可用时的终止合同。
- `frame-slot-lifecycle` 明确待确认的窗口关闭继续走正常帧槽协议，在退出获准后停止录制并收拢最后的实际使用。

## Impact

- 编辑器持有关闭处置与文档版本，Runtime 决定何时终止输入轮次，Platform 和 OpenGL RHI 继续持有原生呈现与完成状态。资产、Shader、Renderer 和读回服务是现有的直接协作者。 [产品入口](../../../../Runtime/Main.cpp) · [会话状态](../../../../Editor/Session/EditorSession.hpp) · [宿主接口](../../../../Platform/DeviceHost.hpp)
- 工作包范围为现有 OpenGL 静态编辑能力和退出闭环。开发回放、故障注入和临时资源放在 `build/d16-t07/`。D17 承接全支持矩阵、可复用性能基准、长时压力及运行包交付。 [D17 入口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#dev-d17)
