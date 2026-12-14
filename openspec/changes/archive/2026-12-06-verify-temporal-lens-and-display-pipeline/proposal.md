# Proposal

## Why

[D15-T07](../../../../Docs/History/Initial.md#d15-t07) 是 D15 的阶段出口。T01 至 T06 已交付历史协议、高度雾、HDR TAA、物理景深、Bloom 与 SDR 调色，现需用同一组正常生产输入验证组合后的画质、跨帧连续性和在途寿命，并测得已验证档位的 CPU 与 GPU 成本。 [开发计划](../../../../Docs/History/Initial.md#dev-d15) · [验收合同](../../../../Docs/Architecture/Lifetime.md#tests)

## What Changes

- 冻结一组可复建的静态场景和按接受帧推进的操作序列。在 Forward、Forward+ 与 Deferred 的单样本 Physical Lighting 上核对 None、FXAA 和 HDR TAA 的实际输出。连续帧覆盖相机运动、静态编辑、透明与显露、SSR 建史与接续、曝光、camera cut、路径和 AA 切换以及隐藏恢复。每个关键帧从实际生产者读回 HDR、配对深度和最终显示色。 [三路径](../../../../Docs/Architecture/Frame.md#paths) · [时域](../../../../Docs/Architecture/Output.md#temporal-contract)
- 在同一链路对照 DoF 和 Bloom 开关、灰阶、高亮、超色域色样以及已知覆盖率的编辑 UI。确认实际 HDR 生产顺序和色彩域、视口存储解码、显示线性合成及一次窗口编码。 [镜头](../../../../Docs/Architecture/Output.md#lens-effects) · [显示](../../../../Docs/Architecture/Output.md#display-output)
- 用主 View 和离屏 View 的可区分历史验证在途 resize、取消、Shader 热重载及关闭。按各自图版本与原票据核对旧输出、适用的旁路、恢复与真实退休。 [计划准备](../../../../Docs/Architecture/Frame.md#plan-readiness) · [历史提交](../../../../Docs/Architecture/Lifetime.md#history-commit) · [关闭](../../../../Docs/Architecture/Lifetime.md#shutdown)
- 在既有按需 GPU 采集入口增加 TAA、DoF 和 Bloom 的分项观测。用通过画质门槛的匹配样本报告有效档位、逻辑资源量、CPU 工作与等待、整图和各项 GPU 成本。 [帧统计](../../../specs/render-frame-statistics/spec.md) · [测量合同](../../../../Docs/Architecture/Lifetime.md#benchmark)

## Capabilities

### New Capabilities

### Modified Capabilities

- `display-post-processing` 增加匹配输入下的三路径连续帧和端到端显示等价合同，覆盖画质、生产者身份、历史切换及镜头和 UI 的颜色边界。
- `render-frame-statistics` 增加可定位到接受 View 和提交的时域、镜头分项 GPU 观测及同口径成本比较合同。

## Impact

- Renderer 从正常图提供实际生产版本和存活工作范围。Runtime 沿现有非阻塞统计机制归属分项。Editor 的视口、线性 UI 合成和窗口呈现是验收消费者。 [共享后处理](../../../../Engine/Renderer/Paths/Forward.cpp) · [实际接受与呈现](../../../../Runtime/Frame.cpp) · [分项采集](../../../../Runtime/ScreenTiming.cpp)
- 交付范围为 Windows x64／OpenGL 4.6 的静态场景、现有镜头档位和 SDR sRGB。开发回放和测量材料保存在 `build/d15-t07/`，可复验结果由本 change 留存。D15 阶段出口以独立 A/B 验收、最终验证及归档完成为准。 [开发计划](../../../../Docs/History/Initial.md#d15-t07) · [交付流程](../../../../AGENTS.md#review-loop)
