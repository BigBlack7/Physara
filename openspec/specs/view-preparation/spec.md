# view-preparation Specification

## Purpose

规定每个 View 如何从当前相机请求、像素范围和共享静态场景构造相机快照、有效图像矩形及保守可见工作集，为各渲染路径提供同一份坐标和裁剪依据。

## Requirements

### Requirement: Resolve a supported current camera for each view

View 准备 SHALL 消费当前激活 Scene 和 View 已接受的相机请求。空实体引用 SHALL 使用该 View 的导航位姿，并按已接受的传感器高度与导航焦距计算透视垂直 FOV。缺省镜头 SHALL 产生原 60° 导航视场。已选实体 SHALL 在当前 Scene 解析为有效 Camera，采用该实体的世界位置、局部 `+Y` 上方向与局部 `-Z` 视线对应的刚体世界朝向。场景透视 Camera SHALL 使用其已解析的 `yfov`，有效显示焦距按该 `yfov` 与 View 的传感器高度反推。正交 Camera 的有效镜头 SHALL 表示正交投影，曝光仍来自该 View 的物理请求。准备值 SHALL 带足以识别本次 Scene、View 及相机输入版本的信息。

透视 SHALL 接受有限 `0 < yfov < π`、有限正 near 和缺省或有限且大于 near 的 far；显式 aspect SHALL 有限为正。正交 SHALL 接受有限正 `xmag`、`ymag` 和有限 `0 ≤ near < far`。超出支持 profile 或无法得到有效投影及逆变换的输入 SHALL 返回可解释的 View 拒绝。glTF 中负正交 magnification SHALL 沿用已有的超出项目 profile 诊断。

#### Scenario: Resolve a parented camera and the navigation camera independently

- **WHEN** 一个 View 使用带缩放的父级下的 glTF Camera，另一个 View 使用自己的导航位姿和缺省镜头
- **THEN** 前者使用实体原点、正交归一的世界相机轴和源投影，后者使用自己的位姿与 60° 导航透视，两者各自对应本帧的相机输入

#### Scenario: Reject unavailable or unusable camera inputs

- **WHEN** 选定相机无法在当前 Scene 解析，或投影参数或其派生结果超出支持范围
- **THEN** 本 View 返回带相机原因的不可准备状态，合法请求恢复后按新输入得到当前工作集

#### Scenario: Change a navigation lens and use authored scene projections

- **WHEN** 同一 View 修改传感器高度和导航焦距，随后依次选择带显式 `yfov` 的 glTF 透视 Camera、正交 Camera，再切回导航
- **THEN** 导航投影由传感器高度与导航焦距得到，场景透视保留源 `yfov`、aspect 和裁剪语义，显示焦距按该 `yfov` 更新，正交保留其原投影，切回导航时恢复已编辑的导航镜头

### Requirement: Separate stable and sample projections

相机快照 SHALL 提供右手系、列向量的世界／视空间变换、稳定有限投影、当前渲染投影和相应逆变换，光轴局部朝 `-Z`。主视图深度 SHALL 使用 `[0,1]` Reverse-Z。有限透视和正交 SHALL 保留其明确的近远面，近平面映到 1、远平面映到 0。无 far 的透视相机 SHALL 保持无限远渲染投影，另有有限、未抖动的裁剪范围，覆盖当前有界可绘静态几何的正向深度。采样抖动 SHALL 以有效渲染像素转换到当前渲染投影，稳定投影独立于本次偏移。正交视线 SHALL 具有固定方向及随图像位置变化的起点，透视视线 SHALL 具有共同眼点及随位置变化的方向。

相机快照 SHALL 同时给出与实际 raw 深度映射成对的无抖动投影及其逆变换。该投影 SHALL 保留本次光栅使用的近远面语义，包含无限远透视的 `near / viewDepth` 映射。有限稳定裁剪投影继续服务裁剪与空间范围。当前采样相机、有效图像矩形和以渲染像素表示的抖动 SHALL 共同解释实际深度栅格。使用稳定颜色的重投影 SHALL 在对应采样边界换算一次像素偏移，使用实际采样颜色的重投影 SHALL 按该生产投影定位。

#### Scenario: Project an off-axis witness into each depth profile

- **WHEN** 同一非对称世界点通过带平移和旋转的相机分别进行有限透视、无限远透视与正交准备
- **THEN** 得到对应的 NDC 和 Reverse-Z 深度，逆变换回到原位置，正交的不同采样点射线保持平行

#### Scenario: Keep a distant object eligible for an infinite render projection

- **WHEN** 一个无 far 的透视 View 观察到沿视线方向很远的有效有界 Primitive，同帧相机采样使用非零 jitter
- **THEN** 有限稳定裁剪区间仍覆盖该 Primitive 深度，渲染投影保持无限远且使用本次偏移，稳定投影不随 jitter 改变

#### Scenario: Reproject a raster depth with the matching unjittered encoding

- **WHEN** 无限远透视相机以非零抖动生成一个可区分的离轴表面，随后沿视线方向移动，且有限裁剪远面随可见域确定
- **THEN** 无抖动投影重建出的正向视深符合实际无限远深度。前次所需的 raw 深度编码与光栅参考一致，抖动仅影响已声明的采样位置。有限透视及正交仍交付各自的近远面语义。

### Requirement: Fit fixed projections to the effective image rectangle

View SHALL 从当前输出像素范围计算居中的有效图像矩形。固定透视 aspect 与正交 `xmag / ymag` SHALL 保持源比例，通过 letterbox 或 pillarbox 适配输出。缺省透视 aspect SHALL 取有效图像的像素宽高比。场景准备 SHALL 分别交付显示画布及其有效矩形、渲染栅格及其有效矩形。固定 aspect 使用同一源比例在两张栅格分别居中适配；整数适配沿用非限制轴向下取整，奇数余量分配在右或下。缺省 aspect 的透视在两张栅格都使用完整画布，投影比例取当前显示有效图像。相机投影及图像方向由同一快照交付，覆盖和深度使用实际渲染矩形；采样偏移及保守范围使用有效渲染像素。连续图像坐标 SHALL 从显示有效矩形映射，矩形外的留边返回无图像坐标。无布局、任一所需尺寸为零或任一有效矩形无法表示非空图像时 SHALL 返回明确的不可准备状态和空工作集。

#### Scenario: Fit a fixed camera to a differently shaped canvas

- **WHEN** 宽高比为 2 的固定相机准备 640×480 输出，面板内容与其图像区域分别用于指针坐标映射
- **THEN** 有效矩形为 `x ∈ [0,640)`、`y ∈ [80,400)`，图像坐标从矩形内映射，上下留边没有有效命中，投影仍按比例 2 求值

#### Scenario: Resume a view after an unusable layout

- **WHEN** View 缺少布局、换算后存在零轴或留边后无法得到有效像素，随后取得有效尺寸
- **THEN** 前者没有可用相机矩阵、图像映射或可见索引，后者从当前像素尺寸和请求重新准备

#### Scenario: Use one fixed projection at two sampling extents

- **WHEN** 宽高比为 2 的固定相机准备 321×241 显示画布和 241×180 渲染栅格
- **THEN** 显示矩形为 `[0,321) × [40,200)`，渲染矩形为 `[0,241) × [30,150)`，相同图像 UV 对应同一投影视线，命中和采样偏移各自使用已声明的矩形

### Requirement: Cull conservatively with a stable guard-banded frustum

每个有效 View SHALL 使用稳定有限视锥和世界 bounds 生成独立的 Primitive 与灯索引。侧面 guard band SHALL 由当前采样 profile 的最大 jitter 位移及滤波边界在有效渲染像素中的范围共同确定。候选与边界相交或相切时 SHALL 保留，完全位于裁剪面外时才剔除。启用的方向灯与无距离截断的局部灯 SHALL 保留；有限 range 的点光和聚光 SHALL 用覆盖其影响范围的保守 bounds 筛选，灯源位于视锥外本身不构成剔除条件。相同 Scene、相机、尺寸与 profile 下的逐帧 jitter SHALL 保持同一可见集合。

#### Scenario: Keep geometry within the largest jitter and filter footprint

- **WHEN** 非对称场景含有贴近未扩展侧面但仍在 guard band 中的几何、完全超出扩展侧面的几何和跨越近面的几何，本次 jitter 在允许范围的两端变化
- **THEN** guard band 内及跨越近面的候选始终可见，扩展范围外的候选被剔除，两次准备返回相同索引集合

#### Scenario: Cull finite local lights by influence

- **WHEN** 有限 range 灯的中心在视锥外但范围与之相交，另一有限灯完全在外，同时存在无范围的局部灯和方向灯
- **THEN** 仅完全在外的有限灯被剔除，其余有效灯仍可由 View 索引解析

### Requirement: Derive one calibrated pre-exposure for a prepared view

View SHALL 验证并接受有限正的光圈 f 数、快门秒数、ISO、传感器高度、导航焦距、对焦距离及有限的曝光补偿档数。计算光学关系时长度 SHALL 使用统一单位，导航镜头 SHALL 产生支持范围内的有限垂直 FOV。曝光 SHALL 使用 `EV100 = log2((N²/t) × (100/S))` 和 `preExposure = 2^(compensationEv − EV100) / 1.2`，正补偿提高预曝光倍率。倍率 SHALL 落在正有限的 FP32 正规数范围，值域或派生失败 SHALL 给出可定位原因并拒绝该完整请求。

成功准备的相机 SHALL 为本轮提供同一份 `preExposure`，并通过生成的 View Shader 接口交付该值。只改变曝光时，渲染及稳定投影、可见集合和视口布局 SHALL 继续遵循相同的几何输入。

#### Scenario: Read one stop of exposure from the current view data

- **WHEN** 固定镜头、投影和画布，设置 f/2、0.25 秒、ISO 200 和 0 档补偿，随后将补偿增加 1 档
- **THEN** 名义 EV100 为 3，当前倍率从约 0.10416667 变为 0.20833333，同一 View 的新 Shader 常量对应第二次准备，投影、布局与可见集合保持一致

#### Scenario: Reject an invalid camera request at its input boundary

- **WHEN** 用户或恢复请求提供零 ISO、非法长度、非有限参数或导致倍率超出支持范围的补偿
- **THEN** 请求整体被拒绝并指出对应字段或派生值，已接受的物理参数、投影及预曝光继续有效

### Requirement: Prepare independent work for requested offscreen views

