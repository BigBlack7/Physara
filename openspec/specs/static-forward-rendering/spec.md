# static-forward-rendering Specification

## Purpose

规定首个真实静态场景 Forward 子图如何消费已准备的每 View 工作集，交付反向深度、标准 Unlit 和带明确语义的材质预览。

## Requirements

### Requirement: Assemble the supported visible draws before graph execution

Forward SHALL 使用已准备的 View、对象与可见 Primitive 集，交付预解析的有序 Draw、批次、资源版本、索引区间、绑定和 Pipeline。支持的 OPAQUE、MASK 和核心 BLEND 绘制 SHALL 使用实际生效材质。超出本 profile 的可见 Primitive SHALL 有可定位的原因，已有可绘项仍可明确标记降级后合成。仅有不可绘项时返回带原因的不可用结果。构图和执行 SHALL 消费帧内准备值，执行只按本图权限访问资源和录制命令，Pipeline、布局和 Shader SHALL 在执行前就绪。

#### Scenario: Render supported primitives alongside an unsupported route

- **WHEN** 一个可见场景同时包含 OPAQUE、MASK Unlit、核心 BLEND 与需要当前不透明扩展着色家族的 BLEND Primitive
- **THEN** 前两项使用各自真实几何及材质参与遮挡。核心 BLEND 进入共享后段颜色合成。需要扩展着色家族的 BLEND 按实际源槽报告受限原因，其他可绘项继续交付

#### Scenario: Reuse fixed preparation after the source scene has advanced

- **WHEN** 一份已封存的帧引用确定的场景快照与几何，CPU owner 随后有其它场景或资产版本可用
- **THEN** 此图的 Draw 只消费原准备代及许可范围，后续准备按后来版本产生自己的 Draw

#### Scenario: Admit a cold geometry range before optional page growth

- **WHEN** 帧槽上次提交已完成，新可见集需要冷几何，当前余量与安全槽可回收的绘制容量合计足够容纳实际几何、材质和绘制输入
- **THEN** 当前区间与可选增长分别准入。容量只够必要准备时，新页取当前区间所需字节，本 View 同帧交付实际可绘项。对端已获准的预留和其他在途槽的存储继续保有

### Requirement: Produce forward depth and color for the effective image rectangle

Forward SHALL 提供按真实需求组装的表面准备和不透明着色入口。前置深度被消费时 SHALL 产生可验证的真实深度，颜色消费其声明的同一版本；其它组合由颜色绘制同时产生深度。单样本主视图 SHALL 使用 Reverse-Z，整张颜色和深度在绘制前初始化，相机输出只落在当帧有效图像矩形。远近遮挡及同深度的确定顺序 SHALL 在两个组合下保持一致。

#### Scenario: Show occlusion and padding in a fixed-aspect view

- **WHEN** 非对称的近远 Primitive 投影相交，固定比例相机的有效图像比离屏画布小
- **THEN** 在重叠处近几何占据反向深度和颜色，图像外保持已清除的背景，图代表本轮实际 View 布局

#### Scenario: Render initialized background after valid frustum culling

- **WHEN** 场景有可绘静态几何且准备成功，本轮相机使所有可绘项离开视锥
- **THEN** Forward 交付该帧的已初始化背景和清除深度，不把上一帧的几何留在当前画面

### Requirement: Display an explicit unlit and material preview profile

Forward 预览 SHALL 在现有 View Settings 提供 Base Color、World Normal、Material Channels、Emissive、Direct Lighting 和 Physical Lighting 模式。基础 View 仍以 Base Color 初始化。交互编辑器每次成功打开场景时，主 View SHALL 随新文档请求 Physical Lighting 并退出前一文档的阴影诊断。此举保留打开文件的相机、曝光、路径、AA 和其它持久化请求，不增加历史或未保存修改。Open 失败、取消或过期 SHALL 不改变原文档的预览和阴影诊断。空文档启动、New、Close、向当前文档导入模型、离屏 View 和固定输入采样各自保持原有行为。

打开成功后的手动切换 SHALL 保持到用户另选模式或下次成功打开。退出单项阴影诊断仍恢复原基础模式。就地返回物理受光 SHALL 同时解除阴影诊断并请求 Physical Lighting。预览请求不得写入 v1 文件。等待、拒绝及只读旧图期间 SHALL 区分最新请求、实际显示的来源和失败原因，只有匹配的新输出按原接受条件确认实际模式。

Unlit 在各模式使用标准基色。其余已支持表面在四种诊断模式显示基色、世界法线映射、`R=AO/G=roughness/B=metallic` 或线性自发光，在 Direct Lighting 显示直接光结果。Physical Lighting SHALL 使用同一表面模型、完整直接光、DFG 与自发光，并按实际环境用途加入 IBL 和天空。场景省略环境时，Physical Lighting SHALL 交付带 DFG 补偿的直接光及自发光。工作颜色 SHALL 保持有限的线性值并保留附件可表示的超白值。Physical Lighting SHALL 由固定 ACESToneMapper/ColorGrading profile 得到 display-linear 颜色，包括该视图内 Unlit 表面所交付的基色。Base Color、World Normal、Material Channels、Emissive 与 Direct Lighting 仍 SHALL 用线性限幅 [0,1] 定义诊断显示颜色，诊断值的含义沿用其工作色合同。ViewOutput SHALL 提供 display-linear 采样语义，UI 沿现有合成与窗口编码合同消费。界面 SHALL 如实报告当前请求、正常图已接受模式、物理照明范围及显示 profile 的可用性。模式切换沿现有 View 运行请求处理，已有 v1 场景 SHALL 可直接恢复。

#### Scenario: Change material preview without rebuilding static storage

- **WHEN** 用户在同一已加载场景的现有视口切换到法线、材质通道或自发光预览
- **THEN** 当前匹配帧显示对应诊断值与模式标识，Unlit 保持基色，已驻留且解释相同的模型、纹理与实例行可复用

#### Scenario: Preserve an emissive value above display white in the working output

- **WHEN** 非 Unlit 表面在 Emissive 预览中产生附件可表示的线性自发光值大于 1
- **THEN** 工作颜色保留该值，视口采样得到固定映射后的显示线性颜色，颜色转换和窗口编码各在自己的边界生效

#### Scenario: Select Direct Lighting from the existing viewport

- **WHEN** 用户打开含灯和已支持表面的场景，主动选择 Base Color 再请求 Direct Lighting，随后切回诊断模式
- **THEN** 合法请求先在面板可见，正常图实际采样并接受后确认匹配的模式和色值，暂时不可用时保留旧输出资格，诊断颜色与 Unlit 的标准基色仍可得到

#### Scenario: Shade a scene without an environment in Physical Lighting
- **WHEN** 现有 v1 场景无环境请求，用户选择 Physical Lighting，并使用已支持的受光几何
- **THEN** 正常帧交付带核心 DFG 补偿的直接光和预曝光自发光，视口报告场景未配置环境，遮挡及有效图像矩形符合当轮 View

