# editor-viewport-output Specification

## Purpose

规定编辑器主视口如何在会话中保持逻辑身份、按本帧布局选择离屏颜色版本，以及场景输出未就绪时如何呈现可诊断的编辑器画面。

## Requirements

### Requirement: Resolve a stable viewport token to the current output version

编辑器的主视口 SHALL 在其生命周期内保持稳定的 `ViewId` 和逻辑 `UiTextureId`。视口纹理注册 SHALL 关联 View 身份及显示色角色，当前帧的采样绑定 SHALL 解析到该 View 的有效输出代。测试图与 Forward 预览 SHALL 通过同一显示色角色和稳定 token 提供，输出代携带本帧内容种类和预览模式。视口布局变化及重新显示 SHALL 沿用逻辑身份。已发工作使用的旧纹理和绑定 SHALL 保留至相应完成或受控收拢。

正常帧 SHALL 使用匹配当前请求的输出。当前正常场景若交付可用编辑叠加，同一 token SHALL 采样基于当前物理输出的本图编辑合成色。若无匹配叠加，正常视口 SHALL 显示可交付的场景色。所需叠加生产暂不可用时，界面 SHALL 提供当前原因。诊断测试图、占位和安全 UI 的旧色 SHALL 按各自合同显示，只使用自身的图像内容及状态说明。

独立安全 UI 图 SHALL 显式选择同一 View/角色上次成功接受、内容未被覆写且状态可验证的输出; 该只读旧输出可以按当前面板矩形显示, 即使尺寸或请求代不同, 但 SHALL 标识为上次有效输出。该选择不允许过期 token、其它 View 或未接受候选冒充旧输出。安全图 SHALL 为其重新建立本图采样绑定, 长期状态不保存旧 GraphId。无符合条件的旧输出时 SHALL 使用带原因的占位。

#### Scenario: Resolve the same viewport token after a resize
- **WHEN** 视口由一个有效尺寸变为另一个有效尺寸, 旧代仍被先前的提交采样
- **THEN** 已准备的新正常帧用同一 token 解析新尺寸对应的输出代, 旧提交继续持有原纹理和绑定, 真实完成后原代可退休

#### Scenario: Resolve an expired or missing viewport binding
- **WHEN** UI 引用已失效的会话或 View 身份, 或正常帧没有与请求匹配的可用输出且未选择独立安全 UI 图
- **THEN** 视口呈现可辨认且带原因的占位, 过期的 token 和输出代不能解析到其它 View 或被复用的纹理

#### Scenario: Show a retained output after a resized candidate fails
- **WHEN** 新尺寸或比例的主图失败, 安全图选择同一 View 已接受的旧尺寸输出, 且旧输出仍被此前提交引用
- **THEN** 当前面板只读显示旧像素并明确标注恢复状态, 两次提交均保有各自依赖, 新候选没有覆写旧输出, 正常帧恢复后才可按当前请求发布新代

#### Scenario: Use the same viewport token for the first accepted scene preview
- **WHEN** 空文档的测试图已获接受，随后当前文档为同一主 View 提供可绘静态场景
- **THEN** 首次接受的 Forward 预览通过原 token 显示，标识与本次像素的实际模式一致，旧测试图保持自身输出代和接受记录

#### Scenario: Use clean retained color before a new overlay can be accepted

- **WHEN** 已有带叠加的正常显示，随后尺寸或相机改变且安全 UI 只能显示旧色，最后当前请求的正常图获接受
- **THEN** 稳定 token 在安全图绑定只读的旧物理颜色及恢复标签，当前手柄无命中资格。恢复正常后，叠加只使用该次当前图的颜色、深度、布局及选择

### Requirement: Apply viewport extent at a frame boundary

Editor SHALL 从面板内容矩形和当前实际 framebuffer 对逻辑窗口的各轴比例取得未取整的物理像素范围。正常场景的显示画布 SHALL 对该范围向下取整，渲染栅格 SHALL 对原范围乘当前请求比例后各轴向下取整，并检查有效范围和算术。无场景的诊断测试图仍 SHALL 使用按渲染比例换算的像素范围。窗口 PresentColor SHALL 按实际 framebuffer 像素独立准备。布局及相关资源请求 SHALL 在录制前确定，录制期间到达的变化只供后续帧消费。零面积或隐藏视口 SHALL 不发起新的离屏输出分配。

合成 SHALL 使用该输出携带的布局和有效图像矩形，正常场景使用显示画布的矩形，无场景诊断图使用自身的矩形。图像输入 SHALL 以当前封存布局从逻辑窗口坐标转换到已接受输出的画布，再从该有效矩形取得左上 UV。该映射直接使用已换算的画布尺寸，留边或失效布局返回无有效图像位置。导航命中 SHALL 使用与当前 Scene、相机、预览和 AA 请求以及布局相符的正常已接受图像，安全回退、未获接受的候选、占位和被剪掉的区域 SHALL 没有输入命中资格。画布的可见性和帧边界像素请求保持独立于导航捕获。

#### Scenario: Resize the window and viewport independently
- **WHEN** 连续改变窗口像素尺寸、视口停靠布局或 framebuffer 比例
- **THEN** 新帧的窗口目标匹配最新有效窗口像素范围，正常场景的输出画布与渲染栅格分别对应当帧两个像素请求，诊断测试图使用其按比例换算的范围，内容缩放只计算一次，单独改变布局不重建窗口目标

#### Scenario: Hide and reopen a viewport
- **WHEN** 面板隐藏或内容面积变为零，随后恢复可绘制面积
- **THEN** 空闲期间其余编辑器界面仍可合成，没有为该视口分配替代纹理，恢复时按当前内容矩形解析同一逻辑 View 和 token

#### Scenario: Scale diagnostic pixels independently of window pixels
- **WHEN** 本帧内容矩形有效，View 的渲染比例在准备前改变
- **THEN** 离屏请求使用新比例和各轴实际 framebuffer 比例，窗口目标仍由窗口像素决定，逻辑输入经当帧布局和有效图像矩形映射

#### Scenario: Map a point inside a letterboxed view exactly once
- **WHEN** 当前有效图像有固定比例留边，实际 framebuffer/client 比例和内容缩放不同，render scale 小于 1
- **THEN** 同一可见逻辑点按当前画布和半开的有效图像矩形得到预期 UV，留边、被裁剪区域和右下边界返回无命中