正式帧准备 SHALL 支持同一 Scene 同时至少两个合法离屏 View 请求。请求集合 SHALL 有明确容量，每个有效请求 SHALL 带唯一 View 身份、当前请求版本、有效渲染与输出像素范围，并采用所属 View 的相机、曝光和设置。各路 SHALL 共用同一已准备 SceneFrame，以各自的稳定裁剪、投影、曝光及可见索引形成工作集。View 工作集和静态快照借用 SHALL 限于当前安全槽的该次使用。纯 View 请求变化 SHALL 独立更新该 View 所需的数据。

缺失、陈旧、重复或超出容量或尺寸限制的请求 SHALL 有可解释的状态，非法候选无法推进有效输出。局部 View 准备失败 SHALL 允许仍可用的 View 和基础 UI 继续准备。能在读取场景记录前确定全部请求均不具备可准备布局或相机输入的轮次 SHALL 跳过场景提取。

#### Scenario: Prepare two camera and image configurations from one scene

- **WHEN** 同一场景有一个主 View 和一个附加离屏请求，两者相机与画布不同，仅更新附加 View 的曝光或布局
- **THEN** 场景记录始终按同一帧快照共享，两个独立的相机、可见索引和图像矩形与各自请求匹配，主 View 的请求及有效设置保持一致

#### Scenario: Reject an invalid offscreen request locally

- **WHEN** 附加 View 交回陈旧身份或无效尺寸的请求，主 View 仍具备合法输入，随后全部请求均不可准备
- **THEN** 附加 View 的诊断可定位，主 View 仍可准备，全部请求不可准备的轮次保持零场景提取

### Requirement: Prepare shadow plans from the current per-view request

每个 View SHALL 持有独立的普通阴影请求，默认关闭。主 View 的请求随场景文档保存和恢复，离屏 View 的请求和各路诊断选择留在运行期。请求 SHALL 由类型化入口校验和提交，支持开启状态、有限正的阴影距离及 1024、512、256 texel 边长档，缺省距离和边长为 50 m 和 1024 texel。过滤 SHALL 支持 Hard 与 PCF，缺省 Hard。每 View 逻辑阴影预算 SHALL 支持 4、8、16、32 MiB，缺省 32 MiB，有效额度同时受现有设备、层与项目预算约束。请求 SHALL 接受 1–4 个方向光级联、有限的透视对数权重 `[0,1]` 及过渡半宽比例 `[0,0.25]`，缺省依次为 4、0.5 和 0.05。过渡比例以相邻两段中较短的名义长度为基准，零比例表示直接切换。请求无效时 SHALL 报告原因并保留原请求。主 View SHALL 可从 `View Settings` 的 `Render > Shadows` 修改阴影开关、过滤、分辨率及逻辑预算，离屏 View 使用同一准备合同。

正式 View 准备 SHALL 从其已解析的稳定相机、可见灯和同轮共享 `SceneFrame` 交付匹配的计划或当前原因，并按实际显示分支解析所需阴影组。相机或布局不可准备时，当前 View SHALL 具有空的阴影工作集。计划不可用时，仍可用的相机、主可见集和完整直接光输入 SHALL 继续按正常准备合同交付。只改变一路 View 的阴影设置或相关布局时，独立的另一 View SHALL 保有各自的计划输入和版本。

#### Scenario: Prepare two distinct shadow requests from one frozen scene

- **WHEN** 主 View 和离屏 View 共享同一 Scene，分别使用有效相机及不同的阴影质量、预算、级数或开启状态，随后只修改其中一路请求
- **THEN** 共享场景提取保持一次，各路计划和理由对应其自身输入。另一路的区域、所需版本和请求可独立核对

#### Scenario: Reject a request and recover a usable layout

- **WHEN** 一个 View 已接受有效规划请求，随后分别收到不合法距离、越界级数或非法过滤/预算选项，且尺寸从无有效图像恢复到合法像素范围
- **THEN** 非法请求被整体拒绝且原请求保留，无效布局没有该轮阴影区域，恢复后的计划对应当前相机、尺寸和有效请求

#### Scenario: Reject offscreen attachments before publishing a replacement allocation

- **WHEN** 一个离屏 View 已交付点光六面，场景改用聚光且离屏尺寸超出普通 FXAA 所需的附件预算，并以相同输入再次准备
- **THEN** 无有效级联诊断可用时，首次拒绝按该 View 上次交付的六个区域结算，第二次拒绝的释放数为零且分配代稳定。尺寸恢复后从当前聚光输入重新准入，其余 View 的分配与颜色独立结算

#### Scenario: Report a directional plan failure alongside an attachment limit

- **WHEN** 离屏尺寸只容纳级联诊断，而试算或匹配的已缓存方向光计划报告空接收区间，或者当前规划因 CPU 存储分配失败而不可用
- **THEN** 离屏输出仍按附件超限拒绝且无新区域，阴影摘要同时保留实际方向光原因及规划拒绝计数。一次存储失败后可用原参数重新准备

#### Scenario: Prepare the restored request against current limits

- **WHEN** 主 View 重开请求 1024、四级方向光及 4 MiB 的文件，主灯有完整覆盖，设备允许 1024 和至少四层，另一 View 使用自己的阴影请求
- **THEN** 主 View 按四层 D32 准入 512，实际使用和预算限制可查。请求仍为 1024 和 4 MiB，另存后不变。另一 View 的请求不受主 View 恢复或降档影响

#### Scenario: Restore projected shadows and contact on the current lighting frame

- **WHEN** 含投射物和受光面的同一三灯作品以四级方向光、PCF 512、32 MiB 和 High 保存，在支持三组、完整屏幕输入和不透明受光的另一进程重新打开
- **THEN** 无需手动开启，匹配的新普通受光输出使用四级、一个聚光投影和六个点光面。实际遮挡与过滤对应保存时的投影，High 只补充主方向光。未接受的新准备、旧图或诊断不能确认本次效果

### Requirement: Resolve the selected local shadow group for the current view

View SHALL 持有独立的会话诊断选择，初始使用普通画面。选择 SHALL 能在普通画面、方向光级联和一个聚光或点光之间切换。类型化请求 SHALL 以当前 View、Scene 与带 generation 的灯身份验收，拒绝外来、失效或类型错误的选择并保留原请求。主 View 和离屏 View SHALL 沿相同的身份与当前输入合同处理。场景文档继续沿 v1 合同读写。

正式准备 SHALL 从当前冻结 Scene 和匹配的 CPU 计划解析所选灯及完整的阴影区域。当该灯被删除、转为其它类型、失去覆盖、预算不足或阴影禁用时，当前诊断结果 SHALL 带可定位原因及空诊断深度组。普通显示仍可用时 SHALL 继续交付有效的相机及完整灯输入，并按普通分支的实际消费解析获准阴影。附件预检及阴影分配结算 SHALL 对应同一次实际显示配置与该 View 上次已交付的分配。

#### Scenario: Change one view selection and reject a stale light identity

- **WHEN** 同一 Scene 的主 View 和离屏 View 分别选择聚光和点光，随后其中一个灯被删除、其槽位由另一个对象复用，并收到旧灯选择请求
- **THEN** 原灯的诊断变为当前不可用，旧身份无法选中新对象。另一 View 的选择、计划及可接受输出继续独立解析

#### Scenario: Settle an offscreen layout with an unavailable local shadow group

- **WHEN** 一个离屏 View 请求所选局部灯的线性诊断，尺寸可容纳该诊断但超出其普通 FXAA 配置的附件预算，随后该灯失去阴影准入
- **THEN** 有完整组的候选按实际诊断配置准备。失去准入后，超限普通候选报告附件及阴影原因，原有规划区域按本 View 的已交付状态结算。重复拒绝不会重复释放，尺寸或请求恢复后按当前输入重新准备

### Requirement: Resolve the supported configuration for each opaque strategy

View 准备 SHALL 依据当前路径、预览、单样本 profile 及实际图资源用途解析可运行配置。Forward、Forward+ 和 Deferred 的 Physical Lighting SHALL 在满足设备及布局条件时正式提供以下单样本组合，并经同一显示合同交付。

| 实际不透明路径 | None | FXAA | TAA |
| --- | --- | --- | --- |
| Forward | 单样本 | 单样本 | 单样本 1:1 |
| Forward+ | 单样本 | 单样本 | 单样本 1:1 |
| Deferred | 单样本 | 单样本 | 单样本 1:1 |

None SHALL 旁路两个 AA 阶段。FXAA SHALL 在当前渲染栅格应用一次显示后过滤。1:1 TAA SHALL 在 HDR 域以当前渲染栅格解析一次，并直接沿镜头和显示变换进入后续需要的空间缩放。Direct Lighting SHALL 在三路径沿用 LinearClamp/None，保留合法 AA 请求。材质预览、测试图及实际阴影诊断 SHALL 保留各自的输出语义和适用提示，受光策略的请求继续有效。显式组合 Deferred 受光与有效阴影诊断的单个输出请求 SHALL 按现有不兼容合同拒绝。

当前基线 SHALL 只承诺单样本。Deferred+MSAA 的能力 SHALL 为 false。有限和无限远透视及正交的常规物理渲染 SHALL 依据各自的投影合同准入 TAA。屏幕 AO 和反射各自关闭时 SHALL 分别提供单位可见性与零反射权重；获准的透视 Physical Lighting 可独立于 AA 消费其反射输入。材质 AO 和已有环境照明仍按受光合同消费。设备格式、深度读取、附件范围或预算等无法满足候选的实际需求时 SHALL 报告被拒的配置及原因，保留合法请求。路径切换 SHALL 保留兼容的 AA 设置，无法支持的组合 SHALL 有明确失败结果。

#### Scenario: Resolve the actual AA for the selected lighting preview

- **WHEN** 保有 FXAA 请求的 View 在三策略的 Physical Lighting 下切换，再进入 Direct Lighting 或独立诊断输出并返回物理预览
- **THEN** 各物理帧实际交付 FXAA，Direct Lighting 和诊断按各自显示合同报告实际 None，合法的 FXAA 请求保留。独立诊断的回执未确认新的受光路径

#### Scenario: Expose the single-sample profile and a concrete compatibility failure

- **WHEN** 检查当前策略的能力，同时一个带合法 None 或 FXAA 请求的 View 的 Deferred 候选超出附件能力而同输入的 Forward 仍可执行
- **THEN** 当前基线显示 Deferred+MSAA 不支持。Deferred 候选报告对应的附件限制，合法路径与 AA 请求可读取，已接受的 Forward 状态和真实画质可从自己的正常帧确认

#### Scenario: Accept every path and AA combination at independent resolutions