#### Scenario: Open a scene directly into physical lighting

- **WHEN** 用户首次打开有受光几何的 v1 场景，随后选择材质预览或阴影诊断，再成功重开同一路径或打开另一文档
- **THEN** 每次新文档首个未经用户改选的正常场景画面均为 Physical Lighting，原相机和画质请求恢复，未遗留旧诊断。进入后仍能自由切换六种预览

#### Scenario: Distinguish an unsuccessful open from an unavailable new image

- **WHEN** 原文档使用阴影诊断，用户取消打开或打开非法文件，随后成功打开合法文档但其首张受光图等待资源或遭遇拒绝
- **THEN** 前两次原文档和预览保持。最后一次新文档保留物理受光请求，展示实际原因与有来源的旧图或占位，恢复后才确认新画面，不把等待改记为基色成功

#### Scenario: Return to lighting without changing the saved scene

- **WHEN** 用户在 World Normal 上开启有效级联诊断，先正常关闭诊断，随后再次开启并使用返回物理受光动作
- **THEN** 首次关闭回到 World Normal。返回动作直接请求无诊断的 Physical Lighting，保留阴影质量、相机、文档保存状态和撤销历史

### Requirement: Shade lit surfaces in the current pre-exposed working domain

Direct Lighting 的受光 OPAQUE 和 MASK SHALL 通过共享表面求值及核心 BRDF 交付完整的当帧直接光贡献。局部灯由已准备的不透明策略选择。覆盖、变换和背面法线沿用静态表面合同。透视观察向量 SHALL 取片元朝眼点的方向，正交 SHALL 使用固定反视线方向。几何粗糙度 SHALL 在覆盖分歧前取得有效导数，其结果供本片元所有灯使用。直接光各项 SHALL 乘一次入射余弦并线性相加，AO 不衰减直接光或自发光。直接光与线性自发光 SHALL 各乘一次同轮 `preExposure`。无灯时，非发光受光表面直接输出零光照，自发光仍按当帧曝光显示。

灯表 SHALL 保留可交付源灯位的精度，使分箱及着色使用相同的有限灯位置。灯位无法编码时 SHALL 交付灯表拒绝原因，并保有该 View 仍可读取的已接受输出。

#### Scenario: Accumulate direct light and emission at the current exposure

- **WHEN** 固定可见表面和相机几何，先分别测量方向及局部灯，再同时启用并增加一档曝光补偿，最后关闭所有灯
- **THEN** 直接光符合各灯线性叠加，直接光和自发光在工作色可表示的范围内同时随 +1 EV 翻倍，关闭所有灯后罩内像素只保留预曝光自发光或零

#### Scenario: Preserve masked coverage in the two opaque pass arrangements

- **WHEN** 带有遮罩孔和临界 alpha 的受光表面分别使用合并颜色深度和前置深度组合，并从明确投影类型的相机观察
- **THEN** 两种组合得到相同覆盖和反向深度，留下的受光片元使用符合该投影的观察向量、同一表面过滤和直接光响应

#### Scenario: Preserve the finite range cutoff under a large rigid translation

- **WHEN** 表面、相机和有限点光共同平移，灯位编码或片元相对作差有足以跨过显式范围的余差
- **THEN** 正常 Froxel 格和完整列表对范围边界及外侧的该灯贡献均为零，范围内的有效灯仍可着色，覆盖和反向深度沿用共享光栅合同

### Requirement: Composite the declared sky over uncovered pixels

Physical Lighting SHALL 在有效图像矩形内，以该 View 的渲染朝向及投影查询有效天空资源。只启用天空时，存在有效相机且场景没有几何也 SHALL 交付天空视口。天空 SHALL 仅覆盖未被现有不透明及 MASK 绘制占据的位置，保留几何工作色、场景深度和矩形外底色。合成结果 SHALL 作为预曝光 HDR 版本交给现有显示消费者。

#### Scenario: Fill a mask hole and preserve a far-plane surface
- **WHEN** 显示具有非对称天空、MASK 孔洞和恰好写入 Reverse-Z 深度 0 的有限远平面几何的场景
- **THEN** 天空只出现在背景和未被几何占据的孔内，深度为 0 的有效几何仍保有自己的工作色，两种不透明 Pass 组合的覆盖、深度和画幅结果相符

### Requirement: Preserve opaque order and surface identity through indexed batches

Forward SHALL 按实际 Pipeline、完整纹理与采样器绑定、顶点及索引页、从近到远的深度和稳定源次序组织不透明 Draw。合批 SHALL 比较全部实际状态、活动资源的完整身份及范围、几何输入布局与页基准、索引格式及实例块。排序键相等、hash 碰撞和较大的材质或几何标识 SHALL 保持完整状态与数据的区别。兼容相邻项 SHALL 保持顺序，引用同一索引序列和基顶点时可合为一个实例命令。兼容且相邻的不同命令 SHALL 可组成固定数量的间接批次。容量边界 SHALL 按原序分段，或在准备阶段报告无法满足的限制。

每个实例 SHALL 在当前 View 的绑定数据范围内关联自身对象与有效材质行，保留变换、采样、alpha 覆盖、Unlit 和镜像/双面行为。索引区间、基顶点、首实例及实例数量 SHALL 对应所用的页与实例块。Depth 与 Color SHALL 消费同一有序表面序列及一致的 alpha 合同，覆盖和深度结果 SHALL 与同一序列逐项直接绘制一致。只有已就绪的实例及参数版本 SHALL 进入实际 Pass。

#### Scenario: Group equal texture bindings while preserving numeric overrides

- **WHEN** 多个相邻可见实例共用几何、同一采样绑定和兼容的完整图形状态，并持有不同对象变换和数值材质，后续相邻命令引用同页另一段几何
- **THEN** 同段几何用同一实例命令，两段命令可在一批消费。原生颜色与深度对应各实例的有效行和正确几何，结果与已知标记及同序直接绘制一致

#### Scenario: Keep distinct states at equal fast keys and wide material indices

- **WHEN** 有序工作集包含超过 256 个不同有效材质标识、相同紧凑排序值或 hash 的不同状态，及不同纹理视图、sampler、几何页或输入布局
- **THEN** 各实例选中完整身份对应的数据，只有实际状态兼容的相邻项合并，索引始终在所绑定范围内，边界分段后的展开顺序保持一致

#### Scenario: Preserve coverage and ordering with or without a depth pass

- **WHEN** 固定相机下有重叠、等深及 masked 表面，分别运行颜色写深度与深度预通过后只读着色，并包含只剩有效背景的裁剪 View
- **THEN** 两种配置按同一序列和覆盖合同得到匹配的颜色、深度和遮挡结果，裁剪 View 保留初始化背景且没有表面命令

#### Scenario: Preserve mip sampling with mixed material branches

- **WHEN** 同一实例命令混合共用几何与采样绑定的 OPAQUE/Unlit 和 MASK/Lit 表面，MASK 三角形内的 alpha 存在保留与丢弃区域
- **THEN** 材质分歧及丢弃边缘的 mip 选择、覆盖、深度和颜色均保持有定义，并与同序逐表面直接绘制的结果一致