#### Scenario: Wait for a current image after layout or camera changes
- **WHEN** 用户改变大小、切换场景相机或隐藏后重开，安全 UI 或等待状态可能保留旧有效颜色
- **THEN** 旧色可按自身回退合同显示，不能启动新捕获或提供本次有效图像映射；正常图实际采样并接受匹配结果后，同一 View 和 token 可以继续使用

#### Scenario: Keep display pixels at panel resolution when render scale changes

- **WHEN** 正常视口的面板内容折算为 321.8×241.25 物理像素且窗口布局固定，渲染比例从 1 改为 0.75
- **THEN** 输出画布仍为 321×241，渲染栅格变为 241×180；图像命中使用当前已接受的显示矩形，窗口目标继续由实际 framebuffer 决定

### Requirement: Present a diagnostic editor without advancing scene history

当渲染结果为 `NoSceneOutputs` 时，Runtime SHALL 仍能通过清屏和基础 UI 合成呈现窗口。视口 SHALL 明确显示无场景或场景准备状态，诊断测试图 SHALL 有独立的可见标识。测试图不可用时 SHALL 显示带原因的占位。该路径 SHALL 保持 View 的已渲染相机、曝光和颜色/深度历史状态。

正常帧的诊断测试图 SHALL 在匹配的有效图像矩形内呈现内容，并令留边显示为背景。相机或图像区域准备被拒绝时 SHALL 通过可见的 View 状态或占位提供原因，其他可用 UI 继续运行。

#### Scenario: Present a labeled test viewport with no scene
- **WHEN** 没有可渲染场景且基础 UI 与本帧测试输出都可用
- **THEN** 窗口显示 Docking 界面与标识明确的测试图，成功接受和呈现此帧也不会提交场景 View 历史

#### Scenario: Keep the editor visible while viewport output is pending
- **WHEN** 场景尚无有效输出，本帧也未能准备匹配的诊断纹理，且基础 UI 可正常录制
- **THEN** 有效的窗口帧仍包含清除的底色、可用的面板和说明状态的视口占位，View 历史保持原值

#### Scenario: Show diagnostic content only within a fixed camera image
- **WHEN** 固定比例的 Camera 已准备且当前面板比例不同，本帧合成采样该 View 的诊断纹理
- **THEN** 图案仅覆盖有效图像区域，留边为背景，诊断标识可见，场景相机和颜色／深度历史保持原值

### Requirement: Confirm effective viewport settings from accepted output

View SHALL 分别公开最新合法请求比例、最后接受的有效比例及其输出像素范围。首次确认前有效值 SHALL 显示为尚未确认。待确认的请求缺少可用布局、槽或暂时可用的上传容量时 SHALL 报告 Pending 及原因。请求尺寸超出设备能力、有效像素范围或单目标预算时 SHALL 报告具体拒绝原因。两种结果均保留最后接受的有效状态。只有匹配当前请求的测试图或 正常场景预览实际用于完整正常图合成且该提交被接受后，View 才可发布其有效比例和尺寸。窗口交换结果 SHALL 与该确认独立。正常帧无匹配颜色时 SHALL 沿现有诊断占位合同呈现。

正常候选 SHALL 匹配其所需的输出像素范围和有效图像矩形。正常场景预览还 SHALL 匹配当前 Scene 内容、相机、预览模式、AA 请求以及渲染和显示布局，以该次实际渲染的快照和显示矩形提供图像映射。就绪的请求策略或仍有效的原策略 SHALL 以其实际正常输出确认这些值。原策略正常交付期间，最新路径请求 SHALL 继续显示自己的准备状态。View Settings SHALL 分别显示合法的 AA 请求和最后一次被接受场景实际使用的 AA、显示 profile、渲染尺寸和输出尺寸；首次场景确认前这些有效值 SHALL 标为尚未确认。Physical Lighting SHALL 消费实际就绪的 None、FXAA 或 TAA。诊断模式 SHALL 确认实际使用的 None，说明该模式下已请求的 AA 无法应用，并保留请求。TAA 计划 SHALL 用稳定图像坐标和对应的接受相机提供图像映射。读取当前场景深度的消费者 SHALL 显式映射到该次采样矩形及 jitter。诊断测试图只确认自身比例和有效布局。相机或请求变化时 SHALL 等待匹配候选被采纳，准备失败或等待期间保有最后接受的输出及其矩形。

安全 UI 图读取旧输出或显示占位 SHALL 不确认当前请求, 即使旧输出的尺寸碰巧相同。最近主图失败及使用旧输出的状态 SHALL 可见, 原有效比例、尺寸和颜色代保持不变; 后续正常图成功才能清除该请求的失败/等待状态并发布匹配结果。所选显示 profile、FXAA 或缩放准备或执行失败时，当前状态 SHALL 提供可定位原因，旧结果的有效配置 SHALL 保持与旧图匹配。没有当前有效图像时图像输入映射 SHALL 不可用。

#### Scenario: Keep the last effective setting while a request is pending

- **WHEN** 新请求已经应用, 但视口隐藏、当前没有可用槽或匹配输出仍等待共享上传容量
- **THEN** 状态报告新请求及等待原因, 保留最后接受的比例和尺寸, 未获得匹配颜色的可见正常视口按现有规则显示占位

#### Scenario: Publish the setting with the matching accepted frame

- **WHEN** 新比例对应的当前颜色在完整正常图合成中被采样，且该次提交已接受
- **THEN** View 发布该比例与实际输出尺寸，测试图在取整后尺寸与有效图像矩形均相同时可沿用已经接受的匹配颜色代，正常场景预览以本次场景、相机和模式的匹配输出为准

#### Scenario: Recover from an unsupported extent

- **WHEN** 当前请求和布局产生的尺寸超出可支持范围, 随后编辑或布局变化产生可准备的范围
- **THEN** 拒绝阶段报告具体范围或预算原因并保留最后有效状态, 恢复后只发布成功接受的当前请求和输出

#### Scenario: Keep requested and effective values distinct during fallback

- **WHEN** 新请求的主图失败, 旧输出通过安全 UI 图成功呈现, 随后一次正常图按新请求成功
- **THEN** 安全图期间请求及失败原因可见而有效值不变, 只有后续正常图的匹配回执推进有效比例、尺寸和输出代