- **WHEN** 使用同一场景、相机、物理显示 profile 和适用画质，主 View 逐一请求九种合法组合，固定显示布局并使用不同的渲染布局
- **THEN** 每项组合均取得实际正常输出及相应的有效路径、AA、单样本和两套布局。None 无 AA 阶段，FXAA 仅使用实际已调色颜色，TAA 具有匹配的稳定 HDR、采样深度和时域回执。图的实际阶段及尺寸与报告一致

### Requirement: Assemble one complete opaque subgraph from live demand

同一冻结 View 的正常图 SHALL 通过统一的表面准备及不透明光照入口选用一个已就绪的策略。Forward SHALL 用完整可见灯集合，Forward+ SHALL 用本 View 的共享 Froxel 及全灯退路，两者沿用普通前向表面合同。Deferred SHALL 使用最终配对 GBuffer 和 D32 交付核心照明与等深辅助颜色，实际受光项使用本 View 同一 Froxel 及退路。三路 SHALL 交付同一有效矩形的 RGBA16F 工作色、配对单样本 D32 和实际阶段身份，接续共享天空、按需排序透明及显示。独立表面请求和普通颜色的附加表面仍遵循其各自的准备与读回合同。

所需准备角色 SHALL 来自当前候选的真实材质、阴影、环境和显示消费者。待选策略的原生键 MAY 按共享准备额度推进。本轮图 SHALL 声明选用策略的工作，存活消费者 SHALL 驱动其私有上传及附件。已获准的共享资源和其它 View 的实际需求 SHALL 保持可交付。Forward 或仅表面且无独立受光消费者的计划 SHALL 无专属 Froxel 写入。Forward+ 和 Deferred 的不透明受光消费者 SHALL 使用本 View 的同次 Froxel 生产者，每组包含参数及三个结构化块。只有 Unlit 或天空的 View SHALL 保持现有底色、辅助颜色和覆盖合同。

正常颜色中所需的 BLEND SHALL 随本 View 的选用策略组成同一就绪计划，消费当轮冻结的排序、材质、工作色及深度。受光 BLEND 可独立驱动本 View 的全灯及其实际使用的环境和阴影输入。只有存活的实际 Froxel 消费者才驱动对应块。无透明颜色消费者时 SHALL 无透明 Pass 及其独占准备或上传。仅存在受支持的 BLEND 时 SHALL 能用同 View 的初始化背景及 D32 交付正常颜色。

BLEND 所需准备未就绪时 SHALL 按现有计划状态报告原因。可执行且包含所需透明后段的原有效策略可随本轮输入正常交付，其余情况沿用有读取资格的上次输出或既有占位。构图或执行失败 SHALL 按图失败合同保留上一接受记录，已发工作按真实提交和完成条件保活。只有本 View 的匹配正常提交 SHALL 确认实际合成、参绘角色与票据。裁剪及拒绝须归还失去消费者的额度，仍由其它计划使用的版本继续由实际持有者保护。

#### Scenario: Use the real surface and color producers on each accepted strategy

- **WHEN** 同一冻结静态场景含核心受光、MASK 与不受光辅助表面，View 先后正常接受三种策略
- **THEN** 各次图及生产身份对应实际选用的表面、光照和后段。前向图使用其完整灯表或 Froxel 消费，Deferred 图使用最终表面和辅助等深用途，颜色与配对 D32 交付到同一显示链

#### Scenario: Keep only uploads and attachments with a live consumer when a candidate is dropped

- **WHEN** 主 View 的 Deferred 候选等待、被拒绝或被替换，当前 Forward 继续交付，同一帧的另一 View 有存活的 Froxel 受光消费者
- **THEN** 主 View 的待选表面、私有常量和 Froxel 不进入已提交的 Forward 图。另一 View 可读取自己的完整四块上传，共享生产者按实际读取保留。此后主 View 接受 Deferred 又切回 Forward 时，附件及图写入随真实选用策略变化

#### Scenario: Prepare lighting when blend is the only lit demand

- **WHEN** Forward+ 或 Deferred View 的正常颜色只含受光 BLEND，随后把该目标切至独立表面诊断，或使其不再有可见颜色消费者
- **THEN** 正常颜色有初始化背景、只读深度及匹配的全灯输入，无仅因 BLEND 产生的 Froxel 写入。取消颜色消费后，透明 Pass 及其独占准备和上传消失，仍有效的其它 View 或不透明生产者继续可用

#### Scenario: Preserve truthful composition while one view cannot prepare blend

- **WHEN** 一个 View 的 BLEND 所需角色或共享额度未就绪，另一 View 仍有完整的正常计划，随后第一路恢复就绪
- **THEN** 等待或拒绝的计划不发布部分透明颜色或新材质票据。可用的原有效策略及另一 View 按各自实际需求完成。恢复后以第一路真实接受的合成结果确认该角色

#### Scenario: Honor granted residency through either view's finish order

- **WHEN** 主路的有效策略可取得当轮所需驻留，离屏路因可见集改变需要更多驻留，设备余量无法同时满足两路的有效策略，离屏进入先收尾分支
- **THEN** 离屏资源分配仍保护主路已获准的字节和条目。可交付的主路取得新票据，未获准的路保留上一接受结果并报告实际容量原因

#### Scenario: Retry a peer after a successful switch releases residency

- **WHEN** 离屏 View 首次因驻留额度未能完成准备，主路成功选用更轻的策略并释放了一部分预留，使余量足以完成离屏准备
- **THEN** 离屏沿用冻结的输入和同一帧的 Shader 预算重试一次。两路以匹配的同帧票据确认实际选用的计划，离屏的透明角色随正常颜色提交更新

#### Scenario: Reprepare a peer after its early finish is rejected

- **WHEN** 已规划的离屏 View 先收尾，因主路预留而未取得驻留容量，主路随后因准备等待撤回并释放足够容量
- **THEN** 离屏沿用冻结输入和同一帧的原生 Shader 预算重新规划及收尾一次。离屏以自己的新票据确认实际透明角色，主路保留上一接受票据

### Requirement: Prepare and confirm an opaque strategy per view

主 View 和显式离屏 View SHALL 持有独立的 Forward、Forward+ 或 Deferred 请求，缺省 Forward。候选和原有效策略 SHALL 各自按当前输入解析路径、预览及显示配置。路径编辑 SHALL 保留同一 Scene、创作状态及兼容的驻留数据。每个 View SHALL 分别公开最新请求、当前 Scene 最近确认的有效路径和当前请求的准备状态。首次匹配的受光计划接受前，有效路径 SHALL 为空。

候选计划 SHALL 对应当前 View、Scene、路径请求代，以及本轮相机、布局、实际画质、调色设置与冻结的 Shader 代。图声明前，所需表面与颜色角色、Shader/Pipeline、绑定配方、附件、相应调色 LUT 和上传需求 SHALL 作为同一个可执行计划就绪。缺项或瞬时额度未就绪 SHALL 报告 Pending。实际拒绝 SHALL 报告 Failed 和可定位原因。被取代或退役请求的完成、失败或取消 SHALL 无法修改当前请求的状态或确认其路径。相同路径的重复请求 SHALL 保持幂等。

当最新请求 Pending 或 Failed，原有效策略仍能满足当前输入时，该 View SHALL 继续正常绘制该策略。新帧 SHALL 使用当前相机、布局、Scene 内容及画质，确认实际执行的计划并继续呈现最新路径请求及原因。原有效策略也无法准备时 SHALL 使用仍有读取资格的先前输出或现有占位。当当前请求已就绪而原有效策略不再适合输入时，该请求仍 SHALL 有资格独立取得本轮工作。构图和 Draw SHALL 消费完整封存计划，使用帧前准备的对象。

就绪候选 SHALL 从帧边界进入正常图。只有当前候选实际用于匹配且有效的正常提交时，View 才 SHALL 一起确认有效路径、实际 AA 与显示配置、颜色及配对深度、生产相机和布局、实际阶段与 Shader 代及提交身份。主视口 SHALL 满足正常图的实际采样条件，显式离屏 View SHALL 有自己本轮匹配的输出回执。候选失配、被裁剪、取消、执行失败或只得到安全 UI 旧图读取时，原有效记录 SHALL 保持，直至匹配的正常输出被接受。测试图、材质预览和实际诊断着色的提交 SHALL 遵循各自的输出合同，保持受光计划确认状态独立。

已接受场景的统计快照及延迟 GPU 计时 SHALL 保有对应票据实际接受的策略和 View/Scene 身份。新的请求、待选方案及后台完成结果 SHALL 与已接受票据的事实独立。

#### Scenario: Activate a ready strategy at a frame boundary for either supported AA mode

- **WHEN** 同一静态场景的 Physical Lighting View 分别在 None 和 FXAA 配置下从 Forward 请求 Forward+，所需计划在帧边界就绪
- **THEN** 下一次匹配的正常接受记录对应实际执行的 Forward+ 计划、原 AA 请求及实际 Shader 代和票据。Scene、同版本的几何与材质驻留和编辑状态继续可用

#### Scenario: Switch the opaque strategy while keeping an HDR TAA request

- **WHEN** 同一 Physical Lighting View 保持 TAA 请求，从 Forward 经 Forward+ 切换至 Deferred，各候选在匹配的正常帧接受
- **THEN** 每次有效路径切换与该次真实 TAA 解析、稳定 HDR 和配对深度及票据一起确认。旧路径的不兼容时域对从新路径的取样资格中移除，资源仍依真实读者寿命保活

#### Scenario: Continue the effective strategy while the requested one is pending or failed

- **WHEN** 已接受 Forward 的 View 请求 Forward+，候选先等待实际需要的 Pipeline，之后发生可定位的编译失败，期间用户移动相机
- **THEN** 可执行的 Forward 继续提交使用新相机的正常帧，路径仍为 Forward。状态依次报告待选请求 Pending 和 Failed 及相关原因。修复后只有匹配的有效 Forward+ 输出才确认切换

#### Scenario: Preserve the last usable output while the new plan is pending or failed

- **WHEN** 最新路径还在准备或已被拒绝，原有效策略也无法满足当前布局或资源需求
- **THEN** 状态说明当前拒绝或等待原因，仍可读的旧结果保留其原有身份。首次尚无可读颜色时使用现有占位，有效路径仍待确认

#### Scenario: Ignore a superseded switch result

- **WHEN** 一个 View 从已接受的 Forward 请求 Forward+，随后在候选完成前回到 Forward，之后发起新的 Forward+ 请求
- **THEN** 首个 Forward+ 的完成或错误无法发布或覆盖当前请求状态。复用的结果在匹配最新输入后才有资格为新请求服务

#### Scenario: Confirm the selected plan only after actual normal use