### Requirement: Display a per-view directional cascade diagnostic

Forward SHALL 在正式 ViewOutput 链提供方向光级联诊断。主 View SHALL 由现有 Renderer 面板提交会话开关，离屏 View SHALL 使用其所属 View 的独立请求。有效诊断 SHALL 使用匹配于当前帧场景版本的已定义阴影层和查询数据，通过颜色显示级联及混合权重，通过明暗显示实际可见性，并沿线性诊断显示配置交付。关闭诊断 SHALL 恢复该 View 请求的显示模式。场景文档 SHALL 继续通过 v1 合同读写。

面板 SHALL 可区分当前请求、已接受诊断及不可用原因。阴影禁用或无有效分配时 SHALL 允许可用的普通 Forward 继续出图。未获接受的诊断候选 SHALL 沿现有视口失败退路处理。只有正常图实际消费并接受的诊断结果 SHALL 被标为本轮有效。

#### Scenario: Observe an accepted cascade diagnostic in the current viewport

- **WHEN** 有效 View 开启方向光级联诊断，场景存在遮挡物、可见接收区和跨越级联边界的覆盖，随后关闭诊断
- **THEN** 正常接受后的诊断颜色可追溯到所查级联和实际遮挡，过渡权重在带内变化。关闭后下一次接受的输出按当前请求模式显示。面板可分别核对两次已接受的输出

#### Scenario: Retain a usable viewport when the diagnostic is unavailable

- **WHEN** 当前 View 请求级联诊断，但关闭了阴影规划、未准入级联，或新的诊断候选未获接受
- **THEN** 可用的普通模式或上次有效 ViewOutput 通过原有路径显示，面板提供对应原因。当前完全接受的诊断仍可在设置和资源有效时发布

### Requirement: Display local shadow visibility for the selected light

Forward SHALL 通过正式 ViewOutput 交付当前 View 所选聚光或点光的线性阴影诊断。诊断 SHALL 使用当前接受场景对应的有效深度组和查询数据，以明暗显示实际可见性，点光另以颜色标识所查面，覆盖外用中性显示。主 View SHALL 可从现有 Renderer 面板提交选择及结束诊断，离屏 View SHALL 接受所属 View 的独立请求。结束诊断后 SHALL 按该 View 原请求的普通模式显示，方向光级联诊断 SHALL 保持可选。

面板 SHALL 区分当前所选灯、计划质量与预算原因，及最近一次正常接受的诊断和所属票据。当前无有效分配或诊断不可用时 SHALL 可按可用的普通模式出图。录制或提交失败时 SHALL 沿既有视口退路显示。仅当本轮正常图实际采样并完整接受诊断时，其结果 SHALL 被标为当前有效。普通受光模式 SHALL 通过该 View 已准备的不透明策略交付完整灯光贡献。

#### Scenario: Show accepted spot and point visibility in the viewport

- **WHEN** 用户从 Renderer 面板先选择一个有实际遮挡的聚光，再选择一个有跨面接收区的点光，最后结束诊断
- **THEN** 各次正常接受的视口颜色反映对应灯的遮挡及点光面，面板显示匹配的灯和接受状态，退出后恢复之前请求的普通画面

#### Scenario: Explain a budget rejection without losing the light or the viewport

- **WHEN** 一个 View 请求点光诊断，但在主方向光和聚光取得区域后剩余预算不足六层，随后调整阴影设置使其全组准入
- **THEN** 拒绝时面板显示当前灯的预算原因，普通受光输出仍包含该点光。若新诊断候选失败，上次接受画面及其票据仍可辨认。当前完整组实际获接受后才显示有效的六面查询

### Requirement: Consume shared shadow visibility in the current forward output

普通 Direct Lighting 与 Physical Lighting SHALL 在写预曝光线性 HDR 时通过同一直接光查询消费当前 View 的阴影可见性。级联、聚光和点光的线性诊断 SHALL 使用相同的覆盖、偏移和过滤查询，并沿用各自的颜色和显示合同。禁用阴影或无可用阴影分配时，普通受光输出 SHALL 使用完整直接光及中性可见性。非受光预览、Unlit、背景合成、自发光和环境贡献 SHALL 保留其各自输出合同。实际准备、录制或提交失败 SHALL 沿用现有失败退路与已接受输出合同。

有配对的接触输入时，Forward 与 Forward+ 的受光不透明反射 SHALL 按共享主方向光规则获得组合后的可见性。现有级联、聚光和点光诊断的数值 SHALL 来自各自的阴影图查询。

#### Scenario: Observe a shadow in ordinary HDR and its matching diagnostic

- **WHEN** 接触阴影关闭时，以相同场景、相机和曝光读取阴影关闭及开启的受光 HDR，并从同一 View 请求遮挡灯的诊断
- **THEN** 两种受光模式的变化可由该灯的可见性和原直接贡献解释。稳定无遮挡样点、Unlit 和同输入的环境及自发光贡献保持。诊断明暗与受光使用的同一过滤选择及可见性相符。

#### Scenario: Keep a cascade diagnostic tied to its shadow map

- **WHEN** 屏幕接触命中已改变普通受光颜色，随后在同一 View 上开启级联诊断并分别比较接触档位
- **THEN** 诊断的级联、过渡权重和明暗只对应其配对阴影图，图中只有诊断实际使用的阴影生产与查询。恢复正常受光后，按当轮实际接触输入着色。

### Requirement: Render opaque geometry with the prepared light candidate strategy

同一静态场景子图 SHALL 用同一表面准备、有序绘制、覆盖合同和反向深度交付两条不透明策略。Forward 的受光颜色 SHALL 消费完整可见灯集合。Forward+ 的 Direct Lighting 和 Physical Lighting SHALL 以参与逐灯求值的同一表面位置取得稳定投影下的像素坐标和米制正向视深，查询本 View 的 Froxel。正常格 SHALL 消费方向灯、有限候选及无范围局部灯。溢出、查询无有效格或无法保守定位表面时 SHALL 使用完整灯列表。两策略 SHALL 共用材质采样、核心 BRDF、逐灯阴影、环境光、预曝光和自发光。天空、诊断及后处理 SHALL 继续消费相同语义的颜色与深度输出。

#### Scenario: Render both strategies through the supported working and display outputs

- **WHEN** 以同一冻结场景、相机、曝光和已支持画质分别渲染 Forward 和 Forward+，可见项包含受光、MASK 和 Unlit 表面，并有有效的阴影和环境光
- **THEN** 实际颜色 Pass 使用各自的候选策略。可见覆盖、反向深度、HDR 贡献及天空和显示语义匹配，同一 AA 设置在两次渲染中被真实消费

#### Scenario: Use the correct cell in the render rectangle and keep the full-list fallback