#### Scenario: Replace the matching image layout without resizing the canvas

- **WHEN** 同一输出像素范围改用不同固定 aspect 的相机，有效图像矩形随之变化
- **THEN** 先前内容只具备旧输出资格，当前正常合成采用匹配矩形的候选，接受后才确认该布局和颜色代

#### Scenario: Keep scene preview identity consistent at the same extent

- **WHEN** 当前画布及图像矩形相同，场景内容、相机或预览模式改变，随后新候选等待上传或发生图失败
- **THEN** 先前预览只可从安全 UI 以旧输出标明，当前有效模式和图像映射等待匹配的新候选；该候选实际采样并获接受后，颜色与渲染相机记录一并推进

#### Scenario: Confirm the actual display profile and AA only with a matching frame

- **WHEN** 已有一个接受的 Physical Lighting 输出，用户在相同尺寸请求 FXAA；其首个候选失败或过期，后一匹配图实际采样新输出并成功提交
- **THEN** 在安全 UI 期间可辨认当前请求、原因及旧图实际的 profile 和 AA；有效配置及图像命中由后续完整正常帧一并确认，窗口交换状态独立可见

#### Scenario: Keep the FXAA request while inspecting diagnostic colors

- **WHEN** 保有 FXAA 请求的 View 从已接受的 Physical Lighting 切到一个诊断预览，再切回 Physical Lighting
- **THEN** 已接受的诊断帧报告诊断显示和实际 None，请求仍为 FXAA；匹配的下一物理帧实际执行并确认 FXAA

#### Scenario: Match display and image mapping when a deferred switch overlaps a new viewport size

- **WHEN** 主 View 请求 Deferred 和新的视口尺寸，原有效策略先以当前 FXAA 请求正常交付，随后 Deferred 的匹配颜色被正常图采样并接受
- **THEN** 有效比例、布局、实际 AA 和图像映射各自对应真实接受的颜色。原策略在新尺寸的帧保持自身生产身份，Deferred 确认时显示与该次提交配对的路径及配置

#### Scenario: Accept TAA only after the normal view uses the stable output

- **WHEN** 主 View 请求 TAA，其首个候选在准备中、过期或只进入安全 UI，随后一个匹配的 TAA 普通图实际显示，接着进入阴影或材质诊断
- **THEN** 请求与原有效配置可分辨，只有实际正常提交确认 TAA、稳定图像映射及其布局。诊断结果报告实际 None 和适用原因，主 View 的 TAA 请求保持可见。

### Requirement: Record the pre-exposure of the last accepted scene render

View SHALL 分别提供当前合法请求的曝光计算结果和最后成功渲染的预曝光。首次场景渲染确认前，后者 SHALL 显示为尚未确认。确认时 SHALL 使用本次实际渲染相机快照中的曝光，且场景输出与当前 View 请求、有效布局、场景和预览模式匹配，在完整正常图中被实际采样并获得可靠的 Graphics 提交接受。曝光及相机状态 SHALL 随同一结果确认。

不可准备、待提交、陈旧候选、安全 UI 旧图或测试图 SHALL 保留最后成功渲染的记录。继续显示旧结果时 SHALL 标明它所属的旧有效输出或场景状态。单纯改变曝光 SHALL 与几何投影的变化独立表达。

#### Scenario: Keep the last rendered exposure while a new request is pending

- **WHEN** 场景以上次预曝光成功提交，用户仅调整曝光，先遇到等待或安全 UI，后一正常帧实际采样新场景结果并获接受
- **THEN** 新曝光请求先可见，等待或回退时最后渲染值仍对应旧帧，新的可靠接受才同时确认相机和本次预曝光

#### Scenario: Reject a late scene result from an older camera request

- **WHEN** 一个场景候选已准备，之后 View 接受另一物理相机请求，随后旧候选尝试确认
- **THEN** 旧候选失去当前场景结果资格，仍然由后续匹配且成功接受的结果发布最后渲染值

### Requirement: Confirm the effective environment with the accepted scene render

请求的环境 SHALL 与最近一次成功渲染实际使用的环境分开呈现。状态 SHALL 可区分场景未配置环境、当前未消费所声明的用途、等待准备或提交、拒绝以及已接受的有效用途。已接受结果 SHALL 对应当前帧实际使用的资源代、标定、用途和查询参数，并与该帧的场景、View、模式及曝光一并确认。缺少可用候选时 SHALL 沿现有安全 UI 选择并标明上次有效图像或带理由占位。安全 UI、过期请求及匹配失败的候选 SHALL 不推进已接受环境记录。

#### Scenario: Show which environment produced the last accepted image
- **WHEN** 环境 A 的 Physical Lighting 已接受，随后打开带 B 的场景，B 先等待预计算或上传，后由正常图实际使用并获得可靠提交
- **THEN** 等待期间界面显示 B 的请求及原因，旧图像若被使用则仍标明 A，B 完整确认后界面和图像表示同一新代

### Requirement: Edit ambient occlusion and see its accepted state

主 View 的现有 Renderer 设置 SHALL 提供屏幕 AO 开关、质量档、世界半径、bias 和强度。面板 SHALL 使用当前合法请求和对应 Scene/View 身份。它 SHALL 分别显示请求、当前准备原因及最近匹配的正常帧实际采用的 AO 状态与档位。尚无有效普通回执时 SHALL 标明未确认。此前输出仍被沿用时 SHALL 显示其旧身份，带中性退路的正常提交 SHALL 标明该轮实际未启用 AO 及原因。

#### Scenario: Distinguish a requested ambient occlusion change from the frame using it

- **WHEN** 编辑者在 AO 设为开启时修改质量，先遇到不可准备或旧图回退，再提交带中性退路的普通图，最后准备出满足请求的正常图
- **THEN** 请求在整个过程中保持可辨认。旧图保持其原有效配置及身份。成功的中性帧显示实际关闭与原因，之后的匹配正常帧才确认请求档位。

### Requirement: Inspect typed opaque surface previews for the current view