- **WHEN** 候选达到帧前就绪，但可见主视口没有采样本轮颜色，或该图只交付了失败工作的保活票据或安全 UI
- **THEN** 有效路径、接受输出和对应票据仍由上次正常记录证明。之后只有满足当前输入和实际消费条件的渲染可以发布新路径

#### Scenario: Resolve independent plans from the same scene frame

- **WHEN** 主 View 与离屏 View 各自在当前相机、布局和画质下请求另一条路径，其中一路先达到正常接受条件
- **THEN** 该路独立确认实际路径和输出，仍在准备的一路继续使用自己的可执行策略。后到计时显示原提交记录的路径

#### Scenario: Continue the effective view and another view after deferred preparation fails

- **WHEN** 主 View 已接受一条前向策略并请求 Deferred，其实际所需表面或屏幕颜色角色先等待准备额度，随后被拒绝，另一路仍有可执行的独立计划
- **THEN** 主 View 分别报告 Deferred 的等待和具体失败原因，兼容的原策略按当前输入继续正常交付，另一 View 按自身准备和导出独立确认。恢复合法输入后，主 View 只在实际提交匹配的 Deferred 结果时确认切换

#### Scenario: Resolve a ready forward request when the previous deferred layout no longer fits

- **WHEN** 一个已确认 Deferred 的 View 请求 Forward，同时新布局超出该 View 的 Deferred 附件预算而仍满足 Forward
- **THEN** 旧策略的独占限制只影响旧策略，已就绪的 Forward 可以使用新布局正常提交。有效路径、生产身份和历史资格由该帧真实回执确认

### Requirement: Invalidate view history from the accepted plan compatibility

历史资格 SHALL 根据该 View 最近一次有效普通场景提交以及本轮实际生产合同按角色确定。共用的比较 SHALL 覆盖 View 和 Scene 身份、静态内容版本、相机身份和明确的 cut、实际投影、渲染与输出布局、路径、格式／样本、相关 ABI 及语义输入版本。连续相机位姿、曝光、逐帧抖动、物理池槽轮转及未参与本角色生产的 Shader 换代在生产合同兼容时 SHALL 保持历史资格。有效历史辐亮度 SHALL 以当前预曝光除以前次生产时的预曝光换算一次。

每个角色 SHALL 只按到达其导出点的实际生产设置与输入决定资格。AO、接触阴影、阴影或 SSR 的有效配置改变角色的生产内容时，系统 SHALL 为受影响的角色重新建立历史。有效的透明、雾和 TAA 解析配方共同决定 `TaaHdr` 的生产身份。下游专用设置或程序变化 SHALL 保留仍然兼容的上游历史。活跃的 SSR 消费者 SHALL 使用本 View 的成对透明前 `ReflectionHdr`，其历史资格独立于 TAA 开关与解析。无时域需求的配置继续以已接受的场景记录表达生产身份。

不兼容的候选 SHALL 从没有该角色历史输入的状态开始。新 Scene 的请求只可访问其自身的历史资格。各已启用角色的颜色、配对 raw 深度、实际图像栅格与覆盖、生产相机、抖动、曝光、配置及非零票据 SHALL 随匹配的普通场景结果一起确认。需要导出的成员全部匹配本次颜色的 View、角色、场景、生产图版本和票据时，才可发布相应历史。成功接受关闭该角色的普通计划时 SHALL 解除旧角色的后续取样资格。

请求变更、准备成功或失败、无消费、部分执行失败或安全 UI 的旧色读取 SHALL 保持相应候选未确认。仍获接受的原有效计划 SHALL 按它本轮真实输入结算历史兼容性。窗口暂停、单路隐藏或暂停、无场景输出及失败前缀 SHALL 保有该 View 上次成功的历史记录和票据，恢复后由兼容性决定可否读取。有效提交之后的独立窗口交换失败 SHALL 保留该次接受记录。另一 View SHALL 独立依据自己的接受记录，同一次提交可有多个独立的 View 结果。

切换 SHALL 复用兼容的共享驻留、管线和图资源，只有实际不兼容的布局、格式、尺寸、样本或相关绑定得到替换。切换禁止重新加载 Scene、重建 RenderEngine 或等待全设备空闲。先前输出可按既有规则供只读展示，旧存储 SHALL 由实际使用票据、完成及保留引用保护。

#### Scenario: Resize while a path switch waits and then accept the new path

- **WHEN** 新路径仍 Pending，原有效策略随 View resize 在新栅格成功出图，之后新路径才在该栅格成功提交
- **THEN** 尺寸和路径的历史不兼容分别对应各自产生变化的接受帧。陈旧尺寸候选无发布资格，另一兼容 View 的历史不受此切换影响

#### Scenario: Keep compatible history through a pose change and an unaccepted candidate

- **WHEN** 当前有效路径在连续相机移动中正常渲染，随后另一条路径的候选在正常提交之前失败
- **THEN** 纯位姿变化的同路径渲染继续使用其兼容性合同。失败候选无法推进相机、路径或历史。实际切换成功后，受路径变化影响的旧历史不可用于新计划

#### Scenario: Keep earlier submissions and retained output readable after a switch

- **WHEN** 新路径已确认，旧正常输出仍由合法读取方保留或有旧帧在途
- **THEN** 兼容的共享资源继续可用，旧输出快照可读且对应原票据；旧绑定及图存储按各自引用和完成证据退休

#### Scenario: Apply deferred history changes only to the view that accepted the plan

- **WHEN** 一个 View 在等待切入 Deferred 期间先以原策略接受相机移动及新尺寸的帧，再遇到 Deferred 未接受的图尝试，之后以匹配输入成功切换，另一个 View 的生产合同始终兼容
- **THEN** 该 View 的兼容位姿帧保持资格，栅格和路径的实际变化分别在对应接受帧结算。未接受的尝试保有原记录，另一个 View 继续从自己的兼容提交取得前驱

#### Scenario: Change only a producer upstream of the reflection export

- **WHEN** 两个连续接受帧保持相同内容与栅格，先仅改变显示映射或只更新透明着色器，再改变实际参与不透明光照的 AO、阴影或 SSR 档位
- **THEN** 前一变化保留配对反射历史及原生产曝光。后一变化的第一帧只用环境反射并建立新配对，随后兼容帧可引用新票据。单独改变 Scene 的静态内容版本时同样从新配对开始。

#### Scenario: Check shadow settings at both receiver poses

- **WHEN** 已建立反射历史的 View 在同一静态场景中移动相机，使点光进出覆盖范围，同时切换阴影设置。前后各自采用的设置均未产生影图，但两套设置在其中一个有接收者的位姿会交付不同的阴影
- **THEN** 受影响的普通合成从零前驱开始，SSR 以环境反射建史，后续相容帧可读取新票据。只移动相机或修改未影响任一有接收者位姿的设置时，相容的历史继续接续。

#### Scenario: Resume views from their own last successful histories

- **WHEN** 主 View 与离屏 View 在同一提交拥有可区分的历史，随后一路或窗口暂停，出现无场景输出、或只接受另一路普通颜色，再以同一场景恢复
- **THEN** 未出图的一路在暂停期间保有原票据。恢复时，相容的一路取得自己的前次生产相机和曝光，迟到的失败前缀只用于退休。恢复前若发生不兼容的内容、投影或尺寸变化，则由本路的新成功结果建史。

#### Scenario: Exclude a different scene before a new output is accepted

- **WHEN** 同一 View 已有成功历史，安装另一 Scene 后先接受诊断输出，随后新 Scene 的普通颜色首帧获接受
- **THEN** 新 Scene 准备时取样资格为空，诊断输出期间先前成功记录仍可按其原 Scene 和票据核对。新 Scene 由自己首次匹配的普通提交发布历史。

### Requirement: Preserve opaque appearance across matched supported strategies

Forward、Forward+ 与 Deferred SHALL 在匹配的单样本受光配置下，对同一冻结场景、有效材质与实例、可见灯、相机、曝光、渲染矩形、阴影和环境输入交付等价的不透明画质。最近表面的选择基于现有覆盖和深度合同。具有共同确定胜出者的像素 SHALL 保持相同几何覆盖、最终 Reverse-Z 深度和核心、Unlit 及当前受支持辅助表面的可见性。MASK 及有效实例覆盖 SHALL 影响同一批样点。天空及留边 SHALL 服从同一图像范围和遮挡语义。

等价 SHALL 在正常接受且确认了实际策略的显示前线性 RGBA16F 和配对主 D32 上判定。已定义像素 SHALL 有有限数值。允许的核心 HDR 差异 SHALL 有针对相应输入预先登记的范围，可追溯至 GBuffer 编码、屏幕位置重建、阴影采样或工作色精度。Unlit SHALL 保持共享的颜色与覆盖。使用 Froxel 的路径 SHALL 保留同一有效方向灯和无范围局部灯贡献。溢出或合法的不确定查询 SHALL 用完整可见灯表保持对应画质，受光样点保留可辨认的实际退路。

经校验的 D12 不透明组合 SHALL 在三路径消费相同的有效材质、覆盖、表面框架和叠层顺序。ForwardExtension 与 Unlit 的胜出表面 SHALL 在 Deferred 的最终深度参与同场遮挡，写入约定的辅助表面并取消该像素的核心受光资格。后续颜色 SHALL 使用胜出的 Primitive 及相同的 OPAQUE 或 MASK 采样。最终受光 SHALL 只消费胜出表面的材质数据。已支持组合 SHALL 复用现有 GBuffer 附件，并保留与同次接受的阴影及不透明覆盖对应的深度。

#### Scenario: Compare mixed static surfaces with the matching accepted outputs

- **WHEN** 三策略分别接受匹配的核心静态实例和 Unlit MASK 输入，包含不同实例覆盖、前后遮挡、有限远面和固定比例留下的边缘
- **THEN** 在相同像素得到配对的覆盖、D32 和预曝光线性颜色。孔洞保留后方实际颜色，胜出的 Unlit 保留标准基色，核心的差异落在登记的精度范围内。留边和远面可由范围、覆盖与深度配对独立核对。

#### Scenario: Compare shadowed and unshadowed lighting under one effective profile

- **WHEN** 同一冻结场景的三策略实际消费相同阴影质量、方向光级联和局部阴影组，以及匹配的 IBL、天空与曝光
- **THEN** 相同接收面、遮挡区、亮区及天空的工作色和深度满足已登记的画质判据。移除阴影或环境输入的独立对照能辨认其对应贡献。

#### Scenario: Preserve global local lights through compact and fallback traversal