- **WHEN** 有留边的有效渲染矩形内存在处在不同 X/Y 格及视深层的受光片元，同一帧同时有正常格和被预算压成 overflow 的格
- **THEN** 正常格按自己的栅格位置和正向视深取得候选，overflow 和网格外的有效片元保留完整局部灯贡献。使用透视无限渲染远面或零近平面正交时，查询仍遵守相应的稳定有限分箱合同

#### Scenario: Preserve a finite light contribution under a large rigid translation

- **WHEN** 相机、受光表面和有范围的局部灯一起平移，光栅深度的舍入足以越过 Froxel 内部层边界
- **THEN** 对实际覆盖的表面，Forward+ 保留在其照明位置有贡献的灯。相同输入的两策略交付一致的覆盖、反向深度及 HDR

#### Scenario: Evaluate the whole list when the projected arithmetic error crosses a cell boundary

- **WHEN** 同一受光表面的眼点可准确编码，片元高低位作差的舍入范围仍跨越 Froxel 边界
- **THEN** Forward+ 使用完整可见灯列表，交付与同位置的 Forward 一致的覆盖、反向深度和 HDR。误差范围可归于单一有效正常格时继续使用该格候选

### Requirement: Consume the live froxel upload of the same view

Forward+ 的不透明受光颜色 Pass SHALL 读取本 View 同轮图上传写出的完整参数及三个结构化块，并使用同轮完整灯表和对应的阴影引用。图 SHALL 有精确的写版本、读用途和读范围。只有存活的 Froxel 消费者 SHALL 驱动该组原生上传。全灯颜色、表面准备、阴影生产、单灯诊断及后处理 SHALL 有各自实际使用的绑定。仅有不受光表面或背景时 SHALL 能由共享阶段交付颜色及所需深度。失败的图 SHALL 按真实提交保存已发工作所引用的资源和上传区段。

准备被拒或未选入图的 View SHALL 在仍可追加的上传批次中撤回其独占写入及额度。对仍有需求的候选 SHALL 保留可共享的生产者，失去所有候选消费者时 SHALL 归还其上传额度。后继需要未接受的资源时 SHALL 能重新建立对应生产者。

#### Scenario: Use separate view inputs and remove uploads with their consumer

- **WHEN** 主视图和离屏视图读取同次冻结场景，只有一路存在存活的 Forward+ 受光颜色 Pass，随后取消该 Pass 的最后一个实际输出消费者
- **THEN** 第一轮只有对应 View 的四个块参与原生上传与颜色绑定，每块由唯一生产者写出。取消消费后这组上传失去活性，另一路和仍被实际消费者读取的共享资源维持自己的访问合同

#### Scenario: Release unconsumed geometry within a shared upload budget

- **WHEN** 同一冷帧中的第二路 View 在登记仅自己需要的几何后被拒，另一 View 仍需共享几何和自己的 Froxel 数据
- **THEN** 只剩该 View 可用的生产者及其额度，未被它消费的上传不阻塞后续准入。被拒 View 用合法输入恢复时，所需但尚未接受的几何重新取得生产版本

#### Scenario: Protect the primary view's fixed upload demand during peer admission

- **WHEN** 同一帧的主 View 可独立交付，随后规划的离屏 View 可生成网格及绘制输入，但连同它的固定 Froxel 写入无法满足批次上限
- **THEN** 主 View 的固定需求已经纳入准入，离屏 View 的超限不影响主 View 的输出。主 View 收尾使用同额的实际写入，共享上传仍只计一次

#### Scenario: Retry a viable offscreen view after the primary plan releases its upload demand

- **WHEN** 附加 View 在规划时因上传额度被拒，主 View 随后在收尾阶段因 Pending 或 Failed 归还先前的额度
- **THEN** Runtime 允许附加 View 使用同一工作集重试一次。可独立交付的附加 View SHALL 能提交自己的正常输出，共享生产者保持单次计费，原生补备遵守同帧额度

### Requirement: Deliver the active IOR and specular opaque profile across render paths

受支持的 lit OPAQUE 或 MASK 材质具有源 IOR/specular 扩展声明或对应的有效实例覆盖时 SHALL 启用 IOR/specular 基底。仅使用该扩展基底时 SHALL 选择 IOR/specular 受光角色。具有清漆声明或覆盖、生效的 sheen 或两者组合时 SHALL 在匹配的叠层角色内使用相同的 IOR/specular 响应。启用各向异性基底时 SHALL 在该各向异性颜色角色内使用相同的 IOR/specular Fresnel、漫反射预算与金属语义。缺省值和常量、纹理参与同一选定 profile，清除全部相关覆盖后按源声明解析。当轮有效材质、真实纹理代和实际受光 profile SHALL 与该 View 的 Draw、批次及已接受输出对应。既有材质预览按各自的基色、法线、材质通道或发射语义交付。

Forward SHALL 用全灯表求扩展颜色。Forward+ 与 Deferred 的 `ForwardExtension` SHALL 用现有 Froxel 候选及保守退路求同一响应，消费实际获准的阴影和环境。Deferred 的扩展表面 SHALL 先参与 `SurfaceAux`，获胜像素交付 D32、G1 的法线及过滤后粗糙度和 G3 的 `0x0004`，核心光照只接受 G3 位 0。扩展颜色 SHALL 复用相同覆盖与胜出次序，按最终 D32 等深读取并写入预曝光 HDR。早期深度与阴影沿用可见几何、双面和基色 alpha 规则。

独立表面及仅深度消费者的就绪范围 SHALL 依据实际读取的数据与角色确定。扩展色的准备等待、拒绝或资源超限 SHALL 沿 View 交付合同给出可定位状态，保留已有可读输出。待匹配的正常提交成功后 SHALL 反映该 View 实际使用的材质与 Shader 生产身份。

#### Scenario: Shade a real masked extension over a core surface
- **WHEN** 一个从标准 glTF 导入的 IOR/specular 前景使用有洞 MASK，遮挡核心材质，另外带有同类的较远表面或有限远面标样，从同一冻结输入请求三条路径的 Direct Lighting 以及 Physical Lighting
- **THEN** 每路的覆盖与 D32 配对。Deferred 中获胜的前向扩展显示 G3=4，孔内核心像素走核心照明。各路使用当前对应的扩展颜色角色，并在登记的取样与渲染精度内交付匹配的工作色

#### Scenario: Deliver the extension surface while its color role is unavailable
- **WHEN** View 请求独立表面，而当前 IOR/specular 颜色包缺失，随后请求需要该颜色的正常图，最后恢复合法包
- **THEN** 独立表面交付匹配的 G3 和深度，正常颜色请求给出具体缺项并保留已有可读结果，匹配资源就绪后由新一次正常提交交付扩展颜色

### Requirement: Deliver clearcoat across the supported opaque render paths

