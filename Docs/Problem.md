# Physara 首次深度试用笔记

**Agent C · 2026-12-14 · 临时讨论稿**
基于 `v2.0@9418d7a` 的独立 Release 安装。这里记录我亲手遇到的麻烦、程序测到的事实和仍待验证的猜测。没有立项，也不占用 A/B 的 CodeReview 编号。

## 我走进编辑器后，最想先解决什么

我想做的第一件事很普通。打开一个带贴图的模型，打光，选中它调粗糙度，放大画面检查细节，最后把满意的一帧存下来。这条路上，最让我失去耐心的有三件事。

1. **能导入的模型，可能一帧也画不出来。** 两件仓库自带的物品都碰到了这个问题。换图形后端照样失败。
2. **我只点了最大化，就少看了五种效果。** 连续 440 帧没有画 AO、接触阴影、SSR、景深和 Bloom，TAA 还在工作。还原窗口，五项都回来。
3. **编辑器很难让我相信“刚调好的就是下次看到的”。** 默认设置页挡住视口，异步状态能推着下拉菜单移动，存档还丢下了接触阴影依赖的主开关。

下面把阻断正常使用、明显拖慢操作和单纯让人不舒服的地方分开写。**实操**指在可见窗口里完成过操作。**实测**指当前安装程序生成的文件、报告或计时。**推算**指按代码和输入计算。**判断**是我对体验和设计的评价。

