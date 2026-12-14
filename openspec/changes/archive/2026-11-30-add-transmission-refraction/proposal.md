# Proposal

## Why

[D13-T03 · 实现 transmission 与折射路由](../../../../Docs/History/Initial.md#d13-t03) 让静态 glTF/GLB 的薄壁透射材质在三种不透明策略上消费同一套受光与合成结果。D13-T01 已交付排序覆盖，D13-T02 已交付本帧透明前背景及其 mip，当前材质导入与颜色计划还缺少这份背景的产品消费者。 [D13-T01](../2026-11-29-add-sorted-alpha-blend/tasks.md#final-verification) · [D13-T02](../2026-11-29-add-refraction-background-mips/tasks.md#final-verification)

## What Changes

- 导入 `KHR_materials_transmission` 因子和线性 R 纹理，沿现有 IOR/specular、采样器、UV/变换与固定源依赖合同交付。首个薄壁 profile 覆盖核心或 IOR/specular 基底的 lit OPAQUE/MASK。活动透射与 BLEND 或 D12 活动叠层的组合按 required/optional 规则诊断，合法的无效果声明继续保留。 [固定 Khronos 扩展](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_transmission/README.md)
- 在相同静态表面框架内保留反射，将介质剩余能量分配给漫反射和透射。接通有背面入射的逐灯 BTDF、粗糙度和 IOR 驱动的背景过滤及屏幕边缘环境退路，沿当轮工作色域分别计入直接光和间接光。
- 在 Forward、Forward+、Deferred 的正常单样本 Physical Lighting 共用 Refractive 后段。合格 Draw 消费本 View 的透明前背景，OPAQUE/MASK 的可见覆盖进入后段深度，之后普通 BLEND 继续原稳定排序及只读合成。原不透明表面与影图仍供各自的诊断、受光及图内消费者。 [材质](../../../../Docs/Architecture/Shading.md#materials) · [光照](../../../../Docs/Architecture/Shading.md#lighting) · [透明链](../../../../Docs/Architecture/Shading.md#transparency)
- 沿稀疏实例覆盖、撤销重做及场景 v1 交付因子与纹理编辑。Inspector 分别显示继承值、有效覆盖、固定源支持及当前目标在同一正常接受票据上的实际颜色角色，显示薄壁近似和受限原因。材质变化沿现有静态内容版本与 View 接受边界结算。 [历史合同](../../../../Docs/Architecture/Output.md#temporal-contract)
- 体积路径和吸收归 D13-T04，色散归 D13-T05。统一 CompositeOutput、透明链出口比较及相应消费者接入各按工作包推进。 [D13-T04 至 T06](../../../../Docs/History/Initial.md#d13-t04)

## Capabilities

### New Capabilities

### Modified Capabilities

- `static-gltf-import` 增补标准薄壁输入、组合校验及每个已固定源材质的能力结论。
- `static-surface-evaluation` 增补独立于覆盖的透射采样、介质能量预算与纯金属边界。
- `punctual-lighting` 增补共享逐灯 BTDF、背面入射、位置及阴影偏移合同。
- `environment-lighting` 增补透射环境查询、背景替换及预曝光合同。
- `static-forward-rendering` 增补共享 Refractive 合成顺序、背景取样和深度，更新排序 BLEND 的上游深度。
- `core-gbuffer` 界定 Refractive 与独立核心及辅助表面的生产边界。
- `view-preparation` 把 Refractive Draw 产生的需求、失败和历史身份纳入每路 View 的接受。
- `shader-generation-reload` 约束透射颜色角色的 ABI、限额和整代就绪。
- `editor-domain-edits` 增补透射参数、覆盖兼容性和正常出图状态。
- `scene-document-persistence` 增补场景 v1 的稀疏透射参数和纹理往返。

## Impact

覆盖 Asset、Scene、EditorSession、Physical Inspector 以及 Renderer 的有效材质编码、驻留、Draw、光照和图声明。产品 Shader 包及反射跟随同一 ABI。沿已有 RenderGraph、OpenGL 传输和 View 提交入口实现，以匹配接受票据的原生 HDR、深度和诊断核验。