受支持的 lit OPAQUE/MASK 材质具有源清漆声明或对应有效实例覆盖时 SHALL 选择匹配的清漆受光角色，并使用其冻结的核心或 IOR/specular 基底。sheen 同时生效时 SHALL 选择同时交付两个波瓣的角色。强度、粗糙度、贴图和零强度响应 SHALL 由当前材质值确定。清除全部清漆覆盖后，清漆 SHALL 按源声明求值，路由由当时的有效材质和其它生效层共同确定。基色、法线、材质通道及自发光诊断 SHALL 沿各自的基底采样语义交付。

Forward SHALL 通过全灯表求清漆受光，Forward+ 及 Deferred 的 `ForwardExtension` SHALL 使用匹配的 Froxel 候选和保守退路求同一响应。Deferred SHALL 以现有四附件及 D32 交付表面，清漆的可见获胜像素在 SurfaceAux 交付 D32、基底 G1 法线与过滤粗糙度以及 G3 的 `0x0004`。其颜色 SHALL 使用同一冻结的覆盖和胜出次序并按最终深度等深合成。前置深度、阴影 caster、双面和 MASK SHALL 使用当前几何和基色 alpha 合同。

独立表面、仅深度和诊断 SHALL 按实际角色读取基底表面或覆盖资源。正常受光提交的清漆纹理、切线和 Shader 生产身份 SHALL 来自该 View 已准备的同一有效材质和 Shader 代。清漆颜色角色等待或被拒绝时 SHALL 报告对应原因并保留已有可读输出。

#### Scenario: Match the coated MASK surface and lighting across paths
- **WHEN** 真实导入的清漆 MASK 盖在核心表面上，固定可见几何中含 IOR/specular 基底的清漆与等深对照，并从同一输入请求三路径的 Direct Lighting 和 Physical Lighting
- **THEN** 三路的覆盖和 D32 匹配。Deferred 孔内保留核心资格，清漆胜出处交付基底 G1 与 G3=4，并在对应 Shader 身份和工作附件精度内交付匹配 HDR

#### Scenario: Deliver the independent surface while clearcoat color is unavailable
- **WHEN** 当前清漆色包或仅供清漆颜色的资源无法准备，View 先请求独立表面，再请求受光输出，之后提供兼容资源
- **THEN** 独立表面按可见覆盖交付配对的 G1、G3 和 D32。受光图报告清漆颜色的缺项并保留旧可读结果，恢复后以匹配的新正常票据交付实际清漆颜色

### Requirement: Deliver active sheen across the supported opaque render paths

受支持 lit OPAQUE/MASK 材质的有效 sheen 颜色因子非零时，颜色 SHALL 使用匹配的 sheen 受光角色，支持核心或 IOR/specular 基底及同时存在的清漆。有效因子为零时 SHALL 选择对应的基底或清漆响应，既有深度、阴影、表面诊断和实例数据按实际用途交付。

Forward SHALL 通过全灯表求色，Forward+ 与 Deferred ForwardExtension SHALL 通过匹配的 Froxel 候选和保守退路提供相同响应。Deferred SHALL 使用现有四附件和 D32，以相同覆盖及次序在 SurfaceAux 交付获胜者的基底 G1 与 G3=4，之后在匹配 D32 等深合成前向扩展色。几何、双面、MASK、深度和阴影 SHALL 共同沿现有基底覆盖合同。

仅需独立表面或深度的请求 SHALL 消费其实际资源。sheen 正常颜色若因资源不可用而等待或被拒绝，SHALL 提供具体原因并保留旧可读输出资格。接受的颜色与历史 SHALL 对应实际提交的材质、环境及 Shader 代。

#### Scenario: Deliver a masked sheen winner and its base surface across paths

- **WHEN** 真实 glTF 的 sheen MASK 遮挡核心表面，同一视图包含清漆组合、基底 IOR/specular 与等深对照，并以冻结输入分别请求三路径的 Direct 和 Physical Lighting
- **THEN** 配对的 D32 和阴影与实际覆盖相符。Deferred 孔内仍可用核心光照，扩展获胜处交付基底 G1 与 G3=4。三路径在已登记工作格式精度内交付匹配 HDR

#### Scenario: Accept only the outputs whose sheen resources are ready

- **WHEN** 一个 View 只需独立表面，另一次请求需 sheen 受光，但当时缺乏匹配色包或所需环境产物，随后该资源就绪
- **THEN** 独立表面交付对应的 G1、G3 和 D32。受光请求暂停或拒绝并给出原因，恢复后的新正常票据确认实际 sheen 材质、环境和 Shader 代

### Requirement: Deliver the active anisotropy profile on the three opaque paths

受支持 lit OPAQUE/MASK 的有效材质强度大于零时 SHALL 选择各向异性颜色角色，按实际参数采样切线方向和每纹素强度。显式零强度或继承零值 SHALL 使用对应的等向材质角色。相同模型的实例 SHALL 使用各自有效材质及框架。同一帧的 Forward 使用全灯，Forward+ 与 Deferred ForwardExtension 使用匹配的 Froxel 候选及保守退路，三者 SHALL 消费等价的直接光、环境和阴影输入。

Deferred SHALL 通过现有 SurfaceAux 交付获胜表面的基底 G1、G3=4 与 Reverse-Z D32，在相同覆盖及次序下以等深合成颜色。孔内核心像素保持 G3 位 0 的照明资格。Depth、shadow caster、表面预览及基底材质诊断 SHALL 继续按实际用途使用相同覆盖和几何。仅独立表面或深度的请求 SHALL 在颜色所需的方向图、额外切线输入或颜色角色未就绪时仍可取得自己的结果。

受光色必需的包、纹理或环境未就绪时，View SHALL 给出当前原因并保有可用旧结果。只有实际正常提交 SHALL 确认该目标的颜色身份和 Shader 代。仅含普通等向基底的工作集 SHALL 沿等向角色和资源需求准备。

#### Scenario: Match the visible anisotropic and base surfaces under the same light

- **WHEN** 从同一冻结输入请求三条路径的 Direct 和 Physical，使用可见的各向异性 MASK、孔内后方核心对照及等深标样
- **THEN** D32、阴影及可见次序一致，可见扩展处在 Deferred 取得基底 G1 和 G3=4，孔内核心仍能受光。工作色在已登记的格式精度内配对

#### Scenario: Deliver only independently ready surface and color outputs

- **WHEN** 一个需要各向异性颜色的 View 当时缺所需色包或颜色专用输入，另一次请求只需要基底表面，随后完整资源可用
- **THEN** 基底表面继续交付匹配的 G1/G3/D32，颜色请求报告可定位原因并保有旧可读输出。合法恢复由匹配的新正常票据确认

### Requirement: Deliver iridescence on the three opaque render paths

有效 lit OPAQUE/MASK 材质的因子及有效厚度存在非零薄膜贡献的可能时，SHALL 选择与其清漆配置相符的薄膜颜色角色。因子为零，或按当前厚度来源确定各片元厚度皆为零时，SHALL 选择对应的既有基底颜色角色。活动槽的具体纹素可在薄膜颜色角色中产生零效果片元。Forward SHALL 用全灯表，Forward+ 与 Deferred ForwardExtension SHALL 用同一冻结 View 的 Froxel 候选及有效退路，消费实际获准的直接光、阴影和环境。