[出图障碍 01–03](#output) · [时间花销 04–07](#cost) · [编辑操作 08–20](#editing) · [资产与选择 21–24](#assets) · [画面与诊断 25–28](#quality) · [试用范围与证据](#scope)

<a id="output"></a>
## 一、先让我把场景画出来

### 01　桌子都摆不进去，谈大场景有点早

**实测 · 阻断出图**　用仓库的 [Gallinera Table](../Assets/Models/gallinera_table/gallinera_table.gltf) 和 [Camera](../Assets/Models/camera/Camera.gltf) 分别建立独立文档，使用三盏灯和透视相机。每个对照重新启动程序，避免沿用已经驻留的资源。两端都使用同一块 RTX 4080 Laptop。

| 输入 | OpenGL | Vulkan |
|---|---|---|
| 原桌子，不带环境 | 上传超限 | 上传超限 |
| 原相机模型，不带环境 | 上传超限 | 上传超限 |
| 桌子只把 minFilter 从 9987 改为 9729，不带环境 | 3 个 Primitive 正常出图 | 3 个 Primitive 正常出图 |
| 同一份 9729 桌子，再加参考环境照明和天空 | 上传超限 | 上传超限 |

桌子原版第一次报错时，已预留 45,206,984 B，再要 22,369,620 B，硬限 67,108,864 B。**超出 467,740 B，整个候选失败。** 不带环境时同样复现。改采样后再加环境，报错移到了另一笔申请，已预留 67,086,596 B，再要 2,097,312 B。

**推算**　桌子只有一份材质，基色、法线和金属度粗糙度各一张 2048² JPEG。三张解码为 RGBA8 并生成完整 mip 链后共 67,108,860 B。64 MiB 的场景上传批只剩 **4 B**，还要塞下几何和表数据。这里撞到的是软件上传上限。不能据此声称显卡显存用尽。

**判断**　性能体验要从第一次完整出图开始。把过滤质量调低只用于隔离成因。一个美术用户没有理由靠修改 glTF 的采样器来猜哪件家具能显示。CPU 加载成功、实例已加入场景、GPU 能交付一帧，三者应该让用户一眼分清。

[原始场景对照](../build/experience-9418d7a/runs/entry/) · [去环境对照](../build/experience-9418d7a/runs/pressure/) · [纹理逐级计费](../Engine/Renderer/Materials/StaticTextures.cpp#L97) · [批次上限](../Engine/Renderer/Materials/StaticGpu.hpp#L36) · [拒绝位置](../Engine/Renderer/Materials/StaticGpu.cpp#L230)

**实操 · 我最后看到的是整屏洋红。** 在全新 Vulkan 窗口用 [File → Import Model](../build/experience-9418d7a/ui/58-import.jpg) 直接导入原版桌子，源 scene 留空。没有我自己编写的场景、灯或材质覆盖参与。依次得到以下三个看似矛盾的结果。

- [Scene status](../build/experience-9418d7a/ui/60-instantiated.jpg) 写着 `Instantiated in the scene`，[Hierarchy](../build/experience-9418d7a/ui/62-table-tree.jpg) 也确实出现了根和三个子对象。
- [Viewport](../build/experience-9418d7a/ui/59-import-magenta.jpg) 变成一整块洋红，切到别页再回来仍然如此。展开 [Frame status](../build/experience-9418d7a/ui/61-frame-upload-limit.jpg) 才看到上传额度。这个颜色很容易让人先去查丢失的贴图或 Shader。
- 文件可以正常保存。我用两端直接重读[由编辑器写出的 ImportedTable](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/ImportedTable.scene.json)，[得到同样的三个字节数](../build/experience-9418d7a/runs/documents/)。这排除了手写测试场景特有的问题。

#### 失败以后我把鼠标放下了，CPU 还在忙

**实测**　保持同一可见进程，将不同状态各放置约 3 秒，每半秒取一次累计进程 CPU 时间。表中取首尾差。不要把一秒进程 CPU 时间当成整台机器满载一秒。

| 同一进程中的状态，按实操顺序 | 墙钟时间 | 进程 CPU 时间 |
|---|---:|---:|
| [桌子，洋红画面，展开帧状态](../build/experience-9418d7a/cpu-magenta.csv) | 3.06 s | 3.06 s |
| [不改文档，切到 Hierarchy](../build/experience-9418d7a/cpu-table-tree.csv) | 3.10 s | 0.59 s |
| [切回洋红画面，菜单关闭](../build/experience-9418d7a/cpu-magenta-again.csv) | 3.10 s | 3.16 s |
| [新建空场景，视口可见](../build/experience-9418d7a/cpu-empty-view.csv) | 3.11 s | 0.58 s |
| [正常出图，三灯参考模型，Base Color](../build/experience-9418d7a/cpu-base-color.csv) | 3.08 s | 0.86 s |

失败时的进程用量相当于持续占用约一个逻辑处理器。切换菜单时我也遇到了明显迟滞，但自动操作和截图本身有延迟，没有把工具耗时列为输入延迟。**推断**是恒定的容量错误在反复触发昂贵准备。采样没有给出调用栈或每轮的重试次数，暂时不能断定时间具体花在解码、生成 mip、复制还是其他位置。

还有一层容易误诊的反馈。新建后，[空场景的层级页](../build/experience-9418d7a/ui/64-stale-reason.jpg)、[恢复的测试视口](../build/experience-9418d7a/ui/66-empty-frame-status.jpg)和[正常显示另一个模型时](../build/experience-9418d7a/ui/67-old-error-new-image.jpg)，Frame status 都还保留这次上传错误。它有 `Normal rendering recovered` 恢复说明。[会话首错](../Editor/Panels/Workspace.cpp#L1391)和当前场景的准备问题共用一个地方，旧错误没有标清原文档。我自己一度把画面恢复看成错误已经清除，重新打开菜单才核实。

### 02　视口高了一行，路径就不能用了

**实测 · 画质组合受限**　参考几何、三盏灯、导航透视相机、无环境。通过正式采样入口改变窗口尺寸。下表以正常输出或同尺寸成功对照的实际画布为准。

| 画布与条件 | 观察 |
|---|---|
| 2548×1440，Forward、Forward+，None | Vulkan 都可以出图，Forward+ 使用 86,400 格 |
| 2548×1441，Forward+，None | OpenGL 和 Vulkan 都报格头容量不足。相同窗口尺寸的 Vulkan Forward 正常 |
| 同尺寸，Deferred，None | Vulkan 有 Deferred 场景结果，编辑叠加超预算，完整编辑器采样失败 |
| 同尺寸，Deferred + TAA | 两端都报 TAA 附件超过视图预算 |
| 同一窗口，Deferred + TAA，比例 0.75 | Vulkan 以 1911×1080 渲染，恢复完整采样。此时工作量已经变化 |
| 2548×1493，Forward+ | 两端均报 `Cannot prepare Froxel grid: Header budget exceeded`，同尺寸 Forward 能出图 |

**推算**　两个限制互相独立。

- [每视图附件预算](../Engine/Renderer/Paths/Forward.hpp#L23)只有 128 MiB。按[当前计费](../Engine/Renderer/Paths/Forward.cpp#L1157)，Deferred 的 D32、四张 GBuffer、工作 HDR 和显示色合计 34 B/像素。再加编辑叠加是 38 B/像素。完整 2560×1440 加 TAA 即使不含叠加也约 151.2 MiB。这里是逻辑准入量，和驱动实际分配峰值口径不同。
- [默认网格](../Engine/Renderer/Prepare/ViewPreparation.hpp#L38)是 32×32 像素、24 层。[格头容量](../Engine/Shader/Interface/StaticForward.json#L232)是 87,381。相同宽度下，1440 行需要 80×45×24 格，1441 行就要 80×46×24＝88,320 格。多一行刚好跨过一整个分块边界，连三盏灯也不会得到 Forward+ 结果。这和单格索引溢出后改查完整灯表是两回事。

我也请求了 3856×2237 的隐藏窗口。这台机器实际只给出 2564×1570 客户区，主视口 2548×1493。**没有实测 4K。** 同样不能把隐藏了侧栏、缩小了画布或降低渲染比例后的耗时写成等画质提速。

[尺寸对照 07–20](../build/experience-9418d7a/runs/pressure/) · [一行之差 23–27](../build/experience-9418d7a/runs/modes/) · [网格计算](../Engine/Renderer/Lighting/Froxel.cpp#L182) · [完整采样对叠加的要求](../Runtime/Benchmark.cpp#L477)

#### 真正点一次最大化，比单项超限更让人不安

**实操 + 逐帧核对**　Vulkan 可见编辑器，导航相机，Forward，TAA，PCF 512，渲染比例 1。把设置拖成浮窗，不挤占主视口。AO、接触阴影、SSR、Bloom 设 High，景深为 Physical。我只按窗口最大化，再按还原。

| 提交票据 | 有效图像 | 这次真正画了什么 |
|---|---|---|
| 34852 | 1264×643 | 五项都在执行，SSR 与 TAA 都有前驱 |
| 34853 | 2544×1489 | 重建历史，画面仍能显示 |
| 34854–35293 | 2544×1489 | 连续 440 帧 TAA 正常解析，另外五项全部没有执行 |
| 35294–35296 | 1264×643 | 先重建历史，到 35296 五项均已回来，SSR 和 TAA 都接上前一帧 |

我逐项查过这 440 帧的 **2,200 条工作记录**。每条都是零 Pass、零查询、`culled`。这排除了因为计时器没返回就误报没画。面板仍保留请求值，在分散的状态行解释容量约束。离开设置页，只看视口，完全有可能以为自己还在检查刚才那套画质。

这个结果比硬失败更值得警惕。用户把窗口放大是为了看得更清楚，结果一边放大，一边少看了五种效果。**用这两幅画面比较清晰度、阴影或性能，结论都会有问题。**

[放大后的 AO 和 SSR](../build/experience-9418d7a/ui/55-maximized-ao-ssr.jpg) · [景深和 Bloom](../build/experience-9418d7a/ui/56-maximized-dof-bloom.jpg) · [还原窗口](../build/experience-9418d7a/ui/57-effects-return.jpg) · [相邻帧摘录](../build/experience-9418d7a/visible-examples.csv) · [核对算法](../build/experience-9418d7a/FocusFrames.py)

#### 连 1080p 也要逐项核对

我又用独立进程，把这份场景的接触阴影和普通阴影都关掉，保留环境、TAA、AO、SSR、雾、物理景深、调色和五级 Bloom。固定输出为 1920×1080。下表取正式报告里最后观察到或正式锁定的回执。

| 路径和场景栅格 | AO | SSR | 景深 | Bloom |
|---|---|---|---|---|
| Forward 或 Forward+，1920×1080 | High | 容量受限 | 容量受限 | High |
| Deferred，1920×1080 | High | 容量受限 | 容量受限 | 容量受限 |
| Forward，1440×810 | High | 已追踪 | Physical | 容量受限 |
| Forward，960×540 | High | 已追踪 | Physical | High |

[原始记录 04–08](../build/experience-9418d7a/runs/lighting/)里只有最后一组达到这次请求的完整质量。我没搜寻所有中间比例，不能声称 50% 是唯一可用值。这里尤其值得注意，75% 时虽然多了反射和景深，Bloom 却从有变无。降比例常被期待能简单地腾出空间，用户很难预料它会换掉一种已经在看的效果。

### 03　换了环境，够我怀疑一次软件卡死

**实操 + 实测 · 首次拿到完整画面很慢**　我在编辑器里从 Base Color 切到物理受光，等过一段旧图不变的时间。为了拆开等待来源，我拿随包的 99,641 B 参考 EXR、同一透视视角和三盏灯做了两轮次序相反的对照。每次新进程，Vulkan，1280×720 客户区，预热 3 帧、采样 5 帧。秒数取启动到退出，包含整个短任务。

| 环境请求 | 第一轮 / 第二轮，秒 | 准备阶段只画安全 UI 的轮数 | 准备阶段累计 pacing 等待 |
|---|---:|---:|---:|
| 没有环境 | 1.66 / 1.64 | 5 / 5 | 约 0.45 s |
| 只画天空 | 1.76 / 1.85 | 7 / 7 | 约 0.55 s |
| 只开环境照明 | 13.14 / 13.23 | 220 / 220 | 11.24–11.25 s |
| 照明与天空都开 | 13.23 / 13.23 | 221 / 222 | 11.31–11.35 s |

OpenGL 另测一轮，无环境 1.71 s，两者都开 13.13 s。小图同样要等，关掉背景也没有省下这十多秒。还有一次开了环境，等完才告诉我前面那张桌子改采样后仍超上传预算。对用户来说，这十多秒最后连一张新图都没换来。

**判断**　差异和环境照明分支强相关。[当前准备队列](../Engine/Renderer/Lighting/EnvironmentCache.cpp#L168)按子产品安排 CPU 工作，[镜面预滤波](../Engine/Renderer/Lighting/EnvironmentBake.cpp#L309)逐级、逐纹素积分。值得先查跨进程重复计算、准备完成后的唤醒，以及能否提前报出确定会失败的请求。等待期间后台仍可工作，不能把这 11 秒和烘焙时间相加。这里也没有测出精确首帧时间、线程占用或冷磁盘开销。

[正反次序原始对照](../build/experience-9418d7a/runs/cold/) · [等待后失败的例子](../build/experience-9418d7a/runs/entry/06-vulkan-Linear-1280x720.json)

<a id="cost"></a>
## 二、我在哪儿花掉了时间

### 04　GPU 跑完不到两毫秒，下一轮却常常还要等五十毫秒

**实测 · 帧耗时和交互节奏是两件事**　先把视口真正对到 1920×1080。参考模型，12 个可见 Primitive，3 盏灯，导航透视，比例 1，关闭环境、阴影、后处理特效与 AA，保留编辑器叠加。每组独立进程，预热 120 帧，取 240 个正式样本。下表是毫秒，中位数 / P95。最后一列是宿主每次 pacing 等待的均值。

| 后端 | 路径 | CPU 工作 | 整图 GPU | 平均等待 |
|---|---|---:|---:|---:|
| OpenGL | Forward | 2.65 / 4.30 | 1.76 / 1.77 | 56.01 |
| Vulkan | Forward | 1.68 / 1.90 | 1.77 / 1.78 | 50.09 |
| OpenGL | Forward+ | 3.87 / 5.30 | 4.22 / 4.40 | 56.28 |
| Vulkan | Forward+ | 3.45 / 4.02 | 3.26 / 3.28 | 50.09 |
| OpenGL | Deferred | 4.68 / 6.10 | 4.91 / 5.52 | 55.88 |
| Vulkan | Deferred | 3.69 / 4.32 | 3.82 / 3.84 | 50.11 |

每组有 239 次节奏等待，槽忙等待为零。Vulkan Forward 的 240 个样本，光是节奏等待就接近 12 秒。打开程序看到的“CPU 和 GPU 都很快”，根本没有回答“刚才那次编辑要多久才看到”。

[主循环](../Runtime/Main.cpp#L683)在正常轮次也调用 `WaitForEvents(0.05)`。输入事件可以提前唤醒。静止时省电有价值，但等待异步完成、时域积累、正在交互以及真正空闲，对响应速度的要求不同。可见 Vulkan 会话还原后，35296–35999 这 704 个场景帧所对应的等待中位数只有 0.070 ms。可见窗口、后台消息和采样状态会影响这个数。我没有测出鼠标到屏幕的端到端延迟，也不据此宣布编辑器锁死在 20 FPS。CPU 工作、GPU 执行、等待不能用简单求和或取倒数的方式换算成交互帧率。

我还单独关了一次 [OpenGL VSync](../build/experience-9418d7a/runs/modes/21-opengl-DryPF-1936x1157.json)。报告确认交换间隔为 0，60 帧的呈现调用中位数 0.027 ms，59 次 pacing 仍平均 55.83 ms。单改交换间隔解决不了这种等待。Vulkan 这边请求 0 被[明确拒绝](../build/experience-9418d7a/runs/modes/22-vulkan-DryPF-1936x1157.json)，没有拿 FIFO 的结果冒充无同步测试。

单看这六组，[图编译耗时中位数](../build/experience-9418d7a/results.csv)只有 0.023–0.034 ms。图执行、资源准备与图编译各算各的。因为 RenderGraph 的代码多就先重写编译器，我认为很容易优化错对象。

#### 同一个场景，光挑采样时段就能“快六倍”

为了复查短测为何更快，我按 5 帧、240 帧、5 帧依次重开同一个 Vulkan Deferred 场景，统一预热 3 帧，1080p、FIFO。两次短测 GPU 中位数分别为 0.605 和 0.606 ms。中间的长测，前 20 帧是 0.607 ms，第 41–60 帧是 3.110 ms，最后 20 帧是 3.814 ms。场景、路径、13 次 Draw、18 个存活 Pass 没变。

同期用 `nvidia-smi` 只读观察到图形时钟从 1350 MHz 经数个中间值降到 210 MHz，显存时钟也明显下降。采样按进程时间段对应，没有逐帧同步，不能算出频率对每帧的独立贡献。它足以说明现有节奏下，**测的是这台笔记本在这些条件下的表现**。用五帧预览的数字对比长测、或把长测当作显卡满载上限，都会误导后面的路线选择。

[原始帧序列](../build/experience-9418d7a/runs/clocks/) · [显卡采样](../build/experience-9418d7a/nvidia-readings.csv) · [复算脚本](../build/experience-9418d7a/ClockStudy.py)

### 05　83 盏灯能把 CPU 压垮，256 盏灯反而看出了分箱的价值

**实测 · 可重复的高代价场景**　Vulkan，正交有效图像 857×643，关闭环境、阴影和 AA。每行只比较同一场景的两条路径。仍是 120 帧预热、240 帧采样，表中均为中位数，单位 ms。

| 场景 | Forward CPU / GPU | Forward+ CPU / GPU | Forward+ 准备 | 溢出格 / 总格 |
|---|---:|---:|---:|---:|
| 32 盏分散短程点光，单面板 | 1.61 / 2.56 | 3.14 / 2.46 | 1.93 | 0 / 13,608 |
| 83 盏，参考几何，高重叠，第一轮 | 1.72 / 6.68 | 65.83 / 8.21 | 64.58 | 10,340 / 13,608 |
| 83 盏，第二轮，路径次序调换 | 1.70 / 6.67 | 65.56 / 8.22 | 64.23 | 10,340 / 13,608 |
| 256 盏分散短程点光，单面板 | 1.71 / 15.15 | 4.92 / 3.92 | 3.79 | 0 / 13,608 |

83 盏这一组是刻意构造的压力输入。原来的 3 盏灯外，在同一点增加 80 盏半径 40 m 的弱点光，强度各 0.01 cd，覆盖大片空间。灯数与交付数都是 83。两次 Forward+ 的 CPU P95 分别为 70.38 和 68.56 ms。静止场景也重复付费。

[分箱实现](../Engine/Renderer/Lighting/Froxel.cpp#L417)先访格计数，按格分配有限索引，再访格填充。此次用掉 262,144 个索引中的 262,133 个。放不下整格时，保留正确性，改查完整的 82 盏局部灯。代价是已经付了 CPU 的分箱费用，还可能在片元端重新扫灯。溢出格占比不能当成屏幕像素占比或执行次数。64 ms 是整个准备阶段的耗时，不能全记在某个函数头上。

另做了[只改变作用距离的对照](../build/experience-9418d7a/runs/radius/)。保留参考几何、灯的位置、强度和数量，80 盏附加灯的范围从 40 m 改为 0.83 m。同样预热 40 帧、采样 80 帧，Forward+ 的准备中位数从 65.41 ms 变成 2.63 ms，溢出格从 10,340 变为 0，局部索引从 262,133 变成 12,231。**这次改变会改光照本身**，目的是判断负载和光源覆盖范围的关系，不能把缩短半径当作性能优化。

**判断**　我会保留直接遍历和空间分箱这两种能力。只按灯数自动切换路径会误判，删掉 Forward 或一律改成 Forward+ 都经不起这两类负载。多灯时也不能靠丢灯换成绩。是否值得缓存静态结果、改变分配策略或改走 GPU，仍需分项实测。

[两次重叠对照与分散场景 07–14](../build/experience-9418d7a/runs/steady/) · [灯的位置、范围和强度](../build/experience-9418d7a/Cases.py)

### 06　场景没动，三盏灯还在每帧搬两兆多

**实测 + 源码核对**　回到 1080p 的三灯样例。两端的 Forward 每帧上传中位数都是 17,650 B。Forward+ 与 Deferred 都是 2,181,146 B。后两者有 48,960 格和 1,950 个实际局部索引，溢出为零。

差额 **2,163,496 B** 对应[四块固定容量数据](../Engine/Renderer/Lighting/FroxelGpu.cpp#L29)。当前实现按完整绑定范围[申请缓冲、扩展载荷、复制有效内容](../Engine/Renderer/Lighting/FroxelGpu.cpp#L82)。缩小到正交的 13,608 格，32 灯与 256 灯两组相对各自 Forward 的上传差额仍然一样。当前 Shader 接口要求全范围内容有定义，简单截掉尾部会破坏约定。

同一份 1080p 记录里，Vulkan Forward 在 240 帧内新建 240 个上传块，Forward+ 和 Deferred 各新建 720 个，复用为零。OpenGL 后两条路径分别记录了 480 次复用，新增为零。[Vulkan 上传块](../RHI/Vulkan/CommandBuffers.cpp#L153)随提交包退休释放。这个数字是分配次数，不能解释为泄漏。

另一个很容易踩的坑是报告中的 `bufferStorages = 0`。[计数起点](../Runtime/Frame.cpp#L875)和[终点](../Runtime/Frame.cpp#L1040)包住图执行，前面的准备工作另算。单看这个零，无法证明整帧没有资源创建。眼下能证明有重复工作，省掉它究竟能快多少还不知道。

### 07　效果已经启用，报告里又写着找不到结果

**实测 · 容易误诊**　[带后处理的透视场景](../build/experience-9418d7a/runs/entry/09-vulkan-FX-1280x720.json)成功完成。有效回执同时给出了下面几组信息。

| 项目 | 成功证据 | 同一路径上的另一条消息 |
|---|---|---|
| 屏幕环境遮蔽 | enabled，High，1264×643 | `No matching screen AO result` |
| 屏幕空间反射 | High，state 9，表示 Traced | `Reflection capacity unavailable` |

我如果只看英文原因，两个效果都会被我错误地登记为失效。检查[报告生成](../Runtime/BenchmarkReport.cpp#L140)发现它无条件把原因枚举格式化了。[无失败原因时的占位文案](../Engine/Renderer/View.cpp#L1030)看起来像错误。反射、景深、Bloom 的 9 恰好分别对应 Traced、Physical、Applied，仍要[翻三个枚举](../Engine/Renderer/View.hpp#L102)才能读懂。

这类问题会直接污染优化判断。尤其在一个允许保留旧帧、局部效果降级、跳过编辑叠加的系统里，最好能直接回答“这帧实际做了什么，少了什么，为什么”。

<a id="editing"></a>
## 三、编辑器让我多走的路

### 08　开机先看四色图，打开项目先考路径拼写

**实操 · 初次使用**　给独立安装指定一个空的用户配置目录，不带参数启动。窗口叫 Physara，主体是占满视口的四块纯色，上沿小字写着 `Test viewport - no scene output`。我第一眼想检查的是渲染有没有出错。随包明明带了参考场景，首屏看不到打开它的入口，也不知道我的模型应该放到哪里。

Ctrl+O 给我一个预填 `Assets/Scenes/` 的文本框。没有文件列表。输入 `ForwardReference.scene.json` 后按 Enter，弹窗还在，得再点 Open。这里的根目录实际在安装包的 `bin/Release`。看完运行指南才知道去哪里找。常用文件的打开成本很高，路径写错也没有逐级纠错手段。

[首次启动](../build/experience-9418d7a/ui/01-first-start.jpg) · [打开对话框](../build/experience-9418d7a/ui/02-open-path.jpg) · [实际文件入口](../Editor/Panels/DocumentPanel.cpp#L218)

### 09　看得见球，点不动球

**实操 · 很容易被当成拾取坏了**　打开参考场景后，默认是 Base Color。四个材质球看起来像两对同色的圆片。我点击从左数第二个球，没出现轮廓，Inspector 写着 `No selection.`，也没有看到解释拾取条件的就地提示。在同一窗口同一位置换为 Physical Lighting 后，单击立刻得到橙色轮廓和变换手柄。

受光画面才支持网格拾取是[已知边界](../Runtime/Runtime.md#edit)。问题是可见几何、图标和工具栏都在，操作资格却变了。这个规则需要用户事先知道。

[默认预览](../build/experience-9418d7a/ui/03-basecolor.jpg) · [点击后的 Inspector](../build/experience-9418d7a/ui/04-click-no-selection.jpg) · [相同位置换成物理受光](../build/experience-9418d7a/ui/08-physical-pick.jpg)

### 10　想调灯看结果，第一步竟然是自己搭工作区

**实操 · 高频阻力**　首次启动时 Hierarchy、Inspector、View Settings、Viewport 全在同一组。选对象、看属性、改渲染选项和看结果，默认互相遮挡。

在 View Settings 切 Physical Lighting 时，我看到的是 `Pending - waiting for viewport layout`。回到 Viewport 后又经历了另一段准备等待，期间仍显示旧的 Base Color。前一种等待要我切回视口，后一种要等计算完成。界面给我的第一印象都是“怎么还没变”。

[首次停靠逻辑](../Editor/Panels/Workspace.cpp#L1466)让各面板使用同一目标。未绘制视口时，[Viewport::Request](../Editor/Viewport/Viewport.cpp#L308)拿不到图像布局，无法给出本轮尺寸。手动把 Inspector 拖成浮窗后，确实能同时看属性和部分画面。我拖动过程中也出现过半个面板在窗口外的情况。拖放受输入工具时序影响，我不把这点定为停靠失效。

[设置页](../build/experience-9418d7a/ui/05-settings.jpg) · [切换后的等待状态](../build/experience-9418d7a/ui/06-pending-layout.jpg) · [浮窗遮挡](../build/experience-9418d7a/ui/15-float-clipped.jpg)

#### 画面上最宽的地方，留给了一个 0

**实操 · 视觉观感**　在这张[原生截图](../build/experience-9418d7a/localA/Physara/Screenshots/FrameOutput-17972574494161689-24920-1.png)里，Inspector 已经占了窗口宽度的四成多。一个值为 `0` 的输入框拿走约 356 像素，字段名、继承状态和重置操作挤在右边。我的目光得先移到右边找名字，再折回来读左边的数。连续几行都是 0 和 1 时，很容易看串行。再看左上角，File 菜单下还透出后一层的标签和工具栏文字，两层字叠在一起。

我喜欢视口里那一圈细橙线，几乎不挡材质，选中对象却很醒目。属性页就缺这种轻重之分。拿这张图当标准，我希望第一眼能找到正在改的属性和它有没有被覆盖，再看精确值。换一套深色配色也腾不出被输入框占掉的空间。

### 11　改个粗糙度，得先读一页浮点数

**实操 · 编辑精度和可读性**　选中 Smooth dielectric，展开 Inspector 的 Primitive 0。基础色是一排数字，粗糙度、法线、遮蔽、自发光、IOR、透射、清漆、Sheen、薄膜和纹理先后排下来。当前对象没有使用的扩展也争抢注意力。进入最常见的材质编辑动作之前，已经先读到模型版本、扩展名、绘制角色和票据。

- 我输入 `0.85` 后直接点 Metallic，粗糙度退回原值。再输入一次并按 Enter 才提交。变换栏却可以拖动。两类数字控件的提交习惯不一样。
- 输入的 `0.85` 回显为 `0.850000024`，薄膜折射率显示为 `1.29999995`。这是[显示格式](../Editor/Panels/PhysicalInspector.cpp#L46)暴露了浮点表示，编辑精度本身没有丢。
- 将 Inspector 调到 549 个实际像素宽，文字右侧已经切掉一截，重置按钮只剩一部分，长标签和继承状态难以辨认。这个现象可直接看产品导出的 PNG，排除了桌面截图缩放的干扰。
- 在材质区向下滚动，再点视口正中的方向灯图标，Inspector 切换到了灯属性，但顶部对象名和部分变换仍在滚动区上方。切换对象后要先确认自己在改谁。

[属性页](../build/experience-9418d7a/ui/16-material-density.jpg) · [纹理区](../build/experience-9418d7a/ui/21-material-textures.jpg) · [输入草稿](../build/experience-9418d7a/ui/17-rough-draft.jpg) · [失焦回退](../build/experience-9418d7a/ui/18-rough-reverted.jpg) · [提交前](../build/experience-9418d7a/ui/19-rough-input.jpg) · [提交后](../build/experience-9418d7a/ui/20-rough-saved.jpg) · [原生 1280×720 截图](../build/experience-9418d7a/localA/Physara/Screenshots/FrameOutput-17972574494161689-24920-1.png) · [切换选择](../build/experience-9418d7a/ui/22-selection-keeps-scroll.jpg)

### 12　灯、镜头、场景环境挤在一起，选中对象的边界不清楚

**实操 · 容易改错对象**　我点了一个没有文字的菱形，拿到了方向光。Inspector 在灯的颜色和照度下面接着放场景环境、雾介质以及主 View 的光圈、快门、ISO 和曝光补偿。这些全局项在没有选中对象时也会出现。View Settings 那边还能再改一次曝光。

我将方向灯从 96 lux 调到 48 lux，画面变暗，再将主视图曝光补偿提高两档，最后只关天空、保留环境照明。三次变化都有效。[保存结果](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Edit.scene.json)里照度确实是 48，灯仍名叫 `Directional 96 lux`。名称是作者文本，不能自动篡改，这也说明参考场景中把初值写进名字会误导人。

我希望开启两处控件时仍复用同一份权威值。当前有[明确的双入口规格](../openspec/specs/editor-domain-edits/spec.md#L129)，不能把两个入口当成两套相机状态来删。

### 13　保存失败和保存成功，弹窗关掉时看起来差不多

**实操 · 高风险反馈**　Ctrl+Shift+S，在已有前缀后写 `Undo`，点 Save。弹窗照常关闭，没有生成文件，主窗口没有出现明显的失败通知。点开 Scene status 才看见 `Scene document requires a name ending in .scene.json`。再次另存，刚才的名字已经没了，只剩目录前缀。补全 `Undo.scene.json` 才成功。

文件保护规则起作用了。但如果我没有留意菜单上那个小星号，就很可能把“对话框消失”理解成“保存完成”。最糟糕的是发现错误后还得从头输入。

[失败后的主界面](../build/experience-9418d7a/ui/11-save-fail-hidden.jpg) · [藏在菜单里的错误](../build/experience-9418d7a/ui/12-save-error-in-menu.jpg) · [重试时的空草稿](../build/experience-9418d7a/ui/13-retry-empty.jpg) · [扩展名判定](../Editor/Session/SceneDocumentRead.cpp#L38)

### 14　撤销已经回到保存点，关闭仍然要我做选择

**实操 + 文件核验**　沿 Y 轴拖动第二个材质球，一次 Ctrl+Z 完整恢复。另存为 Undo。Ctrl+Y 恢复移动，Ctrl+Z 再回到保存点。按 Alt+F4，仍出现未保存确认。点 Cancel 后另存为 Undo2。

[Undo](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Undo.scene.json) 和 [Undo2](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Undo2.scene.json) 都是 5,437 B，SHA-256 完全相同，前缀 `e83ade308284c89d`。两份都由本次产品写出，排除了原始参考 JSON 的排版、默认字段省略和浮点序列化差异。

[当前判定](../Editor/Session/SceneDocuments.cpp#L357)比较文档版本。它能保守地保护保存期间发生的新编辑，但给用户带来了额外的关闭确认。这里没有丢数据，也没有证据说明撤销算法出错。

[移动后](../build/experience-9418d7a/ui/09-move.jpg) · [撤销后的状态](../build/experience-9418d7a/ui/10-undo-dirty.jpg) · [关闭提示](../build/experience-9418d7a/ui/14-undo-close.jpg)

### 15　截图功能分得很专业，使用时却要猜结果去了哪里

**实操 + 文件核验**　同一会话分别触发三种导出。菜单点击后关闭，回到同一个二级菜单才看到完成状态和路径。导出的命名带很长的数值，比较多张图时需要自己对应场景和配置。

| 选择 | 实际文件 | 我看到的边界 |
|---|---|---|
| FrameOutput with UI | [1280×720 PNG](../build/experience-9418d7a/localA/Physara/Screenshots/FrameOutput-17972574494161689-24920-1.png) | 连我刚点击的 File 和 Capture Screenshot 菜单也拍进去了，挡住左上角 |
| ViewOutput | [1264×643 PNG](../build/experience-9418d7a/localA/Physara/Screenshots/ViewOutput-17972575267911930-24920-2.png) | 完整干净视口，保留左右留边，浮窗、轮廓和图标没有混入 |
| SceneHDR | [857×643 EXR](../build/experience-9418d7a/localA/Physara/Screenshots/SceneHDR-17972575386695888-24920-3.exr) | 只含有效区域，文件头标为 scene-linear、RGB FLOAT。按[生产点](Architecture/Lifetime.md#readbacks)取透明后、雾前的场景色 |

这里的三个尺寸各有道理。菜单没有直接告诉我最终分辨率、是否留边、是否含后处理。作为用户，我常常只想要一张“带界面、不带正在展开的截图菜单”的图。

[截图完成反馈所在位置](../build/experience-9418d7a/ui/24-capture-report.jpg)

### 16　滚动条没有动，下拉菜单却从鼠标下面跑掉了

**实操 · 直接干扰操作**　Vulkan，开启分项计时，把 View Settings 拖成独立浮窗。加载有雾、景深、Bloom 和阴影的场景。在点光诊断下滚到下部，展开 Shadow diagnostic。保持鼠标位置和滚动条不动，连续观察。

[等待帧槽](../build/experience-9418d7a/ui/42-combo-pending.jpg)和[已接受画面](../build/experience-9418d7a/ui/43-combo-ready.jpg)是同一个展开的菜单。对照右边的固定图像和左边蓝色选中行，选中行中心从截图的 y≈449 移到 y≈426，约两个选项的高度。上方的景深、雾和 Bloom 会随回执出现或收起额外文字。另一次我瞄准点光，点击后回到 Off，重新展开才选中点光。

这里我能确定控件确实跳动。单次误点也受桌面输入工具的时序影响，无法据此估计人手误点率。[文字与控件交错绘制](../Editor/Panels/Workspace.cpp#L1612)很适合读实现，不适合连续调参数。一个正在交互的控件，连同已经展开的选项，都应该保持在原位。

### 17　我看见了阴影，保存了场景，重开却复现不了

**实操 + 重新读取**　打开[联动样例](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Contact.scene.json)。接触阴影已请求 High，起初没有生效。我滚到 View Settings 下部打开 Shadows，试过 Hard 和 PCF 3×3、1024 和 512，又依次查看[四级方向光](../build/experience-9418d7a/ui/36-directional-csm.jpg)、[点光六面](../build/experience-9418d7a/ui/41-point-light.jpg)和[聚光单面](../build/experience-9418d7a/ui/44-spotlight.jpg)。退出诊断后普通颜色恢复。

- **预算影响哪盏灯不直观。** [默认 1024、32 MiB](../build/experience-9418d7a/ui/34-shadow-budget-1024.jpg)报告一组超限，实际 5 层。结合[优先顺序与完整分组规则](../Engine/Renderer/Lighting/ShadowPlan.cpp#L77)可推断，1024² D32 每层 4 MiB，先给方向灯 4 层和聚光灯 1 层，剩下 3 层放不进点光的 6 面。灯仍在照明。改 512 后 11 层都在。必须靠这个推算才知道为什么某盏灯不投影，实在太绕。
- **连带开关跨不过一次重启。** 在 [PCF 512、11 层、High 接触阴影确实生效](../build/experience-9418d7a/localA/Physara/Screenshots/FrameOutput-17972589114277625-25632-2.png)时另存为 [Shadowed](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Shadowed.scene.json)。我还调了一次 AO 半径，撤销回 0.5 m，再 Ctrl+S。新进程直接对这份存档采样，[请求里](../build/experience-9418d7a/runs/lighting/01-vulkan-Shadowed-1280x720.json)接触阴影为 High，普通阴影却回到关闭、Hard、1024。场景已打开，正式采样因缺少主方向光阴影而拒绝，未达到保存前的效果。
- **连使用说明都把我带到了错误入口。** [随包指南](../Runtime/Runtime.md#view)写在 Renderer 开启 Shadows。实际 [View 菜单](../Editor/Panels/Workspace.cpp#L34)没有叫 Renderer 的面板。我找到它时已经滚过相机、受光、调色、环境、缩放、雾、景深和 Bloom。

[接触阴影随文档保存](../openspec/specs/scene-document-persistence/spec.md#L371)，[主阴影属于会话](../Engine/Renderer/Lighting/ShadowPlan.hpp#L49)，[写出端也这样处理](../Editor/Session/SceneDocumentWrite.cpp#L323)。这符合当前设计。我的质疑在于设计本身。临时诊断通道留在会话里很合理，决定成片的光影却没有随作品一起走，用户也没收到明确提醒。

### 18　越是想细看表面，越容易被调试文字挡住

**实操 · 诊断工具**　Surface Preview 的[反向深度](../build/experience-9418d7a/ui/45-depth.jpg)、[世界法线](../build/experience-9418d7a/ui/46-world-normal.jpg)、[TAA 有效性](../build/experience-9418d7a/ui/49-taa-valid.jpg)、[环境立方体面](../build/experience-9418d7a/ui/50-environment-face.jpg)都能在主图旁边看。把 AO 半径从 0.5 m 拉大后，近白图里出现了遮蔽轮廓，撤销后恢复。[修改前](../build/experience-9418d7a/ui/47-ao-small.jpg)与[修改后](../build/experience-9418d7a/ui/48-ao-large.jpg)的差别很淡。诊断工具如果能直接调观察范围，就不用为了看清一个数值分布去改场景。

换到 Directional Shadow Layer 后，默认 [360×320 面板](../Editor/Panels/Workspace.cpp#L1262)里只剩一个小方块给图像。通道、级联、格式、图层、票据、修订号、分辨率占了一大半，预览内部还再盖一层文字。翻到第 2 层时，[原尺寸](../build/experience-9418d7a/ui/51-shadow-layer2.jpg)只能看见灰块下沿，[拉高以后](../build/experience-9418d7a/ui/52-shadow-larger.jpg)才辨认出它的形状。原生 [FrameOutput](../build/experience-9418d7a/localA/Physara/Screenshots/FrameOutput-17972590112294635-25632-3.png)里还叠着前两次截图的完整路径。

### 19　明知不支持的开关，点完像是生效了

**实操 · Vulkan**　打开 Window，[VSync 已勾选](../build/experience-9418d7a/ui/53-fifo-checked.jpg)。单击取消，菜单立即关闭。再打开时，[勾选消失，实际仍是 FIFO](../build/experience-9418d7a/ui/54-fifo-unchecked.jpg)，下方写着仅支持 FIFO。之后我重新勾选。这个规则与[实现](../Editor/Panels/Workspace.cpp#L955)一致，诊断没有造假。可点的复选框仍然会让人以为自己切换了模式。这里同时暴露“请求值”和“实际值”的设计，已经影响最普通的设置动作。

### 20　材质球还没画出来，第一次测试就等超时了

**实测 · 首次超时，后续成功**　用[自制的 12 球 GLB](../build/experience-9418d7a/Gallery.py)，一张图里包含标准、非受光、遮罩、混合、IOR、清漆、织物、各向异性、薄膜、薄壁和体积透射等组合。三条路径都在同一份程序内分开运行。Vulkan 首轮均通过。OpenGL 首次 Forward 约 18.52 s，Deferred 约 27.24 s，Forward+ 则在 70.05 s 后退出失败，连一帧合格预热都没有。

[首次失败报告](../build/experience-9418d7a/runs/modes/05-opengl-GalleryP-1280x720.json)的末条状态是 `StaticForwardVolumePhysical: Waiting for the prepared pipeline variant`。14 次节奏等待合计只有 0.783 s。[60 秒看门狗](../Runtime/Benchmark.cpp#L141)是每轮起点检查的无进展时限。它不会精确在 60.000 s 中断正在进行的工作。[再次启动四个进程](../build/experience-9418d7a/runs/replay/)均成功，其中相同的 Forward+ 两次是 2.69 和 2.67 s。没有清理用户的驱动缓存。首次运行、编译缓存和驱动调用都值得查，不能把整段时间归给最后出现的那个材质名。

我又在编辑器里把带环境照明的材质场景保存为 GalleryPlus。OpenGL [第一次对这份文件采样](../build/experience-9418d7a/runs/documents/08-opengl-GalleryPlus-1280x720.json)也没有一帧合格预热，整轮 67.31 s，最后等待的角色变成了 `StaticForwardVolumeIbl`。中间还跑过无清漆对照。[随后两次同场景重开](../build/experience-9418d7a/runs/repeat-ibl/)通过，整轮分别为 44.53 和 15.45 s。两种场景都出现过“首次等超时，重复打开能用”，不能按稳定不支持处理，也不能拿最后一次结果覆盖第一次体验。

另一条独立证据来自可见 Vulkan 会话。首次从无阴影切入阴影的过渡中，票据 7712–7717 连续六帧的准备时间分别约 286、110、281、285、287、280 ms，合计 **1,530.06 ms**。7719 又回到 1.56 ms。[原始分项](../build/experience-9418d7a/visible-examples.csv)只能定位到场景准备。它和上面的 OpenGL 超时未必同因。120 帧预热之后再漂亮的 P95，也不会替用户消掉第一次勾选时碰到的停顿。

<a id="assets"></a>
## 四、从浏览资源到改对对象

### 21　两个问号，究竟是主灯还是台灯

**实操 + 文档核验**　我把参考文档的根、分组、灯、相机和物体名换成中文或中英混合。3 盏灯叫“主灯”“暖色点光”“台灯”。[层级树](../build/experience-9418d7a/ui/68-chinese-hierarchy.jpg)里两个短名字都成了 `??`。[选中以后](../build/experience-9418d7a/ui/69-chinese-inspector.jpg)，我靠下方的 Directional 才认出这是哪盏灯。[程序自己导出的 PNG](../build/experience-9418d7a/localB/Physara/Screenshots/FrameOutput-17972595566791218-26816-1.png)也能看见一排 `?? reference-01` 这样的文本。

我按实体 ID 对过[输入](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/ZH.scene.json)与[另存结果](../build/experience-9418d7a/red-version/Assets/Scenes/Surprise.scene.json)，原来的 18 个名字全部保留。把窗口标题改成“Physara 试用·光照”，[系统标题栏能正常显示](../build/experience-9418d7a/ui/127-title-zh.jpg)。当前编辑器[只装入 ImGui 默认字体](../Editor/ImGui/UiRenderer.cpp#L530)，动态字库也只能提供该字体已有的字形。这里有明确的显示问题，未发现文档损坏。

个人渲染器完全可以用英文界面。作者自己给物体起的名字，至少应该看得懂。

### 22　模型刚导进来，手柄就在正中间。我把灯转了 102.5°

**实操 · 真实误操作**　我先在 Hierarchy 选中过主灯。随后通过 Assets 实例化一个红色 GLB，回到 Base Color。新模型出现在世界原点，[手柄正好压在红色方块正中](../build/experience-9418d7a/ui/78-sample-red.jpg)。我以为正在操作新模型，拖动旋转环。红色方块纹丝不动。换到 Local，轴向确实变了。

回到 [Inspector](../build/experience-9418d7a/ui/83-actually-directional.jpg) 才发现选中的是灯。[层级树仍高亮原灯](../build/experience-9418d7a/ui/96-old-light-selected.jpg)。保存文件中 `day` 的旋转变成 `[0, 0, 0.7799692, 0.6258179]`，约为绕 Z 轴转 102.52°。新模型根和子网格的旋转都没变。这里我是误改了变换，不能由此认定照射方向也变了。

多个设计碰在了一起。实例化保留旧选择，默认面板互斥，视口工具栏没有对象名，当前预览不能直接换选网格，却允许操作旧选择。**一个本来正常的旋转工具，给了我错误的操作对象。** 即便保留旧选择有价值，也应该让我一眼知道当前在操作谁。

我再明确选择 Paint 子节点，通过 Inspector 双击输入 X 缩放 1.8，[实际网格随即变宽](../build/experience-9418d7a/ui/97-trapezoid-scale.jpg)。在 Direct Lighting 下[点中材质球](../build/experience-9418d7a/ui/102-direct-picked.jpg)、[用中心手柄等比放大](../build/experience-9418d7a/ui/103-uniform-scale.jpg)、一次撤销都成功了。局部轴拖动有时未生效，未排除输入工具影响，不把它算作已定位的产品故障。

### 23　我已经在 Assets 找到了文件，为什么还要记住它的路径

**实操 · 资源浏览**　加载夕阳 EXR 和墙面基色图后，我得到了[环境小图](../build/experience-9418d7a/ui/71-env-ready.jpg)和[纹理小图](../build/experience-9418d7a/ui/74-wall-thumb.jpg)。卸载环境后[来源仍在，缩略图退出](../build/experience-9418d7a/ui/72-env-unloaded.jpg)。CPU 驻留与磁盘来源的区分是有用的。

但我刚选中的天空，下面只有 Load、Refresh source、Unload。要把它用作环境，又要去 Inspector 找路径输入框。现有[分类](../build/experience-9418d7a/ui/73-catalog-types.jpg)也没有场景文件，无法从这里直接打开上次保存的作品。

更容易点错的是切到 Models 后，输入小写 `sample` 能正确找到 Sample.glb，列表中只剩这一个模型。[下面的详情和操作却仍指向 wall_albedo.jpg](../build/experience-9418d7a/ui/76-one-model-old-texture.jpg)。选择没有改变，过滤也没有误匹配。问题在于操作目标已经从列表消失，按钮还在原地可用。

[目录表](../Editor/Panels/AssetPanel.cpp#L154)固定为五行高度，默认 1280×720 下，即使一个模型都没选，列表下方也要留出大块空地。模型多数时候要靠路径读名字。我的实际动作是“找一个能用的资源，放进画面，再比较”，现在浏览、装载和指派之间来回切面板的成本太高。

### 24　加四个空格比移动两个顶点更难刷新

**实操 + 对照**　我自制了一份单节点、单材质、两个三角形的 GLB。先把红色方块实例化，再依次改变隔离目录里的同名文件。每次从红色原版作为场景固定版本开始，点 Refresh source。下面的三个结果都有[可复查输入](../build/experience-9418d7a/ModelRevisions.py)。

| 磁盘变化 | 几何二进制 | 编辑器的反应 |
|---|---|---|
| 只改材质基色，红变蓝 | 完全相同 | [映射冲突](../build/experience-9418d7a/localB/Physara/Screenshots/FrameOutput-17972597200844698-26816-2.png)，普通采用不可用 |
| 只在 GLB 的 JSON 开头加四个空格，更新块长与文件长度，解析出的对象完全相同 | 完全相同 | [仍然映射冲突](../build/experience-9418d7a/ui/90-whitespace-conflict.jpg) |
| JSON 字节与原版完全相同，把上边两个顶点的 X 从 ±1 改成 ±0.35 | 方形变梯形 | [普通采用可用](../build/experience-9418d7a/ui/91-trapezoid-ready.jpg) |

[导入端](../Engine/Asset/GltfImport.cpp#L195)对 GLB 的 JSON 块原始字节计算摘要。[版本采用](../Engine/Scene/Scene.cpp#L517)要求这份描述指纹相同。用它证明源映射，计算简单，也能避免把覆盖绑错节点。代价是连重新排版都和结构冲突走同一条路。[已采纳规格](../openspec/specs/static-scene/spec.md#L145)要求能证明源关联。只比较节点数量或名字仍然不够。我认为值得区分完全等价描述、数值变化和确实存在歧义的结构变化。

我展开了[重新实例化清单](../build/experience-9418d7a/ui/87-replace-list.jpg)，界面列出要替换的两项和各自的覆盖数。我选择 Keep current version，没有执行替换。蓝色源仍在磁盘时尝试另存 Conflict，**文件没有生成**。[Scene status](../build/experience-9418d7a/ui/88-save-conflict.jpg)报告冲突，能[跳回 Assets](../build/experience-9418d7a/ui/89-show-conflicting.jpg)。保护磁盘引用是正确的。用户点“保留当前版本”时就应该知道，这份版本目前只保留在会话里，另存也不能解除来源冲突。

最后的兼容采用值得保留。[采用得到梯形](../build/experience-9418d7a/ui/93-red-trapezoid.jpg)，[撤销回方形](../build/experience-9418d7a/ui/94-undo-asset.jpg)，[重做再变梯形](../build/experience-9418d7a/ui/95-redo-asset.jpg)。新旧两份存档中实例根和网格仍是 `entity-1` 与 `entity-2`。版本前缀从 `a93aa63b495a` 变为 `82a03f832f9e`。[Adopted](../build/experience-9418d7a/stage/bin/Release/Assets/Scenes/Adopted.scene.json) 在两端重新打开都交付了 13 个可见 Primitive。

**资料说明**　当前试用目录的 Sample.glb 是梯形版本，Adopted 可以直接重开。Surprise 记录的是换版前的事实，直接交给现有目录会遇到版本不符。我把[旧版场景及匹配的方形源文件](../build/experience-9418d7a/red-version/Assets/)另存为一组，避免两份证据互相覆盖。

<a id="quality"></a>
## 五、画面和诊断工具还藏着什么

### 25　我做了十二个材质球，第一次只看见十个

**实操 + 源码核对**　自制的 Gallery 有两排，每排六个球。[默认 Base Color](../build/experience-9418d7a/ui/114-gallery-base.jpg)里，上排最右、下排第四个位置是空的。切到[物理受光](../build/experience-9418d7a/ui/115-gallery-lit.jpg)，同一相机能看见全部十二个。两个空位正好是 Glass 和 Prism，分别走薄壁与体积透射。

[渲染代码](../Engine/Renderer/Draw/StaticDraw.cpp#L1002)已经有 `Transmission requires a normal Physical Lighting view` 这条原因，[正常物理受光](../Engine/Renderer/Draw/StaticDraw.cpp#L2096)才提供对应的绘制队列。缺少折射背景时不能直接沿用完整的着色路径，这个约束可以理解。可是第一次导入一个玻璃制品，连位置都看不到，用户很容易以为导入器漏了网格。我希望在空位出现的时候就有可见的数量和原因。

同一张图里，[透射球可选](../build/experience-9418d7a/ui/116-refractive-pick.jpg)，点[右下角普通混合球](../build/experience-9418d7a/ui/117-blend-pick.jpg)会穿透到背景。对渲染器来说二者的写深度行为不同。对正在挑玻璃材质的人来说，眼前都是半透明的球。

我也逐一切过[世界法线](../build/experience-9418d7a/ui/98-world-normal-main.jpg)、[Material Channels](../build/experience-9418d7a/ui/99-material-channels.jpg)、[自发光](../build/experience-9418d7a/ui/100-emissive.jpg)和[直接光](../build/experience-9418d7a/ui/101-direct-light.jpg)。Material Channels 只在画面上方给一个模式名。查[着色器](../Shaders/Material/StaticPreview.glsl#L25)才确定 RGB 分别是遮蔽、感知粗糙度和金属度，Unlit 还会继续显示原始基色。这里应该直接给图例，尤其要说明哪些对象不按图例解释。

### 26　远看三条路径很一致，放大看，清漆边缘有几粒黑点

**实操 + 像素核对 · 待定位**　这是我在排查过程中最不愿意用“整体很像”带过去的一项。Vulkan，同一进程，1264×643，无 AA，固定三盏灯、参考 EXR、导航相机和 +2 EV。每次切换后等视口实际显示新路径，再导出干净 PNG。全部出图在热重载失败实验之前。

| 原生图 | 逐像素观察 |
|---|---|
| [Forward](../build/experience-9418d7a/localC/Physara/Screenshots/ViewOutput-17972603473648605-28504-1.png) 和 [Forward+](../build/experience-9418d7a/localC/Physara/Screenshots/ViewOutput-17972604459216956-28504-3.png) | 两个 PNG 的文件 SHA-256 相同 |
| [Deferred](../build/experience-9418d7a/localC/Physara/Screenshots/ViewOutput-17972604117151893-28504-2.png) 对 Forward | 806,957 个像素 RGB 相同，5,795 个像素的最大通道差为 1，没有更大的差异 |
| [Forward+，另一个仅去清漆的对照](../build/experience-9418d7a/localC/Physara/Screenshots/ViewOutput-17972605977679305-28504-4.png) | 相同几何、相同灯光，原来的 9 个近黑像素全部不再近黑 |

我先观察到两排第二个球的轮廓处有不连续的黑点，再用 R＜21、G＜25、B＜31 作一次针对这张图的筛查。三条路径都命中相同的 9 个位置，颜色也相同。以 PNG 左上角为原点，从零计数，(470, 200) 与 (470, 442) 是纯黑。前者左右上下四邻的蓝色码依次是 98、102、102、97。

[对照生成器](../build/experience-9418d7a/CoatCheck.py)只去掉 Coat、Cloth、Oil 三颗球的清漆层，保留其他扩展，GLB 二进制几何块逐字节一致。两个纯黑点都变成了 RGB(50, 63, 85)。[原配置](../build/experience-9418d7a/runs/documents/06-vulkan-GalleryPlus-1280x720.json)和[去清漆配置](../build/experience-9418d7a/runs/documents/07-vulkan-NoCoat-1280x720.json)均交付 12 个 Primitive，没有跳过项，没有体积转薄壁。

这能把嫌疑缩到清漆相关响应或它所选的着色路径。它还不能证明某个 BRDF 公式错误。低多边形轮廓、插值法线与掠射角、环境反射和显示变换仍有待拆开。阈值只是用来找到这幅图上的可疑点，不能拿去当通用画质门槛。不同路径相互一致，也无法排除它们共有的问题。

[原始读数与四邻域](../build/experience-9418d7a/gallery-edge.csv) · [去清漆前后](../build/experience-9418d7a/coat-control.csv) · [色差分布](../build/experience-9418d7a/gallery-deltas.csv) · [只读像素核对](../build/experience-9418d7a/EdgeRead.ps1)

### 27　打开 Render Graph，刚才想查的场景就没了

**实操 · 诊断操作改变观测对象**　我的操作顺序是 Direct Lighting 看图，打开 Frame Statistics，再打开 Render Graph。结果如下。

- [帧统计](../build/experience-9418d7a/localB/Physara/Screenshots/FrameOutput-17972601104881008-26816-3.png)保留了场景票据 36926，13 个表面、3 盏灯、11 个 Pass。上面的宿主轮次仍在推进。
- [默认停靠的渲染图](../build/experience-9418d7a/ui/105-graph-docked.jpg)只有 5 个存活 Pass，能看到窗口、缓冲上传和 UI。把它[拖成浮窗](../build/experience-9418d7a/ui/106-graph-floating-noscene.jpg)，背后仍是统计页，场景没有回来。
- 切回 Viewport，保持渲染图可见，[才重新看到 11 个 Pass](../build/experience-9418d7a/ui/107-graph-viewport.jpg)，包括 Forward 和编辑叠加。面板缩到侧栏后，又要靠[一长列文字](../build/experience-9418d7a/ui/109-graph-and-scene.jpg)把 Pass、资源和用途在脑中连起来。

我希望先分清“最近一次场景图”和“此刻正显示的界面图”。目前诊断记录各有自己的来源和时点，必须先读懂票据，才知道两个互相矛盾的数字其实都成立。最值得改的也许是默认工作区和观测目标的说明，未必需要马上做大型节点编辑器。

[Log](../build/experience-9418d7a/ui/110-log-flood.jpg) 默认一整页正常提交和呈现消息。我回来查之前的上传超限时，切到 [Warning 及以上](../build/experience-9418d7a/ui/111-log-warning.jpg)已没有可见记录，Frame status 里仍有首错。仅凭这一点不能判断错误有没有写过日志。[Resources](../build/experience-9418d7a/ui/112-resources.jpg)又把资源池、Shader、拾取、截图、驻留、上传、准备成本挤在同一列。三者合用时，我最费劲的是把一个失败追到对应的资源和那一帧。

### 28　编译失败，真正有用的那行字要靠悬停找

**实操 · 开发模式**　只在隔离副本启用 `--shader-source-root`。正常出图后，给复制出来的 DisplayColorGrading.frag 临时加一行可辨认的编译错误。主视口[保留了可用画面](../build/experience-9418d7a/ui/123-unchanged-hot-error.jpg)。打开 [Resources 的原生截图](../build/experience-9418d7a/localC/Physara/Screenshots/FrameOutput-17972606533818692-28504-5.png)能看到 `Shader active 2 / request 2 Failed`、程序名和 `DisplayColorGrading / fragment:`。冒号后最有用的编译器消息没在列表里。

把指针移到这行上面，[浮出层](../build/experience-9418d7a/ui/125-error-tooltip.jpg)才显示文件位置、错误和 include 来源。[显示端](../Editor/Diagnostics/Panels.cpp#L801)为固定行高截取第一行，全文只在悬停时给出。浏览大量正常状态时可以这样压缩。失败时，第一条真正的编译错误值得直接留在眼前。

恢复副本后，无需重启，[请求 4 变为 Active](../build/experience-9418d7a/localC/Physara/Screenshots/FrameOutput-17972606981805258-28504-6.png)，活动代仍为 2。[恢复后的 ViewOutput](../build/experience-9418d7a/localC/Physara/Screenshots/ViewOutput-17972607125091980-28504-7.png)与出错前的去清漆对照 PNG 逐字节相同。两张资源图上的原生准备与包构建耗时是累计数，不能说这一次失败耗时 17 秒。

## 有几件东西，别在优化时弄丢了

1. **存档里的编辑确实能跨后端复现。** 用 OpenGL 改粗糙度、方向灯、曝光和天空，另存 Edit。换到 Vulkan，新窗口[恢复了浮动 Inspector](../build/experience-9418d7a/ui/25-vk-layout.jpg)，没有自动打开上次文档。手动打开后先看到 [Base Color](../build/experience-9418d7a/ui/26-vk-restored-base.jpg)。再次切到物理受光，经历[保留旧帧](../build/experience-9418d7a/ui/27-vk-previous.jpg)和[准备 GGX/SH](../build/experience-9418d7a/ui/28-baking-ggx.jpg)后，[OpenGL 保存前](../build/experience-9418d7a/localA/Physara/Screenshots/ViewOutput-17972575267911930-24920-2.png)与 [Vulkan 重新打开后](../build/experience-9418d7a/localA/Physara/Screenshots/ViewOutput-17972587557514672-25632-1.png)的两张 PNG 都是 37,763 B，SHA-256 同为 `b7e159ab2ffd9043…`。这个结论限于此图、此相机和这两次输出。
2. **对重复实例，现有合批确实有用。** [1 份几何](../build/experience-9418d7a/runs/modes/29-vulkan-Grid1-1280x720.json)与[同源几何平铺 256 份](../build/experience-9418d7a/runs/modes/30-vulkan-Grid256-1280x720.json)分别有 1 和 256 个可见 Primitive。两组各 5 个正式样本，整图一直是 10 次 Draw、17,650 B 上传。我没有据此推断任意 256 种不同材质也有同样表现。
3. **保留旧画面、旧模型和上一个有效程序，是有价值的保护。** 我能在失败后继续操作，能从重新实例化预览退回来，也能把模型采用作为一次编辑来撤销。最让我困惑的地方是仍在看的旧内容、正在等的请求和这次真正完成的结果常常难以辨认。简化工程时要避免把保护和冗长的呈现方式一起删掉。

<a id="scope"></a>
## 试用范围与证据

这是一份维护者与 C 用来讨论问题的临时笔记。编号只在本文内有效。没有创建迭代任务、OpenSpec Change 或审查结论。

**本机条件**　Windows 11 x64，Core i9-13980HX，RTX 4080 Laptop GPU，NVIDIA 621.01，屏幕缩放 150%。以当前分支 `v2.0`、提交 `9418d7a35c46af0f1ce78e8c0d92e165ed4ce7db` 在隔离目录新建 MSVC 19.44 Release 安装。可执行文件 SHA-256 为 `5f9476c6ceb420a7d3bb9be0aa6fb94a7f3fa8abff780b57c5e2b293dd9266b5`。两端记录的原生 LUID 均为 80606。没有改驱动、电源模式、锁频或清空系统缓存。

**我实际做了哪些操作**

| 入口 | 覆盖的主要动作 |
|---|---|
| 可见会话 1，默认 OpenGL | 空布局启动，打开随包场景，材质与灯光编辑、移动、撤销/重做、曝光与天空、另存、取消关闭、三类截图 |
| 可见会话 2，Vulkan | 复用第一个布局，读回同一存档，组合屏幕效果、硬阴影与 PCF、三种灯光诊断、Surface Preview、窗口同步、最大化和还原。单独开启分项计时 |
| 可见会话 3，Vulkan | 新配置下直接导入原版桌子，新建和关闭，中文场景，环境与纹理浏览，模型刷新、采用和撤销，数值编辑，六类主预览、选择、变换和开发诊断 |
| 可见会话 4，Vulkan | 12 球材质图、三条路径的原生截图、去清漆对照、热重载失败与自动恢复、中文窗口标题 |
| 正式隐藏窗口入口 | 正交和透视、三路径 × None / FXAA / TAA、尺寸与比例、重叠和分散光源、实例、参考与大幅 EXR、组合和单独效果、无效输入、实际 UI 存档重放 |

**数字怎样读**　共 135 个独立进程的正式报告。OpenGL 39 组，其中 28 组完成，918 个正式样本。Vulkan 96 组，其中 72 组完成，3,723 个正式样本。合计 100 组完整，4,641 个正式样本都有 Ready 的整图 GPU 结果。其余 35 组按报告首因统计如下，同一触发条件会反复出现。

| 没有达到正式采样条件的原因 | 次数 | 解读 |
|---|---:|---|
| 场景上传额度 | 11 | 桌子、相机、调整采样后的桌子与环境组合、直接导入存档 |
| 视口尺寸与附件容量 | 11 | 格头 7，TAA 附件 3，编辑叠加 1 |
| 效果请求未完整兑现 | 8 | 反射 3，Bloom 1，AO 2，接触阴影 2。含故意去掉环境消费者和缺少主阴影的输入 |
| 60 秒未取得进展 | 2 | OpenGL 两种不同的材质球场景，均保留首次失败与随后成功的记录 |
| 有意提交不支持的请求 | 3 | 两次场景版本 99，一次 Vulkan 请求关闭同步 |

这组试用特意去找边界，含重复、负例和失败后的反向对照。**35/135 不能当成日常故障率，28 个条目也不等于 28 个代码缺陷。** 少数报告只是不符合完整质量采样的条件，屏幕仍可能显示一张可用的图。

稳态组用 120 帧预热、240 帧正式样本，和[现有性能基准](Performance/OpenGLQualityCostBaseline.md#稳态成本)沿用相同的样本数与统计口径。本次自建场景、驱动状态和输入身份另计，没有把历史画质读回或其他设备的数据移植过来。短测主要看请求、实际画面和失败原因。可见会话用桌面操作工具逐步交互，工具截图会缩放，可能还带鼠标高亮。颜色、分辨率和逐像素判断均取自程序正式导出。

**可复查材料**　[全部运行汇总](../build/experience-9418d7a/results.csv)列出输入、后端、窗口、场景视口、样本数、耗时、灯数、上传、溢出和失败原因。[每次运行](../build/experience-9418d7a/runs/)的同名 `.meta` 记录启动参数、进程时间、退出码与 JSON 摘要，`.err` 保留错误输出。[入口脚本](../build/experience-9418d7a/Play.py)和[汇总检查](../build/experience-9418d7a/Audit.py)按样本重算中位数和最近秩 P95，核对票据、程序、输入与关闭状态。[会话核查](../build/experience-9418d7a/CheckLab.py)另查保存前后内容、截图和热重载副本。原安装的 [425 个文件](../build/experience-9418d7a/originals.csv)逐项复核未变。新增模型、场景和 Shader 测试副本都只在本次试用目录里。

[可见 Vulkan 分项原始记录](../build/experience-9418d7a/vk-edit.out)约 115 MB。通常先看[关键票据摘录](../build/experience-9418d7a/visible-examples.csv)和[按 View 配对的表](../build/experience-9418d7a/vk-edit-views.csv)。[解析脚本](../build/experience-9418d7a/Timings.py)只在同一提交与 View 下，所有存活区间都有唯一 ready 结果时才合计该组时间。未完成查询没有填成零。所有指向 `build/experience-9418d7a/` 的链接都是本机临时证据，不随 Git 分发，清理该目录后会失效。核心数字和复现条件因此也保留在正文。

**仍未覆盖**　没有完成真实 4K、长时间运行的内存变化、多机或不同 GPU 代际对照。窗口操作工具不能可靠组合持续按住的鼠标键和键盘动作，飞行、环绕、平移的完整手感留待真人验证。未执行删除用户数据或冲突模型的最终替换。没有逐项遍历所有纹理槽、所有 Shader 变体和全部故障恢复分支，也没有重做逐像素 HDR/D32 验收。上面提到的清漆边缘、失败期 CPU 和管线准备停顿都需要进一步定位。

## 我建议讨论时从哪里开始

第一轮只谈一个问题。**一份正常的桌子模型，或一套刚刚能工作的画质，遇到资源上限时，Physara 究竟应该保证什么？**

我倾向先要求一个能解释的结果。能完成就说明还在准备什么，无法完成就把具体原因留在操作现场。显示旧结果或降级画质时，应能直接辨认。两条后端在相同的输入和尺寸上都撞过共同限制。只收窄显卡厂商范围，解决不了这些问题。

这个问题谈清后，再讨论首次出图、静态场景的每帧成本、哪些抽象值得保留。编辑器这边，我会拿“导入一件物品，改对它，放大看，保存并重开”作为体验主线。窗口皮肤、图标和配色的取舍放回这条实际操作里判断。