- **WHEN** 同一受光工作集含有限和无范围局部灯，Forward 使用完整表，Forward+ 和 Deferred 在实际照明中同时遇到正常格与受限额度造成的溢出格
- **THEN** 正常格保留适用的紧凑候选及全局灯；溢出格沿完整可见灯表取得贡献。三策略均在代表性受光像素和整图落入登记的颜色、覆盖与深度范围，负对照能发现遗漏的灯贡献。

#### Scenario: Compare supported material combinations and their actual light contributions

- **WHEN** 三条路径分别接受同一含 lit 组合、核心和变换基色 Unlit 的单样本静态场景，按固定灯光、实际影图与环境分别运行 Direct、仅环境贡献和带阴影的 Physical 光照
- **THEN** 对应票据的工作色、覆盖和深度满足预先登记的判据。局部或方向光、IBL、阴影、带清漆的发射及 Unlit 基色各有独立的可辨见证，移除对应受光输入或活动层能揭示响应缺失

#### Scenario: Resolve an overlapping auxiliary surface and its masked holes

- **WHEN** 同一场景中带活动扩展的 OPAQUE 与有变换 alpha 的 MASK、Unlit 和核心表面前后相交，并包括按现有稳定顺序决定胜出者的等深样点
- **THEN** 三路径交付相同的最终覆盖与 D32。Deferred 的通过覆盖样点来自实际胜出的 SurfaceAux 或核心生产，MASK 孔洞显示后方实际表面，辅助胜出点的最终 G3 不具备核心受光资格。各路径在对应影图保有一致覆盖

#### Scenario: Change an effective layer and confirm the corresponding history boundary

- **WHEN** 一个固定实例的合法覆盖变更使其活动层或 MASK 覆盖变化，随后通过一次正常图提交，期间有等待或诊断输出
- **THEN** 实际接受的颜色、覆盖和配对深度反映该实例的新结果。对应的历史资格在接受时按有效内容版本结算，等待和诊断仍遵循已有的接受合同

### Requirement: Scope the refraction background to the live view graph

折射背景 SHALL 由当前 View 的合格颜色消费者请求，随同该 View 的冻结渲染布局、相机及工作色版本交付。首个交付 profile 为正常单样本 Physical Lighting。普通颜色计划无对应需求时不声明分支，已声明分支仅在图中有存活读者时执行所需生产者并占用物理槽。仅表面、有效诊断、隐藏及无有效布局的请求 SHALL 继续按其已有计划工作。普通 Alpha Blend 仍以合成工作色为目的色。

背景 SHALL 是图内瞬态数据，提交保留只供实际在途访问。图池 SHALL 按存活计划的完整描述和已承诺、已录制或在途容量准入。Resize、隐藏恢复或跨 View 独立消费 SHALL 使用各自新图的当前布局、曝光及输出版本。兼容存储只有在原访问真正完成且持有已解除时才可再借出。背景无跨帧导出。ReflectionHdr、配对历史深度及 TaaHdr 的分配与发布由它们各自启用的消费者驱动。

所需背景未能准入、生成或交付时，本次候选 SHALL 沿现有失败合同返回原因及保留相应的上一接受记录。已发前缀 SHALL 按原录制及真实完成条件退休。恢复后只有本 View 的匹配正常提交能确认其新场景结果。

#### Scenario: Remove work without a surviving background consumer
- **WHEN** 正常图只有普通颜色及排序透明，或声明了背景但其唯一采样分支没有可达的输出。另有仅表面或诊断请求
- **THEN** 无背景复制、生成及物理槽进入实际执行计划，仍可见的表面预览按存活计划和当时的池占用准入，现有各路的匹配消费照常交付。折射背景需求本身不生成时域历史；同一 View 独立获准的 SSR 依其自身消费者取得透明前历史

#### Scenario: Resize and resume without borrowing in-flight contents
- **WHEN** 某 View 的背景仍由未完成的提交持有时，隐藏该 View 后以新渲染尺寸、有效矩形或曝光恢复，同帧另一 View 也有有效背景消费者
- **THEN** 隐藏的图无该 View 的新背景工作，CPU 图回调预留以本轮选中的 View 为准。恢复时每个 View 的采样结果对应各自的现行布局和曝光，原资源及其计量保持至真正完成和释放，恢复成功后由各自匹配的提交确认

#### Scenario: Preserve the accepted output when background work fails
- **WHEN** 有存活采样需求，但其背景存储超出可用容量或生产命令失败，随后限制解除并重试
- **THEN** 失败的候选报告相关原因且无新成功输出，已发工作继续受到提交保活保护。重试用当前输入重新产生背景，只有完整成功的新提交更新接受记录

### Requirement: Accept refraction from a complete current view plan

正常单样本 Physical Lighting SHALL 由通过该 View 可见性筛选且实际进入颜色计划的 Refractive Draw 请求透明前背景、后段深度及配套的冻结资源。无合格存活 Draw 的普通计划 SHALL 沿已有显式消费者决定背景需求。隐藏、裁剪、表面专用及不适用的诊断模式按各自需求准备。所有交付依该图本次实际描述、资源预算和该 View 的相机、曝光、内容版本准入。

所需角色、资源、Graph 编译或录制未完成时 SHALL 沿原 View 拒绝或等待合同保留相应旧记录。匹配的正常提交才确认折射配方及实际工作色。受影响的静态变化 SHALL 沿现有历史兼容规则，以内容身份和真正接受的生产者结算。无时域消费者的当前配置 SHALL 使用现有接受元数据表达变化。

#### Scenario: Admit only the live current refraction consumers

- **WHEN** 两个 View 分别从有和没有合格透射 Draw 转入隐藏、恢复或待准入状态，其中一个切换内容、栅格或颜色模式
- **THEN** 只有有效且存活的 Refractive 计划产生对应背景和后段深度，均属于各自 View。当其中一路所需资源不能准入时，保留该路上一接受记录并报告原因，可交付的另一路仍正常确认，已发资源按原票据保护

#### Scenario: Update accepted content identity after a material edit

- **WHEN** 来源或实例的透射有效配方、纹理槽或覆盖变化产生新冻结内容，本轮先遇到候选未接受，随后同一 View 正常出图
- **THEN** 未接受尝试保持上轮生产者及内容身份，成功提交按其真实变化确认；纯曝光或连续相机变化继续按原有兼容合同处理。两路 View 各自结算，同轮无历史消费者的配置沿已有颜色接受记录追溯

### Requirement: Accept the effective volume profile for the current draw and view

在正常单样本 Physical Lighting 中，只有通过可见性、配方和实例变换检查且进入本轮颜色计划的体积 Draw SHALL 产生体积专用资源需求。薄壁、无活动体积、隐藏及诊断 SHALL 依据各自实际作用准备。具有合法普通几何但有效世界变换含剪切或光程不可交付的个别实例 SHALL 报告具体体积限制，并在有薄壁能力时以薄壁提交；相同来源的其它可用实例继续交付体积。固定源支持只描述源配方。

每路正常接受 SHALL 记录实际体积或薄壁角色及其实体、Primitive、固定源、内容版本、实际 Shader 和提交身份。角色、绑定或图资源未准备完成时 SHALL 沿现有失败/等待合同保持匹配旧记录。影响体积的源、材质、槽或世界尺度变化 SHALL 在对应 View 成功接受时按既有静态历史兼容规则结算。

#### Scenario: Keep a sheared instance and a failed candidate distinct from active volume

- **WHEN** 主路和离屏 View 分别看到同源实例的正常体积与层级剪切退路，其中一路在合法的体积编辑后遇到候选未准入，再恢复正常提交
- **THEN** 合格实例使用体积，剪切实例的匹配票据报告薄壁及明确原因。只有实际体积消费者要求其深度/资源，未接受的一路保留各自旧记录，另一 View 继续按本次提交结算。当前配方身份在实际接受后更新

### Requirement: Confirm effective dispersion from the matching per-view color plan

每个 View SHALL 冻结自己的合法色散质量请求，缺省为 RGB。正常单样本 Physical Lighting SHALL 在体积可用、材质可产生可区分波段且该 Draw 存活时接受对应档位。Single IOR SHALL 对适用 Draw 接受中心 IOR 配方。无适用 Draw 的正常计划 SHALL 报告无色散需求。体积变换退路及纯薄壁仍按原计划和原因交付。诊断及隐藏状态 SHALL 由其实际用途决定是否有当前正常色散回执。逐 Draw 质量记录描述接受的着色配方，零透射或零厚度采样的逐片元结果仍由该配方的端点处理。

匹配的当前正常输出成功接受后，实际质量 SHALL 与该 View 的 Scene、内容、文档、布局、Shader 代及提交身份一起发布。候选准备或执行失败 SHALL 报告原因并保留该 View 上次接受的实际质量及身份，另一 View 独立交付。只改变 View 请求 SHALL 复用能共用的场景和 Shader 资源。实际生效的色散质量变化及有效色散材质内容变化 SHALL 在对应 View 接受时按生产兼容性结算历史；无适用色散的请求变化继续按实际颜色计划判断。

#### Scenario: Accept the quality switch independently of another view and an unaccepted candidate

- **WHEN** 两路 View 同时看到同一体积资产却请求不同档位，其中一路改变请求后先遭遇未接受的准备或背景失败，随后当前正常候选成功
- **THEN** 两路共享合法静态输入且各自确认与其正常输出相符的档位。失败期间只暴露该路真实准备原因及原有票据，匹配的成功提交才更新质量并结算其历史兼容性。另一 View 的接受和历史身份独立

#### Scenario: Distinguish thin fallback and diagnostic rendering from active dispersion

- **WHEN** 同一源在可交付体积的正常受光、剪切后的薄壁退路及有效诊断中出现，各 View 均保留 RGB 请求
- **THEN** 只有实际参绘的合格体积回执确认 RGB 配方，薄壁报告实际角色与限制，诊断显示自己的状态或有原身份的正常历史。未参加正常输出的目标没有当前色散回执

### Requirement: Confirm the composite against the accepted work of its own view

正常场景图 SHALL 为每个选中的颜色 View 交付同一冻结工作对应的合成色和代表性深度。该配对的来源 SHALL 随同一 View 的实际颜色生产者，以 Scene 身份及静态内容版本、生产相机及曝光、渲染布局、实际路径、Shader 代和正常提交票据确认。接受依据 SHALL 包括本图对该 View 的实际消费或出口。主 View 与离屏 View 具有各自的候选和已接受记录。仅表面和诊断 SHALL 沿自己的生产与接受合同交付。