Deferred SHALL 保留既有四附件、D32 和 G3 合同。获胜薄膜表面在 SurfaceAux 提供基底 G1、G3 的 `0x0004` 及配对 Reverse-Z D32。扩展色在最终 D32 上等深合成进预曝光 HDR。深度、阴影、SurfaceAux 和独立诊断 SHALL 各自只准备与读取实际覆盖或表面需要的输入，薄膜强度及厚度图仅由薄膜颜色使用。MASK 孔洞、等深次序、双面和早期深度沿用共享可见性合同。

#### Scenario: Match the visible film, depth and masked coverage on all three paths

- **WHEN** 同一冻结场景含活动薄膜及清漆联用、无膜对照、同深度竞争以及交叠核心表面与 MASK 孔洞，使用相同灯、阴影、环境、相机和样本数在三路径正常提交
- **THEN** 扩展表面覆盖、D32、阴影和工作色符合登记的同输入参考，Deferred 写出获胜的基底 G1 和 G3，孔洞交还后方表面，核心光照不会重复着色薄膜像素

#### Scenario: Deliver independent material coverage without film color resources

- **WHEN** 一个 OPAQUE 和一个 MASK 薄膜 Primitive 同时参与独立表面或阴影请求，薄膜颜色包未就绪或专用纹理超过颜色预算
- **THEN** 按可用的独立角色交付匹配表面及深度。OPAQUE 不为 alpha 读取基色图，MASK 仍使用真实覆盖数据。薄膜槽及只被它们使用的顶点数据不增加这些请求的上传、图读取或准备前置

### Requirement: Composite core alpha blend in one shared ordered stage

在单样本的正常场景颜色中，系统 SHALL 支持有效材质为核心 metallic-roughness 或标准 Unlit 的 BLEND。它们可使用各自适用的标准基色、纹理变换和发射输入。有效材质需要 IOR/specular、clearcoat、sheen、anisotropy 或 iridescence 着色家族时，该 BLEND 组合 SHALL 交付可定位的受限原因并保留实例的有效参数，按既有跳过合同处理。单独的表面与阴影诊断只消费其现有用途所需的 Draw。

每个 View SHALL 以变换后 Primitive 包围盒中心的稳定相机空间正向深度为依据，按远到近提交 BLEND Draw。同深时按实体下标、实体代和源 Primitive 槽升序。批次仅可包含排序后相邻且完整状态兼容的 Draw，批内命令及实例次序 SHALL 保留合成顺序。

Forward、Forward+ 和 Deferred SHALL 在该 View 的不透明颜色、所需辅助着色、天空及存在的 Refractive Draw 之后使用同一普通排序透明阶段。BLEND SHALL 加载上游工作色，以后段可见折射面参与之后的 D32 进行只读 Reverse-Z `GreaterOrEqual` 比较，无折射时使用最终不透明 D32。RGB 继续以预乘覆盖率的 `over` 合成。目的色的访问由附件加载与混合声明，深度和目的几何覆盖 alpha 保留原值。正常颜色链 SHALL 以该 View 实际合成的颜色版本作为后处理输入。

在受光模式下，核心 BLEND SHALL 消费同一冻结 View 的完整可见灯集及该模式需要的阴影和环境输入，沿用共享表面、BRDF、间接光与预曝光自发光。阴影接收沿用现有不透明与 MASK caster 的可见性，BLEND Draw 只产生颜色。Unlit 及其他材质颜色预览使用各自既有的颜色求值，随后按相同覆盖及顺序合成。

#### Scenario: Composite the same visible layers across the three opaque paths

- **WHEN** 同一单样本场景的两层透明色跨越不透明接收面、MASK 孔及天空，另有一层在不透明深度之后，三种路径分别正常接受同一视角及曝光
- **THEN** 透明重叠处按实际背景与从远到近的 `over` 得到透明后合成 HDR，深度之后的片元不改变像素。目的覆盖 alpha、D32 和不透明表面仍来自各自匹配的上游版本，有效矩形外维持原底色

#### Scenario: Preserve an order that conflicts with state grouping

- **WHEN** 同一 View 中远近两项具有兼容绑定，中间隔着不同状态的透明项，且另有相同深度的重叠实例
- **THEN** 隔开的两项保留中间项的合成位置，同深结果遵循稳定身份。在相机使深度次序交叉后，实际颜色与命令顺序随该 View 的新排序变化，合并其它相邻兼容项时仍保持原顺序

#### Scenario: Shade transparent receivers in the current working domain

- **WHEN** 核心 BLEND 的镜像双面实例接收有限局部光、来自 MASK caster 的阴影和非单位曝光下的环境光与自发光，另有 Unlit BLEND 对照
- **THEN** 分别切去灯、阴影或环境所得差值体现对应的共享受光响应，发射的可见贡献应用一次预曝光及一次覆盖率。Unlit 只使用其基色响应和覆盖，BLEND 实例无额外影图深度

### Requirement: Supply a pre-exposed background for screen-space refraction

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 共用一个背景生产边界。输入 SHALL 是本 View 完成不透明着色、所需 ForwardExtension 和已启用天空后的工作色版本，早于任何折射、排序 Alpha Blend、高度雾、显示映射和编辑叠加。几何覆盖、MASK 孔、有限远平面及无天空时的初始化底色 SHALL 沿用实际不透明和天空合成语义。仅天空可见时，背景 SHALL 以该次天空工作色建立同样的采样链。

背景 SHALL 使用独立的二维、单样本 RGBA16F 存储。mip 0 SHALL 一对一复制当帧渲染有效矩形内的工作色。背景图像的左上角对应源矩形的左上角，查询坐标 SHALL 由同次渲染矩形映射到背景 UV，滤波范围止于其边缘。可取样链 SHALL 从该矩形尺寸逐轴向下取整减半且每轴至少为 1，至 1×1 为止。各级 SHALL 以同一线性 Rec.709/D65 工作域逐级过滤，RGB 沿用生产该工作色的当轮曝光和超白值范围。背景 RGB 供辐亮度查询，几何覆盖 alpha 与配对 D32 仍由上游表面和场景色合同确定。

消费背景的 Pass SHALL 声明自己实际采样的该图版本及 mip 范围。可变 LOD 的声明范围 SHALL 覆盖其滤波可能读取的各级，包括相邻级。透明后段写入的场景工作色和该背景 SHALL 使用不同存储，正常颜色链继续使用实际的透明后合成工作色作为后处理输入。

#### Scenario: Capture the same opaque and sky composition across paths
- **WHEN** 以同一相机和曝光分别运行三条路径。一个静态场景同时包含核心受光面、辅助扩展或 Unlit、MASK 孔、背景天空及颜色可辨的 BLEND
- **THEN** 背景 mip 0 在对应区域取到透明前的核心色、辅助着色及孔中的天空。远平面上的有效几何保有自己的颜色，天空省略时未覆盖区域保有初始化底色，仅天空可见时依其工作色正确取样。具有 BLEND 覆盖的采样处背景与最终 HDR 可区分，各路径的最终 D32 和覆盖沿用上游合同

