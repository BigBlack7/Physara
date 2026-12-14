# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | D15-T06 第三次整改复核通过，CR-001 至 CR-004 全部关闭。B 已签收，待 A 最终验证。 |
| 模式 / 关联范围 | D15-T06，`complete-color-grading-and-display-output`。 [提案](proposal.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A 为本次实施会话，B 为维护者调度的独立审查会话。 |
| B 签收版本 | `v2.0@7903a0a13d807fd5bfbb2192841defb0ee12d0d6` 上的第三轮整改工作树，含 B 对边界运算的注释及重建的两份正式调色包。 [B 签收清单](../../../../build/d15-t06/b-recheck-3/signed-inputs.json) · [A 第三轮交接清单](../../../../build/d15-t06/a-fix-3/handoff.json) · [第二轮整改清单](../../../../build/d15-t06/a-fix-2/handoff.json) · [首轮整改清单](../../../../build/d15-t06/a-fix-1/handoff.json) · [A 首次交接版本](../../../../build/d15-t06/a/handoff.json) |
| A 建议的审查档位 | X，GPT-6.2 Astra，xhigh。重点复核固定色域上界相等与相邻档位的分支、FP32 余量算法、新增常量的反射绑定，以及零饱和度和极小正请求的端点。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 独立 Codex 会话。实际档位、具体模型与推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | 每 View 调色请求、v1 持久化与完整数值输入。审查 LUT 求值、缓存、独立冷表、真实上传计数、失败与恢复。确认三路径正常显示图的颜色阶段、票据和输出域，并按约定补齐第一方注释。D15-T07 负责阶段序列与性能门槛。 |
| 检查入口、结果与限制 | Debug/Release 构建和隐藏启动通过，Release 链接的 12 项回放退出 0。OpenSpec Change 与 49 份主规格通过严格校验。原生范围为本机 Intel RaptorLake-S Mobile、OpenGL 4.6.0 Build 32.0.101.6129、SDR sRGB。 [A 第三轮证据](tasks.md#a-correction-3) · [B 第二次复核反例](../../../../build/d15-t06/b-recheck-2/neighbor-upper-inside.log) |

## 问题与整改

### CR-001 [P1] 非中性 LUT 在蓝色色样上超过显示精度门槛<a id="review-lut-precision"></a>

- 位置　`BakeColorLut` 烘焙最终显示 RGB，`DisplayColorGrading.frag` 对八个相邻节点插值。[CPU 烘焙](../../../../Engine/Renderer/PostProcess/ColorLut.cpp) · [Shader 取样](../../../../Shaders/PostProcess/DisplayColorGrading.frag)
- 依据　V1 规定半精度 atlas 与独立直接计算的标样逐通道 display-linear 误差 ≤0.02。最终 sRGB 写入另有相对于查表结果的两码值容差。[显示规格](specs/display-post-processing/spec.md) · [V1](tasks.md#verification-scope)
- 问题　使用 A 已有的暖色设置 `(temperature, tint, contrast, saturation) = (0.45, 0.15, 1.2, 1.3)`。对正常图实测 HDR `(0, 0.125, 1)`，固定参考的直接结果为 `(0, 0.0851523, 0.386954)`，产品 atlas 插值为 `(0, 0.0699447, 0.534167)`，蓝通道误差 **0.147214**。主 View 无 AA、等布局直写时，独立参考的 sRGB 为 `(0, 82, 167)`，正常输出读回 `(0, 75, 193)`。CPU 查表已出现偏差，原生输出沿用了该偏差。[CPU 对照](../../../../build/d15-t06/b/color.log) · [同帧原生读回](../../../../build/d15-t06/b/panel-native.log)
- 整改与验证要求　修正非网格饱和色的查表误差，保留固定颜色变换和中性 D07 基线。以该色样同时核对直接参考、产品查表及实际 ViewOutput，分别沿用 V1 的两项容差。另一组可复验输入为 `(0, 0, 1.5, 2)` 配 HDR `(1, 2, 16)`，当前最大通道误差为 0.073819。
- [x] A 已整改并自检
- A 修正与证据：atlas 标记参与创作限幅或越出 SDR 色域的节点，带标记的取样按冻结的相同矩阵和固定算子复算。D07 中性设置沿用原三线性响应。B 的三组复合设置栅格中最大线性误差为 `0.00606841`。原生 HDR `(0, 0.125, 1)` 读回 `(0, 82, 167)`，HDR `(1, 2, 16)` 读回 `(248, 193, 244)`，分别与求值编码参考相差 0、1 码值。 [局部求值](../../../../Shaders/PostProcess/FilamentSdrGrade.glsl) · [CPU 对照](../../../../build/d15-t06/a-fix-1/cpu.log) · [原生读回](../../../../build/d15-t06/a-fix-1/corrections.log)
- [x] B 已复核通过
- **B 第一次整改复核未通过。** 上轮两个彩色反例已恢复，实际输出分别为 `(0,82,167)` 与 `(248,193,244)`。剩余误差出现在八个参与插值的节点均未标记的单元。四组合法设置的单元中心检查先将 HDR 量化至 RGBA16F，再对照真实产品表及独立 D07 标量参考。以下两点也已通过正常 Forward / None 等布局的实际 ViewOutput 复现。 [已修正样点](../../../../build/d15-t06/b-recheck-1/corrections.log) · [单元检查](../../../../build/d15-t06/b-recheck-1/cells.log)
  - 调色（色温、色偏、对比度、饱和度）`(1,-1,1.5,2)`，HDR `(1.892578125,1.427734375,3.822265625)`。蓝通道的直接参考为 **0.633823**，插值为 **0.578672**，误差 **0.055151**。票据 839 的参考编码为 `(244,243,208)`，ViewOutput 读回 `(244,243,200)`。 [原生彩色对照](../../../../build/d15-t06/b-recheck-1/cell-color.log)
  - 调色 `(-1,1,0.5,0)`，HDR `(3.322265625,2.5078125,41.46875)`。显示线性灰阶参考为 **0.416673**，插值为 **0.443235**，误差 **0.026562**。票据 868 的参考编码为 `(173,173,173)`，实际为 `(178,178,178)`。灰阶通道跨度为零，亮度误差归本项。 [原生灰阶对照](../../../../build/d15-t06/b-recheck-1/cell-gray.log)
- **第一次复核的整改与验收要求**　当前 `SdrGrade::Evaluate` 按节点的限幅和色域判断打标，零饱和度直接返回未标记节点；`DisplayColorGrading.frag` 对插值 A 为零的样点沿用插值 RGB。上述两个单元的角点标记不足以识别单元内部的误差。请覆盖这两类单元，保留 D07 中性响应和零饱和度等通道合同。沿用两项原门槛：独立直接参考与有效求值逐通道误差 ≤0.02，ViewOutput 与求值编码差 ≤2 码。两笔原生反例相对当前求值编码的误差均为 **0 码**，失败的是前一项。整改后用上述确切输入重放，并保留首审蓝色及深对比色的结果。 [CPU 检查源](../../../../build/d15-t06/b-recheck-1/CellCheck.cpp) · [原生回放入口](../../../../build/d15-t06/b-recheck-1/GradeReplay.cpp)
- **A 第二轮整改与证据**　比较非中性表单元中心及六个面中心的固定求值与半精度插值，超出 `0.005` 差值或遇到限幅和色域风险时标记全部角点。CPU 保留创作调整的双精度，Shader 在色域阈值前约束浮点运算融合。四组调色的中心、偏心及近面扫查最大线性误差为 `0.00395077`。B 的两个确切反例在线性参考上均为零差，原生读回分别为 `(244,243,208)` 和 `(173,173,173)`。首审蓝色、深对比色和另外两个阈值样点的原生编码差至多 1 码。零饱和保持三通道相等，`1e-50` 正请求读回 `(173,173,171)`，匹配固定参考。 [烘焙](../../../../Engine/Renderer/PostProcess/ColorLut.cpp) · [Shader 求值](../../../../Shaders/PostProcess/FilamentSdrGrade.glsl) · [CPU 扫查](../../../../build/d15-t06/a-fix-2/cells.log) · [彩色反例](../../../../build/d15-t06/a-fix-2/cell-color.log) · [灰阶反例](../../../../build/d15-t06/a-fix-2/cell-gray.log)
- **B 第二次整改复核未通过。** 上轮两个未标记单元的反例均已修复。B 用本轮 Release 产物独立重放，彩色样点为 `(244,243,208)`，灰阶为 `(173,173,173)`，均与参考零码差。后者只将饱和度改为 `1e-50` 时得到参考的 `(173,173,171)`。四组 CPU 单元扫查观察到的最大逐通道线性误差为 0.003951。 [彩色](../../../../build/d15-t06/b-recheck-2/cell-color.log) · [灰阶及近零](../../../../build/d15-t06/b-recheck-2/cell-gray.log) · [单元扫查](../../../../build/d15-t06/b-recheck-2/cells.log)
- **第二次复核的反例（GPU 两码容差）。** 使用既有暖色设置 `(0.45,0.15,1.2,1.3)`、Forward / None、等布局直写，以下 HDR 均能用 RGBA16F 精确表示。
  - HDR `(5.55078125, 2.59765625, 0.047149658203125)` 的标记权重约为 1。独立参考的色域判定前 R 与 `1.03f` 相等，同为 `1.02999997139`。直接参考与产品 CPU 有效求值的线性蓝通道均为 `0.181105882`，参考编码为 `(255,241,118)`。本机正常接受的票据 892 从 ViewOutput 读回 **`(255,239,132)`**，最大通道差 **14 码**，超过 V1 的 2 码门槛。 [原生反例](../../../../build/d15-t06/b-recheck-2/neighbor-upper-inside.log) · [标记与参考值](../../../../build/d15-t06/b-recheck-2/boundary-reference.log)
  - 保持 R、G 和设置，只把 HDR 的 B 改为 `0.0469970703125`。参考判定前的 R 在上界外一档 FP32 值，参考与票据 870 均为 `(255,239,132)`。下界两侧的两个对照也分别与各自的参考相符。 [上界外侧](../../../../build/d15-t06/b-recheck-2/neighbor-upper-outside.log) · [下界内侧](../../../../build/d15-t06/b-recheck-2/neighbor-lower-inside.log) · [下界外侧](../../../../build/d15-t06/b-recheck-2/neighbor-lower-outside.log)
- **整改与验证要求**　以上界相等及相邻外侧两笔为一组，核对 `EvaluateDisplayGrade` 至 `GradeGamutMap` 判定前的 GPU 数值和固定参考。两个输入都选中直接求值，继续增加 LUT 标记不能区分这对输出。两者均须在同笔 HDR / ViewOutput 上分别满足 0.02 的独立线性参考容差及 2 码的存储容差，保留既有灰阶和中性响应。上界比较使用包含等号的合同；本轮读回定位到终端差异，尚未逐指令归因。 [Shader 实现](../../../../Shaders/PostProcess/FilamentSdrGrade.glsl) · [B 原生用例](../../../../build/d15-t06/b-recheck-2/GradeReplay.cpp) · [CPU 对照入口](../../../../build/d15-t06/b-recheck-2/BoundaryReference.cpp)
- **A 第三轮整改与证据**　上界相等样点的红通道在进入 ACES 前比独立参考高 4 个 FP32 档位，导致固定色域判断选错分支。Shader 现用所属表的矩阵和创作参数的 FP32 主值及余量，在边界邻域重算。ACES 的曲线及色度换算保持标量顺序，补偿除法和暗环绕幂的舍入误差。上界相等、相邻外侧的 GPU 判定前 R 分别为 `0x3f83d70a`、`0x3f83d70b`，与独立参考逐位相同。使用正式包读回 `(255,241,118)`、`(255,239,132)`，两笔的独立线性误差和存储码差均为零。下界两侧均为零码差，上一轮上界样点相差一码。彩色单元、灰阶端点和 `1e-50` 正饱和度回归通过。 [CPU 参考](../../../../build/d15-t06/a-fix-3/trace-reference.log) · [GPU 相等](../../../../build/d15-t06/a-fix-3/resolved-raw-neighbor-upper-inside.log) · [GPU 相邻](../../../../build/d15-t06/a-fix-3/resolved-raw-neighbor-upper-outside.log) · [正式读回相等](../../../../build/d15-t06/a-fix-3/neighbor-upper-inside.log) · [正式读回相邻](../../../../build/d15-t06/a-fix-3/neighbor-upper-outside.log)
- **B 第三次复核通过。** 核对同一 LUT 的双精度输入矩阵、调色参数主值及余量如何进入 `DisplayRects`。边界邻域用补偿运算重算，再以原含等号区间执行色域判断。Debug / Release 块大小均为 160 B，两个标量余量分别在偏移 52、56，矩阵主值及余量分别在 64、112。A 的诊断包给出的上界相等值 `0x3f83d70a`、相邻外侧值 `0x3f83d70b` 与独立 CPU 参考相符。 [输入 ABI](../../../../Engine/Shader/Interface/DisplayPost.json) · [映射前对照](../../../../build/d15-t06/a-fix-3/trace-reference.log)
- **最终包读回。** B 在相同暖色、Forward / None 与原始整幅 HDR 样点下，使用重建后的正式 Release 包分别取得 `(255,241,118)` 和 `(255,239,132)`。两笔均与各自参考零码差，原 14 码偏差已消除。B 另以独立参考选取一对红色 HDR 作为下界对照，参考与终端码值最大差分别为 0、1，满足 V1 的两码容差。 [上界相等](../../../../build/d15-t06/b-recheck-3/final-neighbor-upper-inside.log) · [相邻外侧](../../../../build/d15-t06/b-recheck-3/final-neighbor-upper-outside.log) · [红色下界内侧](../../../../build/d15-t06/b-recheck-3/final-red-lower-inside.log) · [红色下界外侧](../../../../build/d15-t06/b-recheck-3/final-red-lower-outside.log)

### CR-002 [P2] 饱和度为零时，明亮颜色在最终 SDR 输出中仍有色偏

- 位置　`SdrGrade::operator()` 在 Rec.2020 中将三个通道设为同一亮度，随后仍经过 ACES、目标原色转换与色域映射。[标量适配](../../../../ThirdParty/filament-display/FilamentDisplay.cpp)
- 依据　创作调整场景要求饱和度为零时在存储精度内呈灰阶。A 的原检查仅在一个亮度样点核对了最大与最小通道的码值差。[显示规格](specs/display-post-processing/spec.md) · [A 的颜色样点](../../../../build/d15-t06/a/ColorChecks.inc)
- 问题　仅设置 `saturation=0`。离屏 View 的显示前 HDR 为 `(0, 2, 16)`，独立直接计算和原生 ViewOutput 均为 sRGB `(240, 235, 228)`，通道差 **12**。中性输入 HDR `(4, 4, 4)` 的产品查表结果编码为 `(245, 240, 232)`。这项色偏已存在于直接变换中，单独修复 CR-001 的插值不能消除它。[原生读回](../../../../build/d15-t06/b/panel-native.log) · [CPU 对照](../../../../build/d15-t06/b/color.log)
- 整改与验证要求　使饱和度零端点在最终显示域满足灰阶合同，并保持默认 `saturation=1` 的 D07 响应。对明亮样点直接检查实际输出三通道的最大码值差，同时保留 A 已有的中低亮度样点。如果需要调整既定变换顺序，须先在 change 中解决与固定 profile 的约束。
- [x] A 已整改并自检
- A 修正与证据：零饱和度沿固定变换得到映射颜色后，把其 Rec.709 显示线性亮度写入三通道。CPU 对照的中低亮度和三组高亮样点均为等值通道，B 原 HDR `(0, 2, 16)` 的离屏 sRGB 读回为 `(235, 235, 235)`。 [灰阶端点](../../../../ThirdParty/filament-display/FilamentDisplay.cpp) · [CPU 对照](../../../../build/d15-t06/a-fix-1/cpu.log) · [离屏读回](../../../../build/d15-t06/a-fix-1/corrections.log)
- [x] B 已复核通过
- B 复核与证据　B 在完整显示图复验 HDR `(0,2,16)` 得 `(235,235,235)`，CPU 四组灰阶标样等通道；复合白平衡与对比度下的额外高亮样点也维持等通道。零饱和度已满足灰阶合同，后者的标量亮度精度继续按 CR-001 跟踪。 [CPU 结果](../../../../build/d15-t06/b-recheck-1/cpu.log) · [原生结果](../../../../build/d15-t06/b-recheck-1/corrections.log)

### CR-003 [P2] 两路独占的冷 LUT 上传均丢失所属 View

- 位置　`ForwardFrame::Declare` 将表写入登记在 `m_LutWrites`，早于各 View 私有 Pass 范围。用于失败分派的 `ForwardGraph::PassOwner` 只检查这些范围和 `m_ViewUploadPasses`。[图声明与归属](../../../../Engine/Renderer/Paths/Forward.cpp) · [接口合同](../../../../Engine/Renderer/Paths/Forward.hpp)
- 依据　独占写应能定位所属 View，共享写保留空身份。正常图的拒绝原因随对应候选报告，失败前缀保留原回执。[View 规格](specs/view-preparation/spec.md) · [Runtime 失败分派](../../../../Runtime/Frame.cpp)
- 问题　B 在编译后的双路正常图中，以写入的纹理版本匹配两路实际采样版本。Pass 1 仅供 View 1，Pass 2 仅供 View 2，两次 `PassOwner` 均返回无效代 0。若执行器在其中一笔写入报告带 Pass 的错误，`RejectedView` 会返回空，`reportUnaccepted` 无法将该 Pass 的具体拒因交给对应路径候选。实测覆盖归属查询，失败分派影响由源码核对。[原生计划观测](../../../../build/d15-t06/b/panel-native.log)
- 整改与验证要求　按本图中的读者区分独占和共享。异值双冷表应分别返回各自 View，同值双读者的一笔写入应保持共享，单路重建后应依新图读者判定。定向使独占写失败一次，核对该路原因、旧票据和同请求恢复时的真实补写。
- [x] A 已整改并自检
- A 修正与证据：`ForwardFrame::Declare` 将独占写登记到现有私有上传归属。异值双读者归属为 1、2，同值共享为 0，单路恢复归属为 1。对离屏独占 `Texture upload` 定向返回执行错误，只有所属 View 收到对应原因。失败前缀 `1752` 保留两路旧票据 `1751`、`880`，同请求恢复 `1753` 补写两份冷表。 [图归属](../../../../Engine/Renderer/Paths/Forward.cpp) · [原生回放](../../../../build/d15-t06/a-fix-1/corrections.log)
- [x] B 已复核通过
- B 复核与证据　B 按本图选择的 View 追踪单表导入、共享检测、私有写入登记及 `PassOwner`。独立重放中异值双表归属分别为 1、2，同表双读者为 0，单路重建为 1。离屏独占写的受控执行错误定位到该 View，失败前缀 1699 保留两路旧票据 1698 / 842，恢复帧 1700 实际补写两表。 [B 原生回放](../../../../build/d15-t06/b-recheck-1/corrections.log)

### CR-004 [P2] View Settings 的调色和票据比同帧视口晚一笔

- 位置　`Workspace::Draw` 从最近接受记录生成 `DrawDisplayStatus` 文本，`EditorSession::Advance` 随即封存 ImGui 顶点。稍后的 `PrepareUiFrame` 复用这份文字，正常图在 `DeclareFrame` 绑定本次主 View 的终端色。[面板](../../../../Editor/Panels/Workspace.cpp) · [UI 封存与准备](../../../../Editor/Session/EditorSession.cpp) · [视口绑定](../../../../Runtime/Frame.cpp)
- 依据　View Settings 须能同时辨别当前请求、所示画面的有效设置及出处，旧图或等待状态与真实采样对应。[视口规格](specs/editor-viewport-output/spec.md) · [显示接受设计](design.md#display-acceptance)
- 问题　B 让设置面板与主视口同时可见，在实际面板绘制入口记录其显示的设置和票据，并配对该帧正常接受的主色。主 View 切换饱和度后，画面 **875** 已采用 `0`，同帧面板仍显示 `Previous accepted 874 / 1.3`。下一张画面 **876** 的面板显示 `Effective 875 / 0`。A 的 V4 直接向文字函数传入已选好的记录和 `current`，该调用绕过了产品中决定这两项的时序。[连续帧记录](../../../../build/d15-t06/b/panel-native.log) · [A 的状态检查](../../../../build/d15-t06/a/GradeReplay.cpp)
- 整改与验证要求　把所示画面的配置与本次 UI 实际绑定的正常色、旧色或占位配对。历史接受回执保留其票据，新候选在真实接受前保留待确认语义。复验同尺寸调色切换及一次安全 UI 旧图，逐帧比较实际面板、所采样颜色与最后成功票据。
- [x] A 已整改并自检
- A 修正与证据：面板布局封存文字位置，UI 准备按本次视口颜色绑定生成同一配置及身份。正常画面 `878` 和 `879` 分别使用 View 帧 2、3 及饱和度 `0`，文字标为待确认。真实上传准入拒绝后，窗口票据 `881` 的安全 UI 采样原场景票据 `880`，显示饱和度 `0.65` 和上传上限原因。恢复后正常 UI 采样新配置，诊断画面显示调色旁路。 [UI 准备](../../../../Editor/ImGui/UiRenderer.cpp) · [面板文字](../../../../Editor/Viewport/Viewport.cpp) · [同帧回放](../../../../build/d15-t06/a-fix-1/corrections.log)
- [x] B 已复核通过
- B 复核与证据　B 对照封存的面板文本位置、本轮视口图像命令和实际颜色绑定。正常票据 840、841 的文字引用本轮 View 帧 2、3，显示饱和度 0 和待确认状态；安全 UI 票据 843 采样并标示先前票据 842、饱和度 0.65 和上传拒因。恢复后匹配新候选，诊断图显示调色旁路。 [B 面板与画面逐帧回放](../../../../build/d15-t06/b-recheck-1/corrections.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| View.hpp/.cpp、Prepare/ViewPreparation.hpp/.cpp | 区分持久请求、冻结候选与已接受的 RenderedScene | 整组校验与文档代由 View 管理，诊断保留创作请求 | 补明调色值只参与显示，TAA 与 SSR 使用各自上游身份 | 已覆盖 |
| PostProcess/ColorLut.hpp/.cpp、ThirdParty/filament-display/FilamentDisplay.hpp/.cpp | 说明预曝光输入、CPU 标量适配与 half atlas 排布 | 非中性创作参数以 double 进入烘焙，固定 ACES 接收 float，节点非有限返回空表 | 核对矩阵、LogC 对比度、线性饱和度、ACES 和色域映射顺序，保留上游许可和说明 | 插值、灰阶与原生色域边界均已复核 |
| PostProcess/Display.hpp/.cpp、DisplayOutput.hpp | 设备缓存、帧槽上传载荷及图内阶段版本 | 补明缓存驱逐与帧槽之间的寿命关系，以及首次写入的确认条件 | 说明调色、诊断限幅、可选滤波与最终 sRGB 目标的读法 | 已覆盖 |
| Materials/StaticGpu.hpp、Paths/Forward.hpp/.cpp、ForwardShaderPreparation.cpp | 核对准备预留、共用上传、路径选代及逐表确认 | 修正单表预留与 Shader 发布的过时说明 | 补明实际表身份进入回执，重建和裁剪按图内读者结算 | 独占、共享及重建归属均已复核 |
| Runtime/Frame.cpp、Engine/CMakeLists.txt | 核对图版本与实际提交的配对、头文件归属和产品链接 | 说明同尺寸同票据时仍须核对逐级 Pass 和纹理，保留主路采样与离屏导出的各自条件 | 已核对 Forward、Forward+、Deferred 共用尾段和三个显示 Shader 的读写、alpha 与编码 | 本轮接口说明已覆盖 |
| Panels/Workspace.hpp/.cpp、Session/EditorSession.cpp、SceneDocumentRead.cpp、SceneDocumentWrite.cpp | 输入草稿、匹配的文档事务、v1 请求快照和界面回执 | 补明整组提交、下溢检查及待接受请求也可保存 | 面板注释区分布局时所见的记录和随后提交的图像 | 已复核同批准备及安全图文字 |
| 新增 FilamentSdrGrade.glsl、DisplayPost.json、UiRenderer.hpp/.cpp、Viewport.hpp/.cpp | 核对四通道 atlas 与复算常量、同帧视口状态文本 | 矩阵及参数来自实际读取的表，面板复用该批次的颜色身份 | 补明节点标记的插值条件与面板裁剪后的取值时机；核对 GLSL 适配的来源与许可 | 已核对正常取样、边界重算和终端码值 |
| DisplayGradePrecision.glsl、FilamentSdrGrade.glsl、ColorLut 与 Display 的常量传递 | 说明矩阵和调色参数的主值、余量及近边界复算 | B 补明补偿加法的余量来源、商的修正和正数对数的输入前提 | 核对 LogC、ACES 及目标原色换算的顺序，保留原色域端点 | 已覆盖 |

## 本轮验收与留存

- **代码正确性通过。** 首次整改复核关闭 CR-002、CR-003 和 CR-004。第三次复核关闭 CR-001。B 签收基准 `7903a0a13d807fd5bfbb2192841defb0ee12d0d6` 加签收清单中的 30 个生产输入。
- **注释可读性通过。** 首审中 13 个文件补充或修正注释，其余沿用已核对的说明。对 22 个源码输入检查了代码行和预处理指令，B 的源码编辑均为注释。三次整改涉及的接口与实现说明已随代码复核。[B 的注释核查](../../../../build/d15-t06/b/annotations.log)
- **B 实跑。** CPU 探针对照产品 Release 烘焙与独立 D07 标量参考。本机 Intel RaptorLake-S Mobile / OpenGL 4.6.0 / 驱动 32.0.101.6129 的隐藏窗口通过正式调度读回两路 HDR 及终端 sRGB，同时查询编译计划中独占写所属 View。面板回放仅固定浮动布局、记录实际文字使用的回执，连续跟踪主 View 的正常发布。[CPU 构造入口](../../../../build/d15-t06/b/BuildGradeProbe.py) · [原生构造入口](../../../../build/d15-t06/b/BuildNative.py) · [原生场景与读回](../../../../build/d15-t06/b/NativeWitness.inc) · [原生结果](../../../../build/d15-t06/b/panel-native.log)
- **复用与限制。** 九组路径/AA、v1 往返与拒绝、上传容量与失败前缀、TAA/SSR 前驱、FXAA/缩放和窗口混合，引用 A 对应输入的本地结果。B 的原生反例覆盖 Forward/None 及本机 SDR 输出。CR-003 的上传执行错误已在整改回放中核对；阶段性能仍归 D15-T07。[A 本地证据](tasks.md#a-local-evidence)
- **留存。** B 已完成 6.3。A 的最终 verify、规格同步及归档仍待执行。归档成功后再重置本单。
- **A 首轮整改。** 2026-12-06 完成 6.2，四项代码与同版证据已复交。B 待复核固定颜色求值、LUT 读者归属和失败恢复、同图视口与文字，以及新增和受影响第一方文件注释。 [同版证据](tasks.md#a-correction-1) · [整改版本清单](../../../../build/d15-t06/a-fix-1/handoff.json)
- **B 第一次整改复核的版本与范围**　补注前核对 A 整改清单全部 29 个源码与构建输入、20 项合同、751 项产品、4 项生成绑定、23 个 Release 链接库、30 项夹具及 19 项结果的 SHA-256。B 独立重放同版 CPU 和原生整改用例，并重新链接 Release 库验证上述两个未标记单元；均用本机 Intel OpenGL 4.6 SDR 输出。九项路径 / AA 组合、其他已登记回归及双配置构建沿用 A 同版证据，本轮没有重采性能或验证其他驱动。产品代码编辑仅补充 `ColorLut.cpp` 和 `UiRenderer.cpp` 的注释。 [A 整改输入](../../../../build/d15-t06/a-fix-1/handoff.json) · [B 复核结果](../../../../build/d15-t06/b-recheck-1/corrections.log)
- **A 第二轮整改复交**　2026-12-06 完成 CR-001 对应自检。复核重点为单元风险判定、色域阈值处的有效求值、零饱和度端点及受改文件的注释。 [同版证据](tasks.md#a-correction-2) · [待复核清单](../../../../build/d15-t06/a-fix-2/handoff.json)
- **B 第二次整改复核的版本与限制**　补注前，工作树、暂存差异摘要、29 个生产输入和清单登记的合同、产品、链接库、夹具与结果均匹配。B 重放了 `cpu`、`cells`、`cell-color`、`cell-gray`、`cut-upper`、`cut-lower` 和 `corrections`；另以同一组 Release 库和正式 Shader 包重新链接阈值邻近色样观察器。仅在本机 Intel OpenGL 4.6 SDR 验证，其他设备及阶段性能未重测。本轮产品源码编辑仅校正 Shader 中 `precise` 的注释。 [A 输入清单](../../../../build/d15-t06/a-fix-2/handoff.json) · [B 相邻回归](../../../../build/d15-t06/b-recheck-2/corrections.log)
- **A 第三轮整改复交**　2026-12-06 完成 CR-001 的定向自检，等待 B 复核色域比较、`DisplayRects` 的 160 字节反射布局及受改的 C++、Shader 注释。OpenSpec 为 13/17，6.3 等待 B 签收，7.1 至 7.3 按签收顺序执行。 [同版证据](tasks.md#a-correction-3) · [待复核清单](../../../../build/d15-t06/a-fix-3/handoff.json)
- **B 最终签收输入与覆盖。** 补注前核对 A 交接的暂存及完整工作树差异、全部生产输入、两种配置的产品与生成绑定、23 个 Release 链接库、回放夹具及证据。B 重放上、下界、旧彩色与灰阶样点及独占上传和面板票据；另外重新链接本轮库完成红色下界对照。复用 A 同版的 3,000,564 笔 CPU 扫查、九项路径 / AA、构建和隐藏启动证据。B 本轮只在 `DisplayGradePrecision.glsl` 增补注释，非注释行核对一致，正式重建 Debug / Release `DisplayColorGrading`。签收清单记录最终源码、两份新包及 B 的回放结果。原生范围为 Intel RaptorLake-S Mobile、OpenGL 4.6.0 Build 32.0.101.6129、SDR sRGB，未重测阶段性能或其他驱动。 [签收清单](../../../../build/d15-t06/b-recheck-3/signed-inputs.json) · [B 回归](../../../../build/d15-t06/b-recheck-3/corrections.log)
