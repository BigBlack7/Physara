# 旧 D18 / D19 编号对照

> 本页保留早期计划的引用语义和当时的开发建议。执行新任务请查[迭代封面](../Iteration.md#current-stage)。初始任务保留在[已封存总表](Developments.md#current-stage)。同名编号按所引用的文件及主题区分。

<a id="dev-d18"></a>
## 旧 D18 · 可选高级特性

原五项转为[迭代候选](../Iteration/Backlog.md)。后续由维护者与 C 决定范围，立项后另编完整迭代任务号。

| 历史编号 | 原主题及去向 |
|---|---|
| <a id="d18-t01"></a>D18-T01 | [Forward / Forward+ MSAA](../Iteration/Backlog.md#candidate-msaa) |
| <a id="d18-t02"></a>D18-T02 | [PCSS 软阴影](../Iteration/Backlog.md#candidate-pcss) |
| <a id="d18-t03"></a>D18-T03 | [Moments 阴影存储](../Iteration/Backlog.md#candidate-moments) |
| <a id="d18-t04"></a>D18-T04 | [SSR Hi-Z 遍历](../Iteration/Backlog.md#candidate-ssr-hi-z) |
| <a id="d18-t05"></a>D18-T05 | [镜头 flare](../Iteration/Backlog.md#candidate-flare) |

<a id="d18-development-tier"></a>
### 历史建议 · 原可选范围

**A 开发档位建议 M（GPT-6.3 Astra，high）。** 按完整可选范围评估。T01 需要贯通多样本附件、深度与法线解析、透明及历史兼容性。T03 改变阴影存储和过滤链，T04 还需对照相同画质验证遍历成本。若只选择其中一项，可按实际范围重新评估。 [阶段分级](AgentModels.md#development-tier) · [计划与就绪](../Architecture.md#plan-readiness) · [阴影](../Architecture.md#shadows) · [屏幕效果](../Architecture.md#surface-effects)

<a id="dev-d19"></a>
## 旧 D19 · Vulkan

原八项已按原顺序移入[初始开发 D18](D18-Vulkan.md#dev-d18)，验收结果见 [D18 出口](D18-Vulkan.md#d18-exit)。

| 历史编号 | 当前编号与任务 |
|---|---|
| <a id="d19-t01"></a>D19-T01 | [D18-T01 · 确定 Vulkan 源映射与设备基础 profile](D18-Vulkan.md#d18-t01) |
| <a id="d19-t02"></a>D19-T02 | [D18-T02 · 实现 VulkanDeviceHost 与呈现生命周期](D18-Vulkan.md#d18-t02) |
| <a id="d19-t03"></a>D19-T03 | [D18-T03 · 迁移 Vulkan 资源与视图](D18-Vulkan.md#d18-t03) |
| <a id="d19-t04"></a>D19-T04 | [D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline](D18-Vulkan.md#d18-t04) |
| <a id="d19-t05"></a>D19-T05 | [D18-T05 · 迁移命令、上传、barrier 与完成退休](D18-Vulkan.md#d18-t05) |
| <a id="d19-t06"></a>D19-T06 | [D18-T06 · 接通整帧图、UI 与窗口呈现](D18-Vulkan.md#d18-t06) |
| <a id="d19-t07"></a>D19-T07 | [D18-T07 · 核对 OpenGL 与 Vulkan 的渲染与能力一致性](D18-Vulkan.md#d18-t07) |
| <a id="d19-t08"></a>D19-T08 | [D18-T08 · 完成 Vulkan 成本、部署与交付](D18-Vulkan.md#d18-t08) |

<a id="d19-development-tier"></a>
### 历史建议 · Vulkan

**A 开发档位建议 M（GPT-6.3 Astra，high）。** T01 的设备能力约束 T03–T05 的资源、绑定和同步实现。T02 与 T06 必须分清图像取得、提交完成和呈现引擎归还资源的时机，覆盖取消、重建与退出。T07–T08 还要在同一上层入口验证跨后端画质、能力与交付。 [阶段分级](AgentModels.md#development-tier) · [Vulkan 接入](../Architecture.md#vulkan) · [呈现](../Architecture.md#present) · [关闭](../Architecture.md#shutdown)

以上配置保留 D17 收尾时的推荐值。实际开工查[当前模型映射](AgentModels.md#model-mapping)。