编辑者 SHALL 能在主 View 的普通受光结果旁选择一种表面预览。三种策略在拥有可采样的配对主 D32 时 SHALL 提供标明近端为 1 的 Reverse-Z 深度。在完整不透明表面可交付时，三种策略 SHALL 提供世界着色法线、过滤后的感知粗糙度及按可用范围选择的代表性深度层级。Deferred 的最终表面可交付时 SHALL 继续提供 G0 线性基色与 AO、G1 核心金属度、G2 预曝光自发光和 G3 路由。前向策略的 GBuffer 专属选项显示当前不可用原因。

预览 SHALL 在同图以类型化读取将当前资源转换为普通可采样颜色，再通过显式图读取交给 UI。深度、法线、核心参数和路由 SHALL 使用同一生产 View 的实际渲染栅格、有效矩形及各自的最终版本。预览 SHALL 明确标示当前通道与颜色含义。默认深度灰阶用 `[0,1]` 设备深度值，值为 0 时保留其数值语义。层级预览 SHALL 标示所选 mip 及其实际像素尺寸，将该级映射回源有效矩形，并区分无效背景和有覆盖的零深度。越界或未交付的级 SHALL 显示可辨原因。G3 路由以有区别的颜色区分核心、Unlit、不透明前向扩展与无覆盖，资格扩展位不改变路由颜色。G0、G1 金属度、G2 只在最终核心分类有效时显示核心材质值。辅助覆盖处 SHALL 仍能检查最终法线、粗糙度及其路由。留边 SHALL 保持已定义的预览背景。

当普通主 View 实际消费 SAO 时，三条路径 SHALL 提供名为 Screen AO 的诊断通道，从配对的最终过滤可见性取样。默认灰阶 SHALL 表示 `[0,1]` 可见性，1 为无遮挡。界面 SHALL 保留可区分的 G0 材质 AO 通道。Screen AO SHALL 沿当前普通生产的有效渲染矩形映射，标明所属帧与结果尺寸。无实际 AO 输入或当前专属预览无法交付时 SHALL 显示具体原因。选择此通道只读取普通计划已产生的 AO。选择增强灰阶时 SHALL 仍取同一输入，按图例标明的观察范围显示。

#### Scenario: Inspect the final visible material through a masked auxiliary surface

- **WHEN** Deferred 的前景 Unlit MASK 跨过有不同基色、AO、金属度与自发光的核心接收面，另一块辅助几何被核心遮挡，并选看同一渲染矩形的多个通道
- **THEN** 孔洞和遮挡处显示实际胜出的核心数据，前景覆盖处保留 Unlit 标记、最终 G1 法线和粗糙度，核心专属通道以无有效核心值表示。可识别整数路由类别的输出通过普通颜色采样进入 UI。

#### Scenario: Inspect reverse depth on each strategy and classify a covered far plane

- **WHEN** 有有效主 D32 的相同单样本 View 轮换三策略，固定比例相机的有效图像中包含 D32 为 0 的有限远面与空白
- **THEN** 三种策略的深度预览各自按当前渲染像素显示近深度与零深度。共同表面的法线及层级预览通过覆盖区分有效远面和空白。Deferred 的路由仍标识当前分类。图像外留边保持背景。前向的 GBuffer 专属选项报告缺少当前输入。

#### Scenario: Inspect the selected live level after a range change

- **WHEN** 从同一非对称奇数尺寸矩形依次选择相邻的两个有效 mip，随后渲染布局缩小到已选级超出合法范围
- **THEN** 每个正常接受的有效预览标示同帧的 mip、尺寸及采样结果。超界请求显示当前原因和可用范围。选择合法级后使用新布局的对应内容。

#### Scenario: Inspect the screen visibility sampled by the current opaque lighting

- **WHEN** 主视口在配对的正常 AO 帧中打开或裁剪 Screen AO 预览，随后直接切换不透明路径或关闭 AO，并存在不同材质可见性的 G0 样点
- **THEN** 实际可消费的预览显示同次普通票据使用的屏幕可见性及当前尺寸。Deferred 的材质 AO 仍能在自己的通道观察。关闭 AO 或缺少匹配输入时有相应占位。固定场景、相机、实际 AO 计划及 Shader 代时，预览变化只改变诊断消费，普通 HDR、主 D32 和生产兼容性维持同一结果。

### Requirement: Bind surface previews only to a live matching frame

主 View 的表面预览 SHALL 使用与普通显示色独立的会话输出角色和逻辑纹理身份。只有当前普通视口和预览各有实际 UI 读取、该帧所选策略交付匹配输入、预览程序与资源准入均就绪时，才 SHALL 交付本帧的预览颜色。绑定及原生引用 SHALL 分别沿本图和实际提交完成保护。尺寸、场景、相机、实际路径、当前模式、所选通道或层级变更后，预览 SHALL 取匹配本轮的输出或带原因的占位。

关闭、隐藏或全部裁剪预览时，新增的图生产和原生资源工作 SHALL 随消费消失。当前无匹配普通颜色、正在显示安全 UI、预览输入或可用程序缺失，以及预览专属准入失败时，预览 SHALL 使用可诊断占位。若选中的预览超出 UI 几何预算，或原因标签超出正常图剩余的上传额度，SHALL 保留空画布并按正常图的提交票据记录当前原因。诊断记录 SHALL 保留完整票据和可辨认的原因，较长原因允许截断。普通主 View、独立离屏 View 及普通显示色的发布 SHALL 继续遵循其实际准备和提交合同。预览采样自身 SHALL 只有诊断含义，受光路径、曝光、AA、历史、文档编辑和主视口导航命中仍仅由各自已有入口与接受条件决定。

固定普通生产输入及 Shader 代时，开关表面预览 SHALL 交付相同的普通 HDR 与主 D32。只有预览需要重画紧凑表面时，重画 SHALL 只读普通计划的主 D32，并确认与普通可见表面的覆盖配对。无法确认时使用可诊断占位。

#### Scenario: Keep the current preview version through a change of layout and path

- **WHEN** 正在预览的 Deferred View 重设尺寸、路径请求尚待准备，随后普通帧接受 Forward 并再切回 Deferred，且仍有早先使用预览的提交在途
- **THEN** 每张正常图只绑定与其实际生产相符的预览版本。接受 Forward 后所选的 GBuffer 专属通道显示占位，共同表面通道在配对输入就绪后可正常显示。恢复 Deferred 后使用该帧的新布局和数据。旧引用由原提交安全退休。

