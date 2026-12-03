# Proposal

## Why

D14-T01 已能区分最近的不透明表面、反射资格和精确深度，D14-T02 已把共同屏幕输入接入三条光照路径。现有 View 回执记录前驱票据、相机和曝光等生产信息，共享 IBL 接口的屏幕反射仍为零。D14-T04 将首次交付可追溯到同一次提交的反射颜色与深度，让镜面能反映上一帧可见的静态物体。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t04) · [屏幕效果合同](../../../../Docs/Architecture.md#surface-effects)

## What Changes

- 为每个启用 SSR 的透视 View 在不透明、ForwardExtension 和天空完成后、折射与 BLEND 之前取得 `ReflectionHdr` 和不透明主深度。颜色、深度、采样相机、曝光、实际生产身份和票据由本 View 一起接受。
- 以当前完整表面做有限投影 DDA，将命中点重投影到本 View 的历史栅格，通过配对深度排除新显露处的旧颜色。按曝光比换算辐亮度，对预乘置信度的 RGBA 生成 Gaussian mip，按粗糙度和观察距离取样。
- 在 Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting 中，将结果接入有环境照明的各向同性基底镜面。缺少历史时使用匹配的 IBL，同时允许成功帧为下一帧建立历史。正交、设备拒绝及资源压力各有可观察的原因。
- 主 View 可请求 Off、Low、High，既有 v1 场景缺省 Off。分别显示请求、当前原因和已接受的反射工作；离屏 View 独立持有请求及历史。 [时域合同](../../../../Docs/Architecture.md#temporal-contract) · [环境合成](../../../../Docs/Architecture.md#lighting)

## Capabilities

### New Capabilities

- `screen-space-reflections` 定义透明前成对历史、基于当前可见表面的透视追踪、历史拒绝及粗糙反射过滤。

### Modified Capabilities

- `view-preparation` 扩展单样本配置与历史兼容判定，规定每个 View 的实际准入、退回、发布和恢复。 [现有规格](../../../specs/view-preparation/spec.md)
- `environment-lighting` 规定三路径对基底环境镜面和屏幕入射量的共同加权，以及上层波瓣和独立透明着色的边界。 [现有规格](../../../specs/environment-lighting/spec.md)
- `shader-generation-reload` 增加追踪、Gaussian 过滤及受光角色的冷包和热候选活动绑定合同。 [现有规格](../../../specs/shader-generation-reload/spec.md)
- `editor-viewport-output` 增加主视口反射设置、当前原因、实际档位和历史票据的读取。 [现有规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 增加 v1 主 View 的可省略反射档位，接入既有打开及保存事务。 [现有规格](../../../specs/scene-document-persistence/spec.md)

## Impact

涉及 Renderer 的共同表面、图组装及 View 发布，Runtime 正常提交与容量重试，Shader 接口、产品目录和共享 IBL，以及 Editor 主视口和场景编解码。复用图池的保留导出和单队列导入。T04 验收三路径的 SSR 专项像素、多帧身份与退路。组合压力与独立成本属于 D14-T05，通用时域协议及 TAA 属于 D15，Hi-Z traversal 属于 D18-T04。 [D14 阶段出口](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t05) · [后续时域工作](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t01) · [可选 Hi-Z](../../../../Docs/Developments/D18-D19-Extensions.md#d18-t04)