折射背景、独立后段深度和实际采样输入 SHALL 随当轮活跃消费者准入。无折射的合成深度 SHALL 直接使用已有 D32 版本。独占的背景需求仅由实际声明的消费者驱动，原有显式采样请求仍可独立使用背景。编译、准备、执行或提交未满足当前计划时，候选 SHALL 沿用现有失败原因和回退逻辑，上一可读输出保持其原身份。已发工作与受保留资源 SHALL 由实际图引用和票据保护至安全退休。

各正常单样本配置的接受记录 SHALL 表达合成的实际生产身份及对应角色的历史兼容性。按同一实际生产合同接受的连续相机位姿或曝光变化 SHALL 保持相应兼容性。已接受的静态内容或不兼容生产变化 SHALL 按受影响 View 的新记录重新结算。TAA 解析从实际时域前 HDR 及其代表性深度交付独立的稳定颜色角色。时域图资源 SHALL 由其实际消费者请求。

#### Scenario: Preserve a peer and an old output while composite resources change

- **WHEN** 主 View 与离屏 View 观察同一静态场景，但相机、矩形或可见折射需求不同。一次资源重载或当前计划准入失败使一路暂时无法接受新合成，且上次输出仍可读，之后恢复可用输入
- **THEN** 未接受的一路提供当前原因及原有实际票据。另一路可按自己的可用计划继续接受。恢复后新 HDR、代表性深度及成功回执对应各自本轮生产身份，在途工作和合法保留的旧输出仍可按原票据解释

#### Scenario: Limit composition to the live depth and color demand

- **WHEN** 先接受含折射的普通颜色，再使该 View 仅有普通 BLEND 或完全退出颜色消费，同时另一路仍消费折射背景
- **THEN** 继续交付的无折射颜色使用自己的最终不透明 D32，后段深度副本和独占折射资源随实际需求消失。仅表面请求继续取得对应的表面输出，另一 View 保留自己所需的独立背景与合成结果

### Requirement: Scope screen surface work to the live consumers of each view

每个 View 的屏幕输入请求 SHALL 与其有效布局、实际选定的不透明策略和同次冻结的几何准备配对。真实颜色依赖和预览专属需求独立准入。当轮没有实际消费请求时，系统 SHALL 省去专属准备及原生角色请求。只有当前计划的存活读者能驱动前置表面、深度层级及其附加上传。可单独读取原主 D32 的后继继续以其实际写入者为依赖。提交一组候选之前 SHALL 按该组实际消费者核对格式、用途、尺寸、存活 mip 及预算。层级和预览只使用配对当前 View 的图资源。

准备、声明或资源准入无法满足预览专属需求时，SHALL 以具体原因撤掉其附加工作，保留已就绪且能独立完成的颜色及其它有效消费者。每次选择不同 View 组合重建图时 SHALL 重新核对该组合的预览准入。只有满足本轮实际消费和正常接受条件的 View 才可发布新输出。上一接受的场景结果及在途引用继续受原身份和实际完成保护。

#### Scenario: Cut unused screen input work and keep independent demands

- **WHEN** 主 View 请求可见法线或层级预览，另一个 View 有自己的不同输入需求，随后主预览关闭或被完全裁剪
- **THEN** 当轮主 View 专属读者、层级、额外附件和上传随其实际需求消失。独立 View 的有效需求使用自己的相机与矩形继续交付，主 View 仍能按实际策略提供普通颜色。

#### Scenario: Reevaluate screen preview admission when a view combination is retried

- **WHEN** 双 View 图的容量先拒绝包含预览的计划，再拒绝去掉预览的双 View 计划，而主 View 独立有足够空间
- **THEN** 实际主 View 单独试图时重新判断预览需求和容量。能准入时在新正常票据交付配对预览，只允许颜色时交付颜色及当前预览原因。未交付的 View 保留自己的结果和票据。若实际只交付离屏 View，主预览不驱动该离屏图。

### Requirement: Prepare ambient occlusion only for a live opaque lighting consumer

每个 View SHALL 独立持有并冻结合法的屏幕 AO 请求。缺省为关闭、Medium、半径 0.30 m、bias 0.01 m 和强度 1。请求 SHALL 支持 Low、Medium 和 High，有限半径 `[0.01,5]` m、有限 bias `[0,0.5 × radius]` m 和有限强度 `[0,2]`。请求整体通过当前 View 的身份和数值校验后才可应用。被拒绝的请求 SHALL 给出可定位原因并保留原请求。

只有开启且强度大于零的正常单样本 Physical Lighting、具备 IBL 且当轮选中的不透明颜色计划实际含相应读者时，才 SHALL 为该 View 准备 AO。关闭或无适用读者时 SHALL 省去 AO 专属角色、图节点、附加资源和上传。共享表面与深度层级由所有其它实际读者独立决定。AO 所需的输入、程序、绑定和图资源 SHALL 与该 View 本轮实际策略、相机和矩形配对。

AO 专属准备或提交前容量无法满足时，SHALL 以可定位原因选择同一 View 的单位屏幕可见性方案，前提是该普通颜色方案符合自身接受合同。重建各组候选时 SHALL 按当前选择和实际活跃读者重新评价资源及上传需求。缺少合法匹配颜色的尝试 SHALL 沿该 View 已有失败合同处理。未影响的 View 及其它图读者按自己的合同继续交付。

#### Scenario: Prune ambient occlusion work while keeping another live reader

- **WHEN** 主 View 先交付有效 AO，随后关闭、将强度设零或切换为没有间接不透明颜色消费的模式，同时一个独立 View 继续有有效 AO 需求，或者主 View 仍有可见的合法层级预览
- **THEN** 主 View 采用单位屏幕可见性和对应状态。该 View 的 SAO 专属生产、绑定及上传不再存活。层级预览只保有实际请求的前缀。独立 View 继续依自己的栅格、相机和档位交付。

#### Scenario: Accept neutral color and recover on the affected view

- **WHEN** 同一场景的两路正常颜色具备各自的 AO 需求，其中一路的 AO 专属准备或已确认的容量准入失败，但对应中性方案仍可正常接受，随后资源恢复
- **THEN** 受影响 View 保留请求并显示具体原因，在成功票据上确认实际采用的单位屏幕可见性。对端仍沿自己的有效计划独立交付。当前请求的完整 AO 就绪且匹配颜色被接受后，受影响 View 确认实际启用。

### Requirement: Confirm ambient occlusion with the accepted color that consumed it

当前准备结果和最后接受的实际 AO 状态 SHALL 可独立辨认。有效 AO 参数、实际档位、工作范围及参与生产的程序身份 SHALL 与本 View 的普通 HDR、实际路径、布局和完整正常提交一并确认。预览专属程序、未消费或失败候选、安全 UI 及其他 View 的回执均无权确认本 View 的 AO。

实际生效的开启、关闭与退路、使用中的参数或生产程序身份变化 SHALL 随该 View 最新正常接受记录按现有生产语义结算兼容前驱。纯相机连续位姿或曝光变化沿现有兼容规则处理。仅预览、未使用的程序、以及实际一直为中性时的 AO 参数修改 SHALL 保持原有兼容性。此合同应用于已有生产记录。

#### Scenario: Keep actual AO identity through an unaccepted candidate and a later switch

- **WHEN** 一个 View 已接受 AO，修改生效参数或已用程序后首个候选未被接受，随后合法的普通颜色使用新的 AO 或确认中性退路，另一个 View 的实际计划保持兼容
- **THEN** 未接受的候选保留原有效值与票据。该 View 成功确认实际生产变化后才结算兼容前驱，对端继续依自己的匹配票据。仅更换预览程序或在持续中性期间修改参数时，兼容生产可以继续使用其前驱。

### Requirement: Admit contact shadows only for a live opaque lighting consumer

每个 View SHALL 通过类型化入口持有和校验独立的 Off、Low 或 High 请求。新 View 缺省 Off，非法档位 SHALL 报告原因并保留原请求。准备 SHALL 根据当前实际颜色分支、已准入的主方向光、完整不透明表面、设备能力及所需屏幕输入决定有效状态。只有存活的正常不透明受光消费者 SHALL 驱动接触专用 Pass、附件和上传。Off、无合格消费、无主方向光有效组或输入不可用时 SHALL 使用现有中性接触路径。共享表面与深度级数 SHALL 由所有实际存活的读者决定。

在录制前可恢复的可选准备或容量拒绝中，该 View 的可用中性候选 SHALL 继续消费已有阴影图，并报告效果退回的原因。重试 SHALL 按实际选用的 View 和读者重算资源，保持其余读者所需工作。其它 View SHALL 继续按各自实际准入独立交付。已发命令和图执行错误 SHALL 按既有失败合同结算。

#### Scenario: Prune contact work with an independent screen reader still live

- **WHEN** 正常受光 View 使用接触阴影及 AO 或独立表面预览，随后撤去接触请求或普通受光读者，仍有自身存活的其它屏幕读者
- **THEN** 接触专有工作随其消费者消失，共同表面与被其它读者使用的深度级仍正确交付。只有独立表面或透明受光时，没有接触专有工作。

#### Scenario: Recover an optional contact capacity rejection independently

- **WHEN** 两路 View 从同一 Scene 使用不同的接触请求，其中一路的接触候选超过可恢复容量，且该路的普通阴影图候选可接受
- **THEN** 受限路只确认其实际接受的单位接触因子和容量原因，原阴影图仍被正确消费。另一 View 的当前状态取自自己的可接受候选。额度恢复后，受限路按本轮有效请求和配对表面重新追踪。

### Requirement: Confirm contact usage with the accepted color that consumed it

已接受接触状态 SHALL 与实际普通颜色的 Scene、View、请求版本、渲染矩形、灯身份、相关 Shader 生产身份和提交票据配对。关闭或退回中性时 SHALL 发布该次普通颜色对应的实际中性状态。候选等待、取消、拒绝、独立预览、诊断和安全 UI SHALL 保留上一份相同场景的普通颜色接触回执。视口颜色的可读性与替换 SHALL 继续遵守既有 ViewOutput 合同。

本 View 的颜色兼容判断 SHALL 反映实际接触生产的配方与相关程序。普通颜色对同一接触生产具有连续的前驱资格时 SHALL 按既有兼容规则接续。接受不同有效档位、有效灯或相关配方后 SHALL 按已有边界更新对应历史资格。当前尚未被消费的请求 SHALL 与已接受生产分开。

#### Scenario: Preserve an accepted contact result through an unaccepted change