#### Scenario: Keep normal color when a diagnostic consumer disappears or is unavailable

- **WHEN** 一帧存在预览需求但其专属程序或资源无法准入，随后条件恢复、预览可读，下一轮预览关闭或完全被裁剪
- **THEN** 普通颜色在自身合法时继续被实际采样并正常接受。预览先显示当前原因，额度不足以附带图像或原因标签时按同一完整提交票据记录相应原因。恢复后才采样当前预览，撤去消费后只有普通帧所需的生产和资源工作，也没有新的预算拒绝记录。

#### Scenario: Keep ordinary coverage when the preview geometry changes

- **WHEN** Forward 或 Forward+ 换代了仅供表面预览使用且无法确认匹配覆盖的几何程序，在同一已接受代保持普通输入固定并开关预览
- **THEN** 普通 HDR、主 D32 与兼容前驱遵循普通计划，预览开启时显示配对不可用的原因。具备匹配覆盖的配方恢复后，预览继续读取当前普通主深度。

#### Scenario: Recover preview coverage after an installed package becomes readable

- **WHEN** 前向视口从源码代首次请求共同表面预览，配套包读取暂时失败，随后在同一会话及 Shader 代恢复可读且内容匹配
- **THEN** 失败期间继续提交普通帧并显示未能配对的角色。当前预览请求重试成功后，交付与新普通票据配对的预览，两阶段的普通 HDR 和主 D32 均遵循普通计划。

### Requirement: Edit and inspect contact shadows for the main view

主 View 的 Renderer 阴影设置 SHALL 提供 Off、Low 和 High 档位。编辑 SHALL 随当前 Scene、View 和既有文档编辑许可提交。面板 SHALL 区分请求档位、本轮不可用原因和该 View 最近正常颜色实际接受的档位。有效记录 SHALL 可辨认其灯、追踪步数上限、工作量和提交来源。尚无匹配的普通接收记录时，面板 SHALL 显示未确认状态。显示或隐藏面板 SHALL 只改变 UI 构建。

#### Scenario: Distinguish an unavailable request from accepted contact work

- **WHEN** 编辑器主 View 请求 High，而当前无有效主方向光组，随后以相同请求接受一帧带接触追踪的普通颜色
- **THEN** 前一状态显示 High 请求、当前原因与真实中性或未确认的接受状态。后一状态显示与本次颜色票据匹配的灯、High、16 步上限和接受工作量。

### Requirement: Author the main view reflection request and inspect its accepted source

主 View 的 Renderer 面板 SHALL 通过现有场景编辑许可和 View 请求入口提供 Off、Low、High。面板 SHALL 分别显示当前请求、当前准备或不支持原因，以及同一 View/Scene 最近获接受的普通场景回执。该回执 SHALL 区分中性回退、仅建立历史和已进行追踪，给出对应实际档位、当前提交票据、追踪时使用的历史票据。尚无匹配回执时显示未确认。诊断画面的当前原因须可见，历史回执始终标明其来源；打开面板本身不产生反射需求。

#### Scenario: Preserve the request through orthographic and first-history frames

- **WHEN** 主 View 在正交相机下请求 High，随后以透视 Physical Lighting 连续接受两帧且有合格的环境镜面消费者，另一路也在独立渲染
- **THEN** 正交时保留 High 并显示当前投影不支持。第一个透视接受帧显示新历史和该次中性输入，下一接受帧显示 High 及真正被读取的前驱票据。迟到回执、另一 View 或一次安全 UI 显示均不能确认新的本路反射。

### Requirement: Edit the main view depth of field request and inspect its accepted state

主 View 的设置 SHALL 提供 Off／Physical 景深请求，并通过已有的相机物理编辑入口提供对焦距离、适用焦距、传感器高度和光圈的输入或当前派生值。导航镜头 SHALL 使用 View 的导航焦距。固定 yfov 的源透视相机 SHALL 保留其投影，并报告由当前传感器换算的等效焦距。景深开关与对焦编辑 SHALL 通过匹配当前 Scene 和 View 的请求命令生效，保留 Scene 的灯光、材质、几何编辑状态及两类历史的原有所有权。光圈继续按物理相机合同影响曝光。

编辑器 SHALL 显示当前请求和同一 View 最近一次匹配输出实际使用的景深状态。首次接受前、旧输出仍在显示、新请求等待、正交或诊断旁路、镜头条件无效及景深准备受阻时 SHALL 给出可区分的状态。景深的颜色变化 SHALL 通过本次接受的视口图像呈现。拾取及叠加 SHALL 继续消费各自匹配的相机、映射、深度和显示结果。

#### Scenario: Request physical depth of field before a matching viewport output

- **WHEN** 主 View 在正交相机下开启 Physical，随后在透视物理预览编辑对焦，新图仍在准备，最终成功交付景深，再进入诊断预览
- **THEN** 正交旁路时请求保留并显示原因。准备中可区分旧有效场景输出与当前请求。匹配的正常结果确认景深已应用，诊断接受后提示自身的旁路状态。编辑仅改变对应 View 的请求和文档版本，场景灯光数据仍由 Scene 持有。

### Requirement: Edit the main view bloom request and inspect its accepted state

主 View 的设置 SHALL 提供 Off、Low、High、场景线性亮度阈值和线性增益编辑。编辑 SHALL 通过匹配当前 Scene 和 View 的请求事务及现有编辑许可生效，按其 View 请求计入保存版本。界面 SHALL 明示阈值在未预曝光域，强度为对滤波 RGB 的合成增益。确认时 SHALL 校验完整输入。Bloom 设置 SHALL 只写入本 View 的请求。

界面 SHALL 区分最新合法请求、匹配的已接受档位及层数、实际旁路或等待原因。仍显示旧帧时 SHALL 将旧结果标作先前接受。首次确认前显示未确认，诊断输出 SHALL 显示其旁路。生效比较 SHALL 依据同一 View 的可信普通显示输出来呈现。viewport 映射、拾取与编辑叠加 SHALL 依各自匹配的相机、颜色和深度继续工作。

#### Scenario: Edit bloom while the previous image is still visible