#### Scenario: Read ordered mip levels of an offset image rectangle
- **WHEN** 某 View 在不同大小的渲染和显示画布上使用非零偏移的奇数尺寸有效渲染矩形，矩形、留边及各取样位置有可辨颜色，存活 Pass 采样基础级和后续级
- **THEN** 背景各级的宽高来自渲染有效矩形。基础级的边缘和不对称图样与源矩形逐像素对应，采样可辨认所选级的过滤值且留边颜色无贡献。生产依赖建立在声明的有效版本上

#### Scenario: Deliver a single level for a one-pixel image
- **WHEN** 有效渲染矩形为 1×1 且存在采样消费者
- **THEN** 仅 mip 0 有效，基础复制和对应读取可执行，图不提交空的 mip 写入范围

#### Scenario: Follow current exposure through the sampled radiance chain
- **WHEN** 同一冻结场景只增加一档 View 曝光补偿，分别采样基础级和含已知环境或发射贡献的下级，所选值均在可表示范围内
- **THEN** 受曝光控制的背景贡献随本帧的工作色翻倍，包含可表示的超白值。背景版本和采样结果可追溯到生产它的视图及曝光，按各自合同显示和混合

### Requirement: Composite the thin refraction stage from the current transparent-free inputs

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在不透明、适用的 ForwardExtension 和已声明天空之后，以同一颜色及覆盖合同绘制支持的活动 Refractive Draw。背景 SHALL 由上述已完成版本生成，读取范围包含三线性取样可达的 mip。工作色作为不同存储的加载附件，后处理从本轮实际的透明后合成工作色取得输入。

无体积的平均出射方向沿视线延续。背景中心 SHALL 在生产该颜色的有效渲染矩形中定位，映射沿本帧栅格方向及偏移。一级纹理或 IOR=1 使用 mip 0，通常 IOR 下粗糙度增大应使该背景过滤加宽，LOD SHALL 受实际 mip 范围约束。中心越界使用环境退路，粗糙 footprint 跨边缘时按有效范围分配环境贡献。单层屏幕近似的可见内容以冻结背景为限。

Refractive Draw SHALL 使用从最终不透明 D32 初始化的独立后段深度。通过 Reverse-Z `GreaterOrEqual` 且覆盖有效的 OPAQUE 或 MASK 片元写该深度，以及自身 HDR 和几何覆盖 1。用稳定位次决定同深覆盖，MASK 孔保留上游。后段普通 BLEND 使用该深度，以三路共享的原预乘及排序合同合成。没有 Refractive Draw 时，后段直接沿上游深度。独立不透明表面及原始深度按各自合同读取。

#### Scenario: Preserve both depth roles in matched three-path composition

- **WHEN** 三个已接受的 View 策略使用相同冻结输入，场景有背景核心及辅助表面、前景遮挡物、重叠和 MASK 薄壁、位于折射面前后的普通 BLEND
- **THEN** 可见透射片元读取同一透明前 HDR，最近的合格折射面写后段深度及覆盖，MASK 孔仍能看到其上游颜色及合格的后层。普通 BLEND 在后段深度前或孔处按既有顺序合成。独立读回仍取得上游 D32/G1/G3，矩形外留边保持原值

#### Scenario: Filter the declared mips using the render rectangle

- **WHEN** 原生 Refractive Draw 在带偏移的奇数栅格使用不同粗糙度和有效 IOR，背景各级有可辨值，另有位于边缘、有饱和留边的图案和 1×1 对照
- **THEN** 在同一屏幕点按实际 mip 区间表现对应过滤，边缘不足部分符合环境退路，留边颜色没有进入辐亮度。1×1 只采样基础级，取样与工作色写入的图资源彼此独立

### Requirement: Composite volume from the same frozen refraction inputs

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在共享 Refractive 阶段支持具有活动体积或薄壁的 Draw。体积查询 SHALL 将当前估计出口投影到透明前背景的有效矩形，使用同帧相机及逻辑栅格约定。正光程的有效中心 SHALL 从同一透明前版本读取匹配像素的 Reverse-Z 深度。该像素覆盖实际接近镜头且超过投影比较容差时，屏幕样本 SHALL 退至环境。越界、超出有效投影深度及不可投影时 SHALL 采用同一退路。远平面和天空不因值为零被当成失效，零位移沿薄壁的同点采样。有效背景读取及其粗糙 footprint SHALL 沿实际背景 mip、矩形和边缘权重。

投影与光程影响透射颜色。后段深度 SHALL 仍由通过覆盖和 Reverse-Z 测试的光栅片元写入，按几何覆盖 1 输出。混合薄壁和体积 Draw 时 SHALL 使用共享稳定次序及同一份独立的后段 D32，保留上游深度和表面供各自读者。普通 Alpha Blend 继续消费后段遮挡。透明前背景及深度的取样与当前工作色、后段深度的写入 SHALL 使用各自资源版本。

RGB 阶段 SHALL 让各波段分别遵循上述投影、D32、LOD 和边缘口径。每个活动波段最多各查询一次透明前 D32、背景 mip 和照明环境。Single IOR 中这些查询仍各最多一次。三路使用同一共享合成阶段及一份当前 View 透明前 HDR mip 链和 D32，所有波段的真实可取样范围 SHALL 包含在该 Pass 的图访问中。输出的 D32、覆盖与普通混合遮挡仍由实际光栅片元决定。

#### Scenario: Reproject a volume exit with an offset render rectangle

- **WHEN** 倾斜体积的出口移动至有辨别图案的偏移栅格，出口投影分别落在可用像素、近处前景、有效边缘和投影范围外
- **THEN** 有效中心取得对应背景而非入口像素，前景及域外中心交给照明环境，边缘过滤按有效范围过渡。未渲染的留边不会进入透射

#### Scenario: Sample the background at the reverse depth far boundary

- **WHEN** 同一正交出口位于有限远平面的内侧、平面上或在数值容差外的外侧，投影中心在矩形内，透明前深度为清除值
- **THEN** 内侧与平面上的出口保留背景，外侧出口走环境。深度范围比较计及投影舍入，近处前景继续阻挡有效域内的出口

#### Scenario: Preserve the matched coverage and depth of mixed refraction

- **WHEN** 三条路径使用匹配输入，同时包含薄壁和镜像体积、重叠和同深、MASK 孔、上下游不透明与排序 BLEND，透明前表面与后段分别读回
- **THEN** 三路按同一实际片元深度与稳定次序决定胜出，透明前 D32/G1/G3 各依自身定义，后段 D32 写几何位置，孔和 BLEND 遮挡服从既有合同。配对 HDR 内的受光差值符合实际体积或薄壁配方

#### Scenario: Observe matching dispersion on all three paths with the same coverage