- **WHEN** 一路 View 接受 Low 颜色后请求 High，经历未接受候选和级联诊断，随后恢复并接受匹配 High 的普通颜色
- **THEN** 继任普通颜色接受前仍可辨认 Low 的票据与状态。接受切换以实际 High 消费确认接触档位和颜色兼容身份，只结算该 View 的历史。

### Requirement: Admit and publish reflections for the normal color of each view

View SHALL 独立持有 Off、Low 或 High 的合法请求，新 View 缺省 Off。准备 SHALL 按当轮选中的正常单样本透视 Physical Lighting、实际环境照明及有机会消费基底反射的 OPAQUE/MASK 绘制选择计划。正交请求保留原值并报告该投影不支持。Direct、仅天空或仅透明着色、诊断或仅表面读取没有独立的 SSR 需求。Off 或没有消费者时，SSR 专有历史导出、追踪、过滤及上传 SHALL 随需求裁剪；其他读者所需的表面和深度继续按原合同交付。

获准且没有兼容历史的普通颜色 SHALL 使用零屏幕输入，并在本次成功提交后建立可供下一帧使用的颜色/深度对。已有兼容历史时 SHALL 从该路最近的合格提交取样。该 View 的回执 SHALL 分辨本次是否只建立历史、是否执行追踪及所属实际档位、读自哪笔提交和本次提交；单像素命中情况不改变已执行计划的档位。

可恢复的可选资源或程序准备、录制前容量拒绝 SHALL 允许该路沿现有有界重试选用可准入的中性计划并报告原因，另一路按本轮实际选择独立结算。匹配的正常色接受且关闭或退回无历史计划后，旧角色失去后续追踪资格；恢复请求后由新的成功配对启动。没有该 View 的正常接受（含暂停、仅诊断、安全 UI、失败前缀和 Fatal）时 SHALL 保留其原记录与原票据。颜色及两项导出身份不匹配时不得拼装新历史；已执行工作的资源按真实票据退休。

#### Scenario: Prime a cold history and trace without a second cold start

- **WHEN** 合格透视 View 首次启用 Low，连续两次成功提交相容的正常图，之后以 Off 接受正常颜色再恢复 Low
- **THEN** 首次以 IBL 出图并发布同次颜色和深度，第二次可追踪并标明读取首次票据。Off 帧裁掉专用工作及旧历史资格。恢复后的首个正常提交重新建立配对。

#### Scenario: Accept one view while its peer retains a readable old pair

- **WHEN** 两个 View 拥有可区分的最近成功历史，双路图在录制前被拒，最终只有一路成功提交；另有一次失败尝试已发出带退休票据的命令前缀
- **THEN** 只给获得匹配输出的 View 确认新状态。失败、暂停或仅被旧颜色展示的一路保持自己的旧记录和原始来源，前缀票据不能发布历史。资源恢复后两路依据各自最近接受的配置和配对决定能否取样。

#### Scenario: Keep ordinary lighting usable during a recoverable reflection rejection

- **WHEN** 请求 High 的一条普通颜色计划因 SSR 角色或可选存储暂时不可用，仍可接受原环境光照，且同一表面被 AO 或接触阴影读取
- **THEN** 该颜色可接受中性 SSR 和本轮具体原因，独立屏幕读者保持实际准入的输入。限制解除后先建立新的有效配对，后继兼容帧才确认追踪。

### Requirement: Admit and confirm height fog from actual per-view production

每个 View SHALL 独立拥有 `Off` 或 `Analytic` 高度雾请求，初始为 `Off`。正常单样本 Physical Lighting 的有效合成有实际后处理读者，且 Scene 介质已配置并有正消光系数时，`Analytic` SHALL 在程序与本轮参数就绪后应用。具有正常天空出口的纯背景场景可使用该 profile。没有正常场景结果、仅表面或诊断、请求关闭、无介质或零密度时，SHALL 按现有通路继续；需要显示 HDR 时直接使用透明后合成色。未就绪时 SHALL 有具体原因并使用适用的普通中性计划或现有的图失败退路。中性计划 SHALL 省去雾专用图目标、参数上传和 Pass。

每个 View SHALL 依据实际存活的颜色生产与消费，连同所属 Scene 及内容版本、相机和曝光、代表性深度及覆盖、渲染矩形、实际路径、有效雾档位及相关程序身份，在本轮匹配的正常提交取得非零票据后确认物理结果。请求、等待、诊断、失败的图尝试、过期候选和安全 UI 旧色 SHALL 保留先前已接受的物理雾回执；后续匹配的正常中性生产成功时可确认其实际关闭状态。一 View 接受或失败 SHALL 仅影响该 View 所在的接受记录。

普通接受记录 SHALL 用雾的实际有效介质/profile 及参与生产的程序身份表达时域前颜色兼容性。仅本 View 的实际雾生产变化时，普通时域前颜色 SHALL 从无前驱开始，兼容的透明前 `ReflectionHdr` 保持其独立资格。保持同一生产设置时，连续相机位姿、曝光变化及雾资源池轮转 SHALL 沿用各角色原有兼容条件。Scene 介质编辑按静态 `RenderContentRevision` 保守失效规则处理。高度雾 SHALL 将代表性深度与透明可靠性交付下游时域消费者。

#### Scenario: Toggle a live fog stage on one view while reflections continue

- **WHEN** 同一静态 Scene 的两个正常 View 已各有兼容反射历史，主 View 只切换有介质的雾请求，随后在该档位移动相机并改变曝光
- **THEN** 切换的普通时域前颜色以零前驱接受，未更改的另一个 View 按其自身输入结算。主 View 反射可继续读取它自己的透明前颜色与深度对，后续兼容位姿和曝光帧接续各自角色的前驱。

#### Scenario: Bypass fog for a neutral or diagnostic consumer

- **WHEN** 同一有雾 Scene 的一个 View 关闭高度雾，另一个消费实际雾后 HDR。随后关闭的一路只执行材质诊断，并在 Scene 消光系数改为零后重新以 Analytic 请求正常颜色
- **THEN** 关闭或零密度的正常颜色直接使用透明后版本，没有该 View 的雾专用图资源和上传。先前启用的一路可独立接受雾后 HDR。诊断保有自身颜色语义及已有的物理雾接受记录。

#### Scenario: Accept a recovered normal color after an unaccepted fog candidate

- **WHEN** 一个有已接受物理结果的 View 尝试使用新雾设置或程序，但正常图失败或产物已被新输入取代，另一 View 仍能正常出图，其后受影响 View 以当前匹配输入成功
- **THEN** 先前同 View 的只读接受记录与票据在失败期间有效，另一 View 独立确认。恢复时以本次实际雾状态、切换对应的前驱及该次票据确认；失败时的候选从未成为接受记录。

#### Scenario: Advance static content identity after a medium edit

- **WHEN** 同一已打开 Scene 的雾消光或高度参数经有效领域编辑后，两个 View 再次分别接受正常物理帧
- **THEN** 两路的静态内容身份采用新版本，依该 Scene 的保守规则重新取得普通与反射的历史资格。介质与请求各自依所属 owner 保留。

### Requirement: Admit and publish a per-view TAA sample and history

实际采用 TAA 的普通颜色候选 SHALL 使用本 View 的 Halton(2,3) 16 样本环。序列起于首次启用的成功采样，只在本 View 接受匹配的 TAA 场景提交时推进。稳定裁剪、阴影拟合和图像交互使用各自的稳定投影，当前场景采样使用带本次偏移的生产投影。普通 None、FXAA 及诊断输出 SHALL 使用零时域抖动。设备、Shader、当前图资源及预算须满足本次 TAA 计划。准备失败 SHALL 保留合法请求和最后确认的输出身份，报告具体原因。获接受的输出 SHALL 标明实际采用的 AA 计划。只在实际有效的 TAA 计划中分配、声明或保留新的 TAA 专用图资源。

每笔成功 TAA SHALL 在同一 View 与场景票据下交付稳定 `TaaHdr`、当前合成 raw D32、历史覆盖与透明可靠性、实际生产相机、两种栅格、jitter 和预曝光。View SHALL 原子检查各图版本与接受身份，发布同笔配对并区别只重建当前颜色与有相容前驱这两种状态。普通输出确认关闭 TAA 时，旧角色 SHALL 解除取样资格。没有本 View 的普通接受结果时保持既有回执，资源释放遵循图保留引用和实际完成票据。`ReflectionHdr` SHALL 继续在透明前独立确认，符合相同 raw 深度版本时双方可共享只读 D32。

#### Scenario: Consume the corresponding accepted sample from each view

- **WHEN** 两个 View 在同一提交获接受但相机和栅格不同，随后主 View 遇到图失败或仅有安全 UI，离屏 View 独自提交，再恢复主 View
- **THEN** 离屏 View 仅推进自己的序列和历史，主 View 恢复使用它自己的下一样本，失败尝试未推进或拼接其他 View 的成员。成功恢复只读自己的相容前驱并发布同笔的下一组出口。

#### Scenario: Prime when the temporal producer changes and preserve independent reflection

- **WHEN** 已有两种历史的 View 保持合法配置连续移动及调整曝光，然后先切换有效雾或 TAA 解析程序，再切换实际路径或明确 camera cut，最后正常接受关闭 TAA
- **THEN** 连续相机与曝光变化可接续。每次不兼容生产只从对应角色新建历史。雾与 TAA 专有变化保持兼容的反射历史。关闭后的新图只保留其余实际读者所需的出口，从关闭恢复的首个 TAA 提交重新建史。

#### Scenario: Preserve accepted quality when a temporal candidate cannot be prepared

- **WHEN** 当前已有正常输出，用户请求 TAA，匹配的管线未就绪或本轮所需的附件和图存储超限，而另一路仍可提交
- **THEN** 本路显示其最新请求、实际等待或拒绝原因以及先前确认的配置，另一 View 独立提交。条件满足后只有实际执行 TAA 且匹配当前请求的普通提交才确认 TAA、当前样本及配对历史。

### Requirement: Admit and confirm physical depth of field independently per view

View SHALL 保存默认 Off 的景深请求。Physical 请求 SHALL 仅在具有有效单样本正常颜色布局的透视 Physical Lighting 上按本次实际镜头、代表性深度、设备用途和就绪 Shader 组合准入。Forward、Forward+ 和 Deferred SHALL 消费同一种后处理 profile，适用于合格的主 View 和离屏正常输出。景深 SHALL 消费当前 View 冻结的参数，投影派生及镜头有效性在本次活动相机确定后检查。

关闭、正交、适用的预览或诊断旁路、无可用输出和景深未就绪时 SHALL 省去该 View 的景深专属图工作和瞬态分配。正交请求、无可用镜头参数、设备限制或 Shader 准备问题 SHALL 保留合法请求，提供对应原因并沿正常可运行的基线输出继续处理。图的真实容量、录制或提交失败 SHALL 遵循既有的失败和输出保留合同。