- **WHEN** 正常主 View 已成功使用 Low，编辑者确认 High 和新阈值，旧输出仍在展示，再成功交付对应的新图，随后切入诊断预览
- **THEN** 旧输出及其 Low 状态依旧票据标为先前接受，界面显示新请求在等待。匹配的 High 结果及层数随正常图确认，诊断显示适用的旁路。编辑只更新当前 View 请求及文档版本。

#### Scenario: Reject a malformed bloom number at commit

- **WHEN** 输入一段数字前缀后跟其余字符、非有限值或越界值并确认
- **THEN** 编辑入口报告字段问题，保留完整上个合法请求及对应文档版本。后续合法编辑仍可正常生效。

### Requirement: Author color grading and show the actual SDR viewport configuration

主 View 的设置 SHALL 提供色温、色偏、对比度和饱和度编辑及恢复中性值。编辑 SHALL 通过匹配当前 View 和 Scene 的类型化事务，在已有文档编辑许可下接受。界面 SHALL 对完整数值进行校验，报告非法值的字段原因。有效变更 SHALL 只提交主 View 请求及其文档代。

界面 SHALL 同时展示当前合法请求与实际正常接受的调色、路径、AA、SDR sRGB profile 及渲染和显示尺寸，使用与所示画面同一 View 的接受记录说明有效值和出处。首次无匹配正常结果时 SHALL 显示未确认。仍显示旧图时 SHALL 标为先前结果，并给出当前请求等待或拒绝的可定位原因。实际采用 LinearClamp 的直接照明、材质预览和阴影诊断以及测试图 SHALL 显示适用的旁路，保有已编辑请求。只有新的匹配物理画面获接受时才确认对应调色。命中、叠加、UI 合成和窗口交换 SHALL 沿用各自匹配的布局、显示线性颜色与接受边界。

同次 UI 合成 SHALL 从主视口实际采样的颜色取得图像配置。新候选在构图时 SHALL 使用本轮颜色代并标明待确认，完整接受后才产生该颜色的正常回执。安全图实际采样旧颜色时 SHALL 携带原接受身份，占位 SHALL 显示未确认。

#### Scenario: Confirm grading and AA from the image that was actually used

- **WHEN** 物理视口在画布尺寸不变时编辑调色并请求另一组路径及 AA，新的匹配候选等待或失败且安全 UI 读取旧图，之后新的正常图实际采样相应 ViewOutput
- **THEN** 旧图显示原调色、路径、AA 与接受身份，最新请求及其状态独立可辨。完整正常提交确认实际采用的新配置与图像布局。仍能按新调色交付的原有效路径图只确认它实际执行的路径，待选路径继续展示当前准备状态

#### Scenario: Preserve the authored grade through a diagnostic preview

- **WHEN** 主 View 以非中性调色和合法 TAA 或 FXAA 请求交付正常物理画面，随后接受诊断预览再返回 Physical Lighting
- **THEN** 诊断画面遵循自己的线性显示合同并提示调色旁路，仍可读取合法请求。返回物理预览后用本次正常图确认对应的调色和实际 AA

#### Scenario: Reject a partial or out-of-range edit transaction

- **WHEN** 编辑者确认带非法尾部字符的数值，或提交一个包含非有限或越界参数的完整请求
- **THEN** 编辑入口定位对应字段，保留上一个完整合法请求及文档代，后续合法的确认仍可生效

### Requirement: Draw stable grid and entity icons over the current scene image

主视口的编辑叠加 SHALL 在新会话默认开启。开关在会话内保留，独立于文档、视口显隐、布局专注与预览选择，切换不改变选择、保存状态或撤销历史。关闭时 SHALL 隐藏世界网格、场景图标、轮廓和变换手柄，保留模式说明、限制、当前名称和恢复入口。材质和阴影诊断期间同样隐藏这些编辑标记，返回受光后沿用开关值。

开启编辑叠加且具备当前普通受光显示色与配对深度的主视口 SHALL 在有效图像内显示世界网格、可见灯及相机的图标。网格以世界 XZ 平面为基准，图标锚点来自当前 Scene 的世界位置并区分灯与相机。Gizmo、网格和图标定位 SHALL 使用本 View 的稳定投影。网格点及图标锚点的遮挡 SHALL 使用同次生产相机的 Reverse-Z 采样投影、实际渲染矩形和实际 jitter 读取本轮配对深度。显示画布和渲染栅格分别按各自像素中心及有效矩形换算。留边、图像裁剪外、投影无效或位于相机后的几何 SHALL 退出对应显示。图标使用当前选择作显示提示，选择入口仍由会话管理。

#### Scenario: Keep visible marks aligned with a scaled jittered view

- **WHEN** 同一带前景遮挡物的场景在有留边的主视口以小于 1 的 render scale 显示，当前投影为透视或正交，TAA 采样偏移改变
- **THEN** 可见网格和图标锚点跟随稳定图像，遮挡按本帧深度版本、有效渲染矩形和采样偏移判定，前景遮住其后的标记，留边保持已定义的背景

#### Scenario: Pick through an intentionally hidden icon

- **WHEN** 一个可见灯图标位于可选模型上方，用户关闭叠加并在匹配画面点击原图标位置，随后重新开启
- **THEN** 关闭期间只对可选几何或背景解析，隐藏图标和手柄没有命中区域。重新开启后，实际呈现且通过遮挡判定的图标重新取得原有优先级

#### Scenario: Remember the overlay choice across diagnostic views

- **WHEN** 用户分别以开、关两种状态进入材质或阴影诊断并返回受光，再打开另一文档
- **THEN** 诊断期间仍有模式与返回入口。回到受光及换文档后按本会话选择显示，无旧文档的选中标记，下一会话重新默认开启

### Requirement: Outline the visible coverage of the selected entity

仅在普通受光且启用编辑叠加时，主视口 SHALL 按当前选择的运行期实体身份，为该实体本轮实际可绘表面显示轮廓。轮廓 SHALL 来自与正常绘制配对的静态几何和有效材质覆盖，按当前显示像素邻域识别可见边缘。遮挡使用同 View 的配对深度，深度包含实际写入的折射入口。普通 BLEND 依其正有效覆盖加入选中表面，遮挡仍由写入配对深度的表面提供。主视口 SHALL 保留 MASK 孔洞、正确绕序和前景遮挡。选择实体失效、变为隐藏或没有匹配绘制时，轮廓 SHALL 随该资格消失。

