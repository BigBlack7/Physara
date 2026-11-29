# Proposal

## Why

D13-T02 承接已验收的稳定排序 Alpha Blend。三条不透明路径已有共享天空，D13-T03 的屏幕空间取样还需要一份可独立读取的当帧背景，确保折射写入当前工作色时仍能读取透明前的辐亮度。 [D13-T02 · 建立天空与折射背景 mip](../../../../Docs/Developments/D12-D13-Materials.md#d13-t02)

## What Changes

- 在 Forward、Forward+ 和 Deferred 共用的后段，取不透明颜色、ForwardExtension（如有）及已声明天空完成后的工作色。按需复制有效渲染矩形，交付独立的单样本 RGBA16F 预曝光背景及可采样 mip。
- 由本图中存活的采样消费者驱动复制、mip 生成和物理存储。复制、生成与采样各自声明实际版本和子资源范围，跨帧退休沿用图池和真实提交票据。
- 接通 OpenGL 即时列表在图授权下生成该颜色 mip 链的能力，沿现有录制入口核对范围、格式和传输用途。复用已交付的颜色过滤及资源状态跟踪。
- 本包交付正常 Physical Lighting 的背景输入。D13-T03 首次接入自动材质路由、粗糙度到 LOD 的选择及透射着色，体积、色散和统一 CompositeOutput 依开发顺序交付。D14-T04 启用 ReflectionHdr 与配对历史深度，TAA 历史随其消费者接入。 [D13-T03](../../../../Docs/Developments/D12-D13-Materials.md#d13-t03) · [D14-T04](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t04)

## Capabilities

### New Capabilities

无。四项合同沿用现有能力路径。

### Modified Capabilities

- `static-forward-rendering` 增补三路径共享的透明前背景、图像坐标与预曝光 mip 取样合同。
- `view-preparation` 增补每路 View 的背景需求、准入、恢复与在途寿命合同。
- `render-graph-execution` 明确 mip 生成消费当前 Pass 的已提交传输授权，并沿原图失败路径处理。
- `opengl-immediate-transfer` 明确由 GraphManaged 录制生成受支持二维 HDR mip 链的行为和拒绝条件。

## Impact

- Renderer/Paths 提供图内背景句柄与配套栅格信息。RenderGraph 使用已有版本、活性和预算。RHI/OpenGL 扩展既有 mip 命令在图内的合法用途。
- 现有天空、排序透明、显示与显示前 HDR 读回按原有角色验收。此 Change 的运行验证用同一生产组图入口取得实际采样结果，验证夹具位于 `build/d13-t02/`。
- 受 [三路径组装](../../../../Docs/Architecture.md#paths)、[透明与透射](../../../../Docs/Architecture.md#transparency)、[共享光照与曝光](../../../../Docs/Architecture.md#lighting) 和 [时域合同](../../../../Docs/Architecture.md#temporal-contract) 约束。