- **WHEN** 同一非对称强边缘及有限体积材质分别在三路正常单样本 Physical Lighting 以 RGB 和 Single IOR 渲染，固定相机、曝光、布局、环境及灯。场景保有 MASK 孔及合格的后段混合表面
- **THEN** 各路在相同档位的稳定 HDR 样点与实际覆盖、前后 D32 相符。RGB 分离的通道位置符合独立模型，Single IOR 使用中心路径。切换档位的变化限于实际透射贡献，图资源仍按透明前读取和后段写入身份交付

### Requirement: Deliver the shared scene composite and its representative reverse depth

正常单样本场景颜色 SHALL 在 Forward、Forward+ 和 Deferred 的不透明着色及适用的 ForwardExtension 之后，接续同一天空、按需背景、Refractive 和排序 Alpha Blend。合成输出 SHALL 交付透明后、雾前的线性 RGBA16F 与配对的代表性单样本 Reverse-Z D32。颜色及深度使用该 View 的同一实际渲染栅格、有效矩形和相机。Physical Lighting 的 HDR SHALL 保留同轮预曝光的 linear Rec.709/D65 及可表示的超白。

代表性深度 SHALL 使用普通 BLEND 遮挡所依据的版本。有 Refractive 绘制时，该版本 SHALL 从最终不透明 D32 初始化，按既有 Reverse-Z 比较和 OPAQUE/MASK 覆盖接收最近的折射表面。无 Refractive 绘制时，代表性深度 SHALL 直接使用最终不透明 D32。代表性深度描述已覆盖表面的光栅位置。折射出口、背景取样和 BRDF/BTDF 只决定对应的颜色贡献。普通 BLEND SHALL 以只读深度依稳定视深次序合成预乘 RGB，保留目的覆盖 alpha 和深度。天空、留边及 MASK 孔服从各自的上游覆盖合同，有限远平面与空背景的同值深度 SHALL 可按有效范围和几何覆盖区分。

背景消费者 SHALL 读取本轮不透明、扩展和天空之后的透明前颜色副本及实际需要的 mip。Refractive 与 BLEND 的目的色 SHALL 通过附件加载取得，Refractive 的背景取样使用独立存储。体积的屏幕深度采样 SHALL 读取透明前 D32，折射光栅写入独立的后段 D32。独立表面与类型化表面预览 SHALL 继续取得其对应的透明前表面版本。合成色 SHALL 取自本轮实际最后的透明合成生产者，缺少相应阶段时沿用最近的已定义上游颜色。启用高度雾时 SHALL 读取此合成对，产生独立的时域前颜色版本并传递同版深度和覆盖；折射背景和 `ReflectionHdr` 继续取各自的透明前输入。

供时域阶段消费的合成输入 SHALL 标明实际代表性深度来自不透明版本还是折射后的版本。几何有效性 SHALL 随同一像素的覆盖及有效矩形判定。对只有天空、留边或空孔的像素，深度不提供有效表面位置。存在活跃折射或 BLEND 生产时，有效的 TAA 计划 SHALL 取得与代表性深度同栅格的逐像素透明失效标记。可见折射片元和实际贡献非零覆盖的 BLEND 片元 SHALL 标记其通过覆盖和深度测试的位置。多次贡献 SHALL 保留其标记，几何覆盖、混合和 D32 的原合同同时成立。无透明生产 SHALL 提供无透明贡献的语义，缺少对应像素标记的透明计划 SHALL 表达图级未知。时域专用资源 SHALL 由实际读者的需求准入。

#### Scenario: Match the two depth roles and the actual color across three paths

- **WHEN** 三条路径以同一冻结的单样本 Physical Lighting 输入正常提交，混合场景含核心、辅助表面和天空、与 MASK 孔交叠的薄壁及活动体积、处在折射面前后的普通 BLEND，并有留边和有限远面标样
- **THEN** 三路背景取自同轮透明前标样。折射赢得覆盖处的代表性 D32 等于其光栅深度，MASK 孔内可见通过测试的后层或不透明背景。BLEND 只改变通过深度测试的 RGB，透明前 D32、表面预览和留边各按原生产者可读。覆盖及胜出身份匹配，稳定 HDR 在登记容差内符合独立的分层参考

#### Scenario: Update sorted overlap from the current camera

- **WHEN** 相机移动使颜色可区分的相交 BLEND Primitive 的中心视深次序交换，固定视角还有同深标样，随后各策略以相同的新相机正常提交
- **THEN** 重叠像素按本 View 当轮远到近次序和同深稳定身份进行 `over`，批次保持该顺序。没有 Refractive Draw 的配置以最终不透明 D32 作为代表性深度，仅含 BLEND 和背景的像素保持其原覆盖和深度

#### Scenario: Rebuild the current background with the current exposure

- **WHEN** 同一混合场景先改变参与屏幕折射的可辨背景，再于固定几何和布局下增加一档曝光补偿。用于倍率比较的辐亮度样点为受曝光控制且在工作格式可表示范围内
- **THEN** 新背景基础级、过滤结果和对应透射贡献采用本次背景。曝光对照样点符合一次预曝光的两倍关系，工作色覆盖和两种 D32 保持匹配。同一像素的折射背景可与后段 BLEND 后的最终 HDR 区分

#### Scenario: Identify the transparent uncertainty of the representative depth

- **WHEN** 普通色在同一渲染栅格含可见折射、不透明表面上的普通 BLEND、空 MASK 孔及有覆盖的远面零深度，且该图没有像素级透明标记的消费者，随后用无透明 Draw 的正常计划提交
- **THEN** 第一笔交付可辨别的折射后代表性深度、原有覆盖和同次曝光。BLEND 样点的 D32 表示其遮挡表面，透明重投影可靠性未知。远面覆盖与空孔可辨。后一笔直接使用最终不透明 D32 并报告无透明贡献。两笔均随实际普通颜色生产确认各自身份。

#### Scenario: Apply fog once to the actual transparent composite

- **WHEN** 单样本正常 Physical Lighting 在同一 View 输出颜色可区分的薄折射面、具有 MASK 孔的几何、压在背景或折射面前的 BLEND，以及无覆盖背景，且有效高度雾与 SSR 都有实际消费
- **THEN** 雾使用最终透明后 RGB 与实际代表性 D32；折射位置按入射表面距离取样，BLEND 保持所依附的代表性深度或背景雾程。雾后颜色可追溯到该合成对，覆盖、D32 及透明标记或图级解释沿同一输入传递。折射背景和配对反射历史仍取透明前颜色及各自深度。

#### Scenario: Mark only covered transparent samples of an admitted temporal view

- **WHEN** 可见折射和排序 BLEND 在一个 TAA View 交叠，另有被深度遮挡的 BLEND、零覆盖 BLEND、MASK 孔及未被透明触及的表面，同轮另一 View 没有 TAA 读者
- **THEN** 只有通过覆盖及遮挡测试且参与本次透明合成的位置被标记，重叠标记保留。两路的配对几何覆盖、代表性 D32 与排序混合符合各自生产者。另一 View 无 TAA 专用标记资源。