叠加 SHALL 在 ToneMap/ColorGrading、实际 AA 和空间缩放之后在 display-linear 域合成，颜色编码沿存储和窗口合同执行。选择及绘制叠加仅更新编辑器显示，View 的物理显示色、HDR、深度、曝光与时域生产者仍由其原生产链交付。

#### Scenario: Outline a visible masked selection without highlighting another instance

- **WHEN** 当前选中实例和另一同源实例共用模型，选中实例有实例覆盖、MASK 孔洞及局部前景遮挡，随后将选择切到另一实例或删除目标
- **THEN** 轮廓只随当前选中实体本轮实际可见覆盖出现，孔洞和被挡区域没有填亮，原实体失去选择或退役后对应轮廓消失

#### Scenario: Outline transparency according to its displayed coverage

- **WHEN** 选择含普通 BLEND、透明零覆盖区域或实际写入入口深度的折射表面，且场景中有更近深度生产者
- **THEN** 可见轮廓沿本次接受的颜色几何覆盖与配对深度变化，零覆盖 BLEND 不产生轮廓，普通 BLEND 不成为其它叠加的深度遮挡

#### Scenario: Omit an outline whose coverage cannot be paired

- **WHEN** 当前场景可正常提交，选中重画无法证明位置和覆盖程序与实际物理生产者配对
- **THEN** 当前视口省去轮廓并报告原因，继续使用当次物理色及其余可用标记。程序重新配对后恢复正确轮廓

#### Scenario: Stop outlining a selection without discarding it

- **WHEN** 已选中一块有正常可见覆盖的表面，随后关闭叠加、切入诊断或只读旧图，最后恢复到启用叠加的匹配受光图
- **THEN** 中间各图不显示选择轮廓。实体仍存活且没有新选择时保持其身份，恢复后只标出本次实际可见的部分

### Requirement: Resolve a pick index from the covered static surface

正常主 View SHALL 为合格请求交付同一视口可选遮挡关系的 `R32_UINT` ID。`0` SHALL 表示背景，`1..N` SHALL 一一对应本请求捕获的带 generation 实体句柄。构表及编码前 SHALL 校验表与非零索引容量，解码前 SHALL 校验索引范围。天空、网格、轮廓及后处理颜色均无实体 ID。

Forward、Forward+ 和 Deferred SHALL 使用各自实际提交的静态几何、实例和材质覆盖确定 ID。可选几何包含不透明、MASK、Unlit、不透明 ForwardExtension 及通过本轮深度与覆盖的透射入口。MASK SHALL 保留使用实际纹理、实例覆盖和 cutoff 的孔洞。普通排序 alpha BLEND SHALL 让点击落到其后的可选表面或背景，透射 SHALL 选择入口表面。深度遮挡及同深度时的胜出 SHALL 遵循本轮实际写入代表深度的绘制规则。

#### Scenario: Select the visible instance through a real mask opening

- **WHEN** 使用同一模型的两个实例前后重叠，前景实例的实际 MASK 覆盖在一个位置留孔，另一个位置保有覆盖
- **THEN** 孔洞返回后方实例的索引，覆盖处返回前景实例的索引，表指向两个独立运行期实体

#### Scenario: Follow the active opaque and transmission routes

- **WHEN** 同一 View 显示核心与扩展表面、一个写入代表深度的透射入口，以及位于相邻屏幕位置的普通 BLEND
- **THEN** 各支持路径都能选择实际可见的核心、Unlit 或扩展实体，选择透射处的入口实体，普通 BLEND 处选择其后可见的可选实体或背景

#### Scenario: Keep background distinct from the identity capacity limits

- **WHEN** 读取背景、捕获表最后一个合法索引和紧邻表长的超限索引，或构表超过可编码范围
- **THEN** 背景、有效实体和失败各自可区分，容量超限在编码前拒绝

### Requirement: Prefer a visible viewport icon over the mesh under its hit region

合格点击 SHALL 从输入所依据的实际接受叠加取得灯和相机图标的 CPU 命中候选。候选采用同一稳定显示投影、裁剪及图标点击区域，并按匹配渲染的图标锚点遮挡规则确认可见性。图标 SHALL 优先于点击像素下的模型，重叠图标 SHALL 由叠加顺序中最后可见的候选胜出。没有通过条件的图标时，点击 SHALL 使用同一请求的几何 ID 或背景。

#### Scenario: Select a visible icon above geometry

- **WHEN** 有效点击同时命中绘制在可选模型上的两个重叠图标，且两图标的锚点通过配对深度测试
- **THEN** 叠加顺序中最后的图标实体胜出，图标的颜色或选中高亮状态不改变优先顺序

#### Scenario: Use the geometry when the icon cannot be selected

- **WHEN** 点击遮挡图标的屏幕位置，或输入依据的正常帧因叠加旁路未交付该图标
- **THEN** 隐藏或未交付的图标不能拦截该点击，结果为实际可选几何或背景

### Requirement: Inspect typed temporal, environment and shadow resources for the main view

Surface Preview SHALL 在既有表面和 Reverse-Z 深度选项外提供以下当前主 View 诊断通道。图像 SHALL 标明输入类型、源代和匹配的 View/提交、选中子资源、实际源尺寸、预览尺寸及显示含义。

| 通道 | 有效来源与显示 |
|---|---|
| TAA Validity | 当前正常 TAA 实际生成的 `R8_UINT` 有效性图。整数按 texel 读取，将原始覆盖、原始反应性和稳定可靠三位分别映为 R、G、B，零值为黑，画布留边保留诊断背景。 |
| Environment Face | 当前普通场景实际使用的天空环境 cubemap。按已定义的 `+X / -X / +Y / -Y / +Z / -Z` 面序读取源 mip 0，保留所选面约定的方向，在预览内按每通道 `max(x, 0) / (1 + max(x, 0))` 映射场景线性辐亮度。 |
| Directional Shadow Layer | 当前普通 View 的已准入方向灯级联对应的已定义 `D32` 阴影 array 层，显示实际层、级联和光源身份。默认以同层的 `[0,1]` 常规设备深度显示灰阶，远端和清除值为 1。可按标明的观察范围增强同层灰阶。 |