View SHALL 只对匹配请求、场景、相机和布局且实际接受的本图显示输出确认景深状态、有效 profile 及其成功工作身份。启用状态 SHALL 由该输出实际消费的存活镜头合成生产者确认。过期工作、拒绝或失败的图、未渲染的 View 和另一 View 的工作 SHALL 保有各自的原有接受状态。景深中间产物 SHALL 以当图资源和实际在途票据管理。

景深设置、仅用于景深的镜头参数变化以及景深专用 Shader 的变更 SHALL 保留仍相容的 `TaaHdr` 和 `ReflectionHdr` 前驱资格。光圈对曝光的作用按既有一次预曝光和必要的历史重标定处理。发生投影、上游生产身份或尺寸变化时 SHALL 继续采用各历史角色的兼容合同。

#### Scenario: Bypass an orthographic or optically inadmissible request

- **WHEN** 保有 Physical 请求的 View 使用正交投影，随后切到透视且对焦距离等于其有效焦距，最后编辑出可用镜头
- **THEN** 前两笔正常输出分别显示实际投影不支持和镜头条件无效，沿各自相机继续显示基线 HDR，图无景深专属工作。镜头及完整计划就绪后，由匹配的成功输出确认 Physical 生效。

#### Scenario: Preserve the two compatible predecessors through lens-only changes

- **WHEN** 同一透视 View 已建立 TAA 和反射历史，先后切换 DoF、编辑对焦距离并接受仅改变 DoF 角色的 Shader 更新，其上游生产条件仍相容
- **THEN** 正常输出的镜头合成和有效状态随实际准备变化。两种历史仍从各自同 View 的最近相容生产票据接续，二者的颜色生产点保持在景深之前。

#### Scenario: Confirm each scene output through independent matching work

- **WHEN** 同一提交准备不同景深请求的两个 View，随后一路景深未准备完、被拒绝或提交失败
- **THEN** 每个 View 以自己的实际显示生产和接受票据确认景深。有匹配的正常旁路输出时可确认 Off 及其原因。没有匹配普通输出的 View 保留自己的最近接受记录，另一 View 可独立确认其有效输出。

#### Scenario: Charge the actual reflection work in the joint attachment budget

- **WHEN** 路径切换使旧 SSR 历史与新路径失配，当前预算可以容纳景深加反射捕获，但不足以同时容纳景深及 SSR 追踪
- **THEN** 只建立新反射历史的票据可以确认景深。下一笔使用相容前驱实际追踪时计入追踪开销，并按预算确认景深旁路。

#### Scenario: Re-evaluate lens attachments on a reduced graph attempt

- **WHEN** 同一取得的初次构图因 SSR 与景深的联合附件开销旁路景深，随后图容量拒绝使另一次尝试撤去 SSR
- **THEN** 减少效果的图按实际剩余附件重新决定景深资格。该图包含且成功交付镜头合成时发布 Physical。若减少后的场景图仍因真实容量拒绝，该 View 保留此前接受的镜头结果。

### Requirement: Admit and confirm HDR bloom independently per view

每个 View SHALL 保存 `Off`、`Low` 或 `High` 请求及阈值和强度，默认 `Off`、阈值 `1.0`、强度 `0.10`。阈值 SHALL 为区间 `[0, FP32_MAX]` 的有限场景线性亮度，强度 SHALL 为区间 `[0, 1]` 的有限无量纲增益。非法请求 SHALL 在接受整组设置前拒绝，保留该 View 上个合法请求。Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 可在透视和正交布局使用同一后处理 profile。主 View 及离屏 View SHALL 各自依据冻结的请求、实际渲染矩形、颜色存在性、设备格式用途、就绪程序和剩余预算决定准入。

Off、零强度、诊断、仅表面或无正常颜色消费者 SHALL 省去该 View 的 Bloom 专用 Pass、附件与上传。格式、必需程序未就绪或本 View 的 Bloom 增量超出预算时，匹配的正常基线输出 SHALL 可以沿本轮镜头前序生产者继续，保留合法请求并报告本轮旁路原因。真实图失败 SHALL 适用现有的失败与接受合同。Bloom 专用图资源 SHALL 随实际读写和在途票据管理。

实际档位和层数 SHALL 只由匹配当前请求、场景、相机和布局的正常输出确认。活跃 Bloom SHALL 由本次图中实际供显示变换读取的存活合成出口和成功提交票据证明。旧输出、拒绝或失败的候选、诊断或未渲染的 View SHALL 保有各自上一次正常结果的归属。同一提交内的两路 View SHALL 各按自身的输出和来源确认。Bloom 开关、阈值、强度、档位及仅用于 Bloom 的程序变更 SHALL 保持仍相容的 `TaaHdr` 和 `ReflectionHdr` 前驱资格。

#### Scenario: Accept different bloom settings for two views

- **WHEN** 合格的主 View 与正交离屏 View 在同一提交分别请求 Low 和 High，随后只将一路的强度改为零，最后仍在正常路径上关闭另一路
- **THEN** 两路分别确认实际档位、层数和成功提交身份。零强度和 Off 的正常颜色直接采用该路的前序 HDR，没有本路 Bloom 工作或瞬态增量。另一 View 的有效设置由自己的生产和票据决定。

#### Scenario: Bypass an unavailable bloom branch and recover

- **WHEN** 一路有合法开启请求，但必要程序仍在等待或该路 Bloom 增量超出已准备的附件预算，随后条件解除，同场景的另一 View 仍按自己的计划出图
- **THEN** 受限帧可接受原 HDR 链及具体的 Bloom 旁路原因。解除限制后，只有存活的 Bloom 合成实际进入匹配的正常显示输出才确认启用。失败或已经过期的尝试保留各 View 上笔已接受的回执。

#### Scenario: Preserve the eligible color chain under upload pressure

- **WHEN** 正常链的存活写入能通过设备预检，而启用其中某个 View 的 Bloom 后会使写入超出当前额度
- **THEN** 该路以具体上传容量原因旁路 Bloom，保留已经合格的上游效果和合法请求，并在重新核对存活写入后接受新颜色。额度恢复后可以确认 High 或 Low。基线也无法通过时沿现有容量失败规则处理。

#### Scenario: Charge a live explicit refraction background to the bloom budget

- **WHEN** 没有折射 Draw 的正常 View 声明显式背景，当前配置容纳正常链和 Bloom，但余量不足以同时保留独立读者使用的背景 mip 链
- **THEN** 背景读者存活时，包括启用 Bloom 的候选还会超出整图瞬态预算的情况，受限 View SHALL 可在基线图获准后交付该读者及前序 HDR，并报告 Bloom 附件容量旁路。读者被裁剪时，Bloom 可按剩余容量正常确认。两种情况下合成深度都沿用原 D32。基线图本身超出整图容量时，View 沿现有拒绝合同保留上次接受记录。

#### Scenario: Continue both temporal roles across a bloom-only edit

- **WHEN** 透视 View 有相容的 TAA 和 SSR 历史，只改变 Bloom 请求或仅供 Bloom 的程序身份，随后有一次未接受的正常图尝试
- **THEN** 成功帧继续读取各自合格的历史前驱并推进相应配对，采用新 Bloom 的帧只更新本 View 的显示前镜头结果。未接受的图保留上次正常回执和两类历史票据。

### Requirement: Admit and confirm color grading independently for each view

每个 View SHALL 保存独立的类型化调色请求。无量纲的 `temperature`（色温）和 `tint`（色偏）各为 [-1, 1]，默认 0。无量纲的 `contrast`（对比度）为 [0.5, 1.5]，默认 1。无量纲的 `saturation`（饱和度）为 [0, 2]，默认 1。全默认值 SHALL 表示 D07 中性调色。输入 SHALL 为有限值，非法请求 SHALL 作为整组拒绝，相同合法值重复提交 SHALL 保持幂等。

正常 Physical Lighting 候选 SHALL 封存本 View 的合法请求与文档身份，实际显示图 SHALL 读取与其选定 profile 和调色值相符的 LUT。等价输入在同设备同一图内 SHALL 共用一份 LUT 及其所需的一次写入，可复用的已初始化 LUT SHALL 直接供后继使用。不同调色值 SHALL 独立读取各自的数据，在途及准备中的读取 SHALL 保有自身的资源。处理布局、AA、路径、相机曝光、场景及与此 LUT 无关的 Shader 变化时，仍可使用同一可用的表。待初始化的 LUT SHALL 从包含实际存活写入的完整可靠提交取得可复用状态。仅准备写入、图取消、写分支被裁剪或提交失败前缀时，待初始化的表仍需在后续有需求的图中写入。

本图独占的冷表写入 SHALL 以其消费 View 接收 Pass 失败原因。共享写入 SHALL 保持共享归属。重建 SHALL 按新图的消费关系确定归属。

View SHALL 只从匹配当前请求、实际消费其 LUT 的正常场景颜色确认有效调色值及提交身份。主视口确认 SHALL 具备本图的有效 UI 消费，离屏输出 SHALL 具备自己的有效交付回执。另一 View 可以独立接受。准备或图执行失败、过期候选、隐藏无消费者及安全 UI 的旧图读取 SHALL 保有旧配置和结果来源。诊断或测试输出 SHALL 保留合法请求并显示各自的旁路状态。调色值、显示专用程序和 LUT 代 SHALL 只影响显示及下游结果；在上游生产条件兼容时，两类时域历史 SHALL 继续沿各自前驱使用。

#### Scenario: Share equal grading while keeping different grading independent

- **WHEN** 同笔主 View 与离屏 View 先采用相同合法调色，随后只改变一路的调色并交付两个正常结果，再以相同值继续渲染
- **THEN** 同设置仅有一份实际使用的 LUT，异设置各读相应的 LUT 及颜色，另一 View 的合法配置继续可用。确认初始化后后继使用现有表，各路票据和有效设置对应其实际显示

#### Scenario: Recover after an unaccepted grading change

- **WHEN** 兼容的 TAA 与 SSR 已获得前驱，一个新调色候选缺少可用 LUT 准备或正常图未成功接受，同 View 后续用相同合法请求恢复
- **THEN** 失败期间报告候选状态并保有先前有效图及其配置。恢复图只有实际消耗该调色 LUT 并成功接受后才确认新值。若上游条件保持兼容，前驱仍取该 View 最后成功的历史，调色编辑对 HDR、代表性深度及物理曝光的生产合同无影响