新增通道 SHALL 仅在该来源本轮可交付时显示匹配内容。禁用效果或角色缺失、版本过期、索引超出实际范围、设备或 Shader 限制、预算顺延及可确认失败 SHALL 以相应的当前状态与原因显示。通道的显示变换 SHALL 局限于诊断颜色。普通颜色、深度、历史、路径和显示质量 SHALL 按既有生产及接受条件交付。

#### Scenario: Inspect distinct integer bits, cube faces and array layers
- **WHEN** 正常主 View 交付具有可区分有效位的 TAA 图、面序可辨的环境和至少两个内容不同的方向阴影层，用户选择各通道及其受支持的子资源
- **THEN** 名称与像素分别对应当前 R8_UINT 位、指定立方体面和方向阴影层，源尺寸与预览尺寸可区分，普通主 View 仍交付同口径颜色和深度

#### Scenario: Resolve the current producer after effects or inputs change
- **WHEN** 当前输入曾可用，用户关闭 TAA、切换环境请求，或使已选择的阴影层超出新有效范围，随后恢复其中一项合格输入
- **THEN** 各通道显示现在的 Pending、失败与不可用原因，恢复后只显示匹配新生产或资源代的内容。先前的回执只描述其原票据

### Requirement: Inspect a surface without obscuring or changing its source

Surface Preview SHALL 在普通主视口旁提供等比适配、放大、查看放大后的其它区域和复位，保留通道、mip、立方体面和方向光级联选择。无需手动停靠或调整场景参数即可查看。有效图像上 SHALL 不叠放说明文字。图旁可展开或收起图例与元数据，仍能识别通道、显示范围和是否可用。查看时可核对当前候选来源、有效尺寸、子资源、含义及已确认的票据。上一回执只说明原图。无图时保留可辨认的原因或原有容量限制下的空画布和诊断。

对归一化标量通道，默认和复位 SHALL 保留原灰阶。用户可显式选取有限的黑白端点 `0 ≤ low < high ≤ 1`。有效值按 `clamp((x − low) / (high − low), 0, 1)` 映至线性诊断灰阶，图例 SHALL 标明端点及原量含义。无效输入需给出原因并保留最后有效范围。无效背景、留边和非标量通道保持原解释。切换通道或来源时，显示参数、图例及回执必须能与本次实际选项对应。

缩放、观察范围及图例 SHALL 仅影响会话中的诊断展示。不得修改场景、选择、撤销历史、取景、画质请求、普通颜色与深度或既有历史资格。不得仅为放大提高生产分辨率、激活已关闭效果或绕过预览准入。预览输入归当前控件，不能穿透为视口拾取或导航。

#### Scenario: Enlarge a directional layer in a compact panel

- **WHEN** 在 360×320 级别的可见面板中从一个有内容的方向光级联切到另一层，放大、移动观察区域、收展图例再复位
- **THEN** 可见图像不受说明遮挡，能核对该灯、级联、实际层、源与预览尺寸、常规深度方向及原票据。放大后可查看边缘，复位恢复完整比例，主视口仍可见

#### Scenario: Resolve faint occlusion without changing the authored radius

- **WHEN** 在 Screen AO 选择 0.8 至 1 的范围，查看可见性 0.9 的样点，再输入相等、反向或非有限端点并复位
- **THEN** 该点增强后在线性诊断颜色中约为 0.5，非法输入不替换有效显示，复位后约为 0.9。实际 AO、G0 材质 AO、普通 HDR、主深度和撤销历史不因查看变化

#### Scenario: Keep a range change local to its channel and frame

- **WHEN** 调整阴影灰阶后切换到 TAA 有效性、环境面或路由，再选到已失效的层，随后恢复或全裁剪
- **THEN** 位、方向与分类颜色保持原语义，失效时不套用旧图或旧标签。恢复后只交付匹配的新图，完全裁剪后停止专属工作，在途引用照常退休

### Requirement: Show a reliable model placement point in the main viewport

在 OpenGL 与 Vulkan 上，模型拖入和选择器点选 SHALL 在可见的主视口显示目标位置、落点依据或等待原因。仅实际已呈现且仍匹配的普通 Direct Lighting 或 Physical Lighting 图像可授权空间定位。位置须在未遮挡、未裁掉的有效图像内。按实际布局、相机、取景、渲染比例和采样偏移解释当前指针，稳定位置和渲染像素只转换一次。指针移动后旧点不得冒充新点。

三条不透明路径 SHALL 优先使用匹配的已覆盖代表表面，遵守 MASK 孔、最近透射入口和普通 BLEND 只读深度的规则。天空、图标、网格线和手柄不充当实体表面。确认为背景且稳定视线与世界 XZ 地面在前方可靠相交时 SHALL 显示地面落点。两种位置都使用世界单位，所示落点对应实例根。标记只作交互反馈，不进入场景、干净视口和场景 HDR。

无可靠位置、等待、拒绝和失效须可区分。没有可靠空间落点时 SHALL 提供单独、明确的世界原点操作，不得将等待、读回失败、留边、诊断、测试图、占位或只读旧图自动解释为地面或原点。释放后只可使用实际释放位置及其仍匹配的依据，不能沿用上一处成功点。

#### Scenario: Prefer the covered surface to the grid

- **WHEN** 在同一镜头中分别指向遮罩保留处、孔中的后方模型、透射入口、普通混合面前后的几何和叠加图标所在处
- **THEN** 落点跟随该像素实际代表深度。混合面与图标不篡改后方位置，网格更近也不能越过已覆盖表面。有限远面有覆盖的位置与同深度天空可分辨

#### Scenario: Compare the preview and the placed root

- **WHEN** 在带留边、缩放和采样抖动的透视与正交视口里，从前景移动到另一处才松开，再用选择器点选相同位置
- **THEN** 前一处迟到结果不显示为当前落点。两次所示点、实际根位置与对应采样一致，位置可重投影回目标像素。留边和被挡区域不接收放置

#### Scenario: Distinguish ground from an explicit origin

- **WHEN** 先指向无几何但能命中地面的方向，再指向地平线或相机后方才有交点的方向，另在空文档测试图和诊断图上尝试放置
- **THEN** 仅第一处能显示地面交点。其它情况下能查原因并另选原点或取消，单独释放不创建实例，取消不改变取景或叠加开关
