# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-09，B 第二次整改复核通过。CR-001 至 CR-005 全部关闭，D16-T04 已签收，交 A 最终验证。 |
| 模式 / 关联范围 | 单个 Change，D16-T04 主视口异步 GPU 拾取与失效防护。 [工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t04) · [提案](proposal.md) |
| Agent-A / Agent-B 会话 | A 为本轮开发会话，B 为维护者指定的本次独立审查会话。 |
| 签收版本 | `v2.0` 基准 `800be3b7a77679f9ad1a402778b1151fdfc16d7e` 加第二次整改的工作区。签收清单记录源码、产物、夹具及 B 填写后的两份文档身份。 [B 签收清单](../../../../build/d16-t04/b-recheck-2/signed-inputs.json) · [A 整改输入](../../../../build/d16-t04/a-correction-2/handoff.json) |
| A 建议的审查档位 | **X 档**。须联合核对三条渲染路径及透射的实际深度胜出、图标遮挡与 Shader 代匹配，再沿真实 Copy、提交、轮询和退休验证较新选择始终优先。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指定 B 角色，实际档位、模型与推理级别未提供。 |
| 审查覆盖 / 排除项 | EditorSession 输入与选择、静态 ID 和图标深度仲裁、图准入退路、Runtime 读回所有权与 Shader 交付。D16-T05 负责通用截图与编码。 |
| 检查入口、结果与限制 | 本轮生成工具反例、合法包检查、Debug 与 Release 产品及 Shader 构建、双配置 32 轮隐藏启动、Release 源码热重载与拾取均通过。原生范围为 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。 [CR-005 定向验证](tasks.md#a-correction-2) |

## 问题与整改

### CR-001 [P1] 当前 checkout 无法生成完整的源码热重载候选

- **位置与依据**　产品目录把静态拾取登记为 `StaticViewportPick` 接口。CMake 第 63–65 行将这个 schema 写入构建目录，而 `ReloadCompiler::Acquire` 第 204 行固定从 checkout 的 `Engine/Shader/Interface` 取同名文件。开发入口要求能从指定源码根生成完整候选。 [接口生成](../../../../Engine/CMakeLists.txt) · [产品目录](../../../../Engine/Shader/ProductVariants.cpp) · [热重载消费者](../../../../Engine/Shader/Reload.cpp) · [热重载规格](../../../specs/shader-generation-reload/spec.md)
- **触发与影响**　B 用当前 checkout 和交接的 Release 库调用产品入口所用的 `SourceReload::Create` 并轮询。请求 1 缓存 34 个包后，在 `StaticViewportPick` 报 `Cannot inspect input path`。该角色属于每次编译的完整目录，普通材质编辑同样无法发布新代，打包启动仍可使用原有 Shader。 [实测日志](../../../../build/d16-t04/b-review/source-reload.log)
- **整改与验证要求**　让离线构建与运行期重载从同一份权威静态接口及拾取派生规则得到相同 ABI。使用只含仓库源码的 checkout 启动源码重载，验证初始完整候选可发布，再修改与拾取共用的 include，观察新修订重新编译、发布并完成一次几何拾取。
- [x] A 已整改并自检
- **A 修正与证据**　将拾取 IO 登记在 `StaticForward` 源声明。CMake 与 SourceReload 选用同一生成规则，缓存按原始 schema 字节核对。Debug 与 Release 生成相同拾取 ABI。仅含仓库源码的夹具交付 377 个角色，正常 View 接受第 2 代。修改共享覆盖 include 的注释后累计编译数由 377 增至 700，第 3 代在票据 4133 生效，后续几何拾取读回 ID 3 并选择预期实体。 [ABI 核对](../../../../build/d16-t04/a-correction-1/interface-abi.log) · [原生热重载](../../../../build/d16-t04/a-correction-1/reload.log)
- [x] B 已复核通过
- **B 复核与证据**　以工作区的 `Shaders` 和 `Engine/Shader/Interface` 建立源码夹具，未放入派生 JSON。重载 377 个角色，第 2 代随正常颜色发布；修改共享覆盖 include 后累计构建数 700，第 3 代在票据 4565 生效。票据 4569 读回 ID 3 并选中预期模型。离线生成的拾取 ABI 与两配置交接值一致。CR-001 关闭。 [B 热重载回放](../../../../build/d16-t04/b-recheck-1/reload.log) · [接口生成对照](../../../../build/d16-t04/b-recheck-1/schema/compare.log)

### CR-002 [P2] 释放 Gizmo 后，同批次的下一次视口点击被吞掉

- **位置与依据**　`StepGizmo` 在第一个主键 Release 处返回。`EditorSession::Advance` 第 1090 行用批次开始时的 `wasManipulating` 决定是否遍历新按下事件。输入规格要求活动手柄优先，释放后落在可交互图像上的未消费按下可建立新意图。 [输入实现](../../../../Editor/Session/EditorSession.cpp) · [拾取输入规格](specs/editor-session-input/spec.md)
- **触发与影响**　B 在已选实体的真实 Gizmo 上按下，确认手柄捕获。下一轮依次送入原地释放、移到另一模型、按下和释放。手柄已结束，场景内容版本保持 `14/14`，本批没有拾取请求。同一位置再独立单击立即产生请求。用户必须重复点击才能换选。 [输入对照](../../../../build/d16-t04/b-review/ordered-input.log)
- **整改与验证要求**　旧手势消费至结束边沿后，按原顺序继续路由剩余事件，并在后续按下处重新核对输入归属和图像资格。复核上述组合只结束一次手势、只发出一次新拾取，完成后选择第二个实体。单独释放仍只结束手势。
- [x] A 已整改并自检
- **A 修正与证据**　手柄采样回传已消费的事件前缀，历史结算后从释放边沿继续路由。单独释放结束手势并保留选择。跨批和整段输入同批两种场景都只生成一个新拾取请求，实际票据 40、44 各读回 ID 3，均换选另一实体，场景内容版本保持 14。 [有序输入回放](../../../../build/d16-t04/a-correction-1/ordered.log)
- [x] B 已复核通过
- **B 复核与证据**　核对 `StepGizmo` 回传的已消费前缀以及新按下处的图像和输入归属检查。单独释放只结束手势；跨批和整段同批两种情况分别只发出请求 6、9，在票据 40、44 均读回 ID 3 并换选，内容版本保持 14。CR-002 关闭。 [B 有序输入回放](../../../../build/d16-t04/b-recheck-1/ordered.log)

### CR-003 [P2] 整数拾取附件的图准入错误依赖 Compute 能力

- **位置与依据**　`EditorGraphProfile` 第 206–229 行只在支持直接 Compute 且有 `ShaderUavStore` 时登记二维 `R32_UINT`。拾取用到整数颜色附件、类型化清零和 CopySource。OpenGL 在设备发布时已经单独检查该格式的二维渲染能力。 [图能力表](../../../../Runtime/Frame.cpp) · [设备格式基线](../../../../RHI/OpenGL/Formats.cpp) · [图读回规格](specs/editor-frame-graph/spec.md)
- **触发与影响**　在同一 Intel OpenGL 设备上，B 的夹具仅在创建 RHI 前屏蔽 `glDispatchCompute`。设备成功创建，报告 `compute=0 renderTarget=1 shaderStore=0`。拾取程序预热后，图编译持续以 `Unsupported texture format, sample or storage` 拒绝 `Viewport pick ID`。普通颜色继续取得票据 29–33，五次点击均未录制复制。 [能力与票据对照](../../../../build/d16-t04/b-review/graphics-only.log)
- **整改与验证要求**　按普通二维整数附件与复制的实际能力准入拾取，独立核对 storage image 所需的能力。用上述能力组合取回一个已知实体的非零 ID 和一个背景零值；正常支持 Compute 的配置也须保留原有 storage 用途。
- [x] A 已整改并自检
- **A 修正与证据**　二维 `R32_UINT` 的图形和复制能力独立于 Compute 登记，存储能力按实际目标另查。屏蔽 Dispatch 的同机原生回放读回 ID 3 与背景 0，并拒绝 2D、2DArray 整数存储图。启用 Compute 的对照接受两种存储图，也能拾取实体和背景。 [无 Compute](../../../../build/d16-t04/a-correction-1/graphics-only.log) · [有 Compute](../../../../build/d16-t04/a-correction-1/storage.log)
- [x] B 已复核通过
- **B 复核与证据**　二维整数格式只登记一行，图形用途与 storage 位分别取证。屏蔽 Dispatch 和正常 Compute 两组均在票据 31、32 读回实体 ID 3、背景 0，并分别拒绝或准入二维及数组的 storage 写入图。CR-003 关闭。 [B 无 Compute 回放](../../../../build/d16-t04/b-recheck-1/graphics-only.log) · [B 有 Compute 回放](../../../../build/d16-t04/b-recheck-1/storage.log)

### CR-004 [P2] 未请求图标时，缺少遮挡深度输入的热候选可以发布

- **位置与依据**　`ForwardPrograms::PreparePickIcons` 在冷加载时明确要求片元资源 `controls` 和 `sceneDepth`。`CheckCandidatePackages` 未对 `PickIcons` 调用相同的活动资源检查；后续设备预检只确认程序实际使用的绑定能与布局配合。候选发布须检查未选角色的必需资源。 [冷准备](../../../../Engine/Renderer/Materials/StaticGpu.cpp) · [热准入](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [图标遮挡规格](specs/editor-viewport-output/spec.md) · [整代准入合同](../../../specs/shader-generation-reload/spec.md)
- **触发与影响**　B 在隔离的源码夹具中补入 CMake 实际生成的 schema，以单独验证 CR-001 之后的准入流程。夹具仅改变图标片元的遮挡判断，使反射保留 `controls` 并缺少 `sceneDepth`。同一片元程序冷加载明确报告缺项；正常主 View 没有图标拾取需求时，完整热候选却从第 1 代发布到第 2 代。直到需要该角色时才有后续拒绝机会。 [冷包对照](../../../../build/d16-t04/b-review/cold-icon.log) · [候选实测](../../../../build/d16-t04/b-review/hot-icon.log)
- **整改与验证要求**　冷准备和热准入共用图标角色的必需资源检查。使用相同缺项包分别走两条入口，均应定位 `PickIcons / fragment / sceneDepth`。无图标需求时也应保留旧活动代；恢复合法源后验证新代发布和遮挡图标点击。
- [x] A 已整改并自检
- **A 修正与证据**　两条入口共用 `PickIcons` 的片元活动资源要求。冷、热回放核对同一缺项包的内容和阶段摘要，均定位 `PickIcons / fragment / sceneDepth`。无图标需求时热候选被拒，第 3 代继续交付票据 4138。恢复合法修订后第 4 代发布，被遮挡候选的位置读回模型 ID 4，可见重叠位置读回图标 ID 7。 [冷包回放](../../../../build/d16-t04/a-correction-1/cold-icon.log) · [热候选与恢复](../../../../build/d16-t04/a-correction-1/reload.log)
- [x] B 已复核通过
- **B 复核与证据**　核对冷准备和整代候选均使用 `PickIconResources()`。同一缺项包在两个入口均定位到 `PickIcons / fragment / sceneDepth`。未请求图标时，第 3 代继续交付票据 4570；恢复合法源后第 4 代发布，随后分别读回被遮挡处的模型 ID 4 和可见图标 ID 7。CR-004 关闭。 [B 冷包回放](../../../../build/d16-t04/b-recheck-1/cold-icon.log) · [B 热准入与恢复](../../../../build/d16-t04/b-recheck-1/reload.log)

### CR-005 [P2] 派生拾取接口可从不合规的源声明生成并交付

- **位置与依据**　`ResolveInterface` 第 333–351 行先丢弃基底片元输出、用变体名覆盖根 `name`，再对展开结果调用 `ParseInterfaceSchema`。源声明合同要求 version 1 具备 `name`，并在发布接口前拒绝未知 IO 类型。 [接口生成实现](../../../../Engine/Shader/Interface.cpp) · [权威声明格式](../../../../Engine/Shader/Interface/README.md) · [生成失败合同](../../../specs/shader-build/spec.md)
- **触发与影响**　B 从同一份 `StaticForward.json` 分别制作两份单字段反例：删除根 `name`，或将原片元输出 `outColor.type` 改为未知类型。使用 Release 的 `PhysaraShaderBuild generate` 时，基础入口对两者均退出 1；只追加 `StaticViewportPick` 变体参数后，两者均退出 0，写出 manifest 和与正常拾取相同的 ABI。用这两份结果调用正式 `build` 和 `check` 也均退出 0。由此，单独生成或打包拾取角色会把不合规源声明当成成功输入。完整构建另行生成基础接口时仍可发现错误。 [生成对照与返回码](../../../../build/d16-t04/b-recheck-1/schema/compare.log) · [包构建与检查](../../../../build/d16-t04/b-recheck-1/schema/pack.log)
- **整改与验证要求**　共享同一套基础接口校验，先确认输入源声明有效，再校验所选变体的最终接口。用上述输入分别运行基础与派生生成，在新输出目录均应返回失败并指出字段或原因；已有成功输出时保留上一有效结果。用合法源重试，两条路径各自的 ABI 应与本轮正常对照相符。
- [x] A 已整改并自检
- **A 修正与证据**　共享生成器先校验完整基础声明，再展开并校验所选变体。两项反例在两条入口、两种输出状态共八次均退出 1，分别报告缺失的 `name` 或未知类型，空目录保持为空，已有的七个产物及时间戳均保留。合法基础及拾取 ABI、生成产物与 B 的对照一致，双配置正式包均通过检查。仅含源码的原生回放正常发布 377 个角色，票据 3069 读回几何 ID 3 并换选。 [生成回归](../../../../build/d16-t04/a-correction-2/interface-regression.log) · [正式包核对](../../../../build/d16-t04/a-correction-2/package-identity.log) · [热重载回放](../../../../build/d16-t04/a-correction-2/reload.log)
- [x] B 已复核通过
- **B 第二次复核**　使用上轮原始反例，在 Release 正式工具上分别走基础与拾取变体入口。缺少根 `name`、基底 `outColor.type` 非法，两种输入在空目录与已有输出目录共八次均退出 1，诊断分别指出缺失名称或未知类型。四个空目录均无新文件；已有目录内七个产物的 SHA-256 和修改时间逐一相同。另将所选变体的 `outPick.type` 改为非法，第二次校验也拒绝并保留旧产物。恢复合法声明后，两条入口的 manifest 与上轮合法对照相同，重建包均与本次正式 Release 包逐字节相同。CR-005 关闭。 [生成与恢复记录](../../../../build/d16-t04/b-recheck-2/schema.log) · [复核脚本](../../../../build/d16-t04/b-recheck-2/check_schema.py)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| `EditorSession.hpp/.cpp`、`ViewportOverlay.hpp/.cpp`、`Picking.hpp`、`View.hpp` | 补注会话请求、接受图像与叠加锚点的关系。 | 说明 `PendingPick` 的借用期、来源色票据、映射代和稳定 UV 的范围。保留 View 已接受颜色代合同。 | 补注图标数组跳过全屏实例、相机取 X/Y/W 行及同取景换代的判断顺序。 | CR-002 已通过。B 补注计数相对区间和循环推进位置。 |
| `Forward.hpp/.cpp`、`FrameGraph.hpp` | 把各路输出和拾取载荷的 Doxygen 说明分别归回对应类型。 | 明确图回调所借用的数据、拾取声明失败后重组的责任以及 `copyRecorded` 的含义。 | 补注页内首实例与第二路属性偏移、折射标记、图标深度及独立上传账单。 | CR-003 的图准入已复核。 |
| `StaticGpu.hpp/.cpp`、`ForwardShaderKeys.hpp`、`ForwardShaderPreparation.cpp` | 补注静态 ID 的双顶点流、独立 Pipeline 槽和图标布局。 | 区分单个键的准备与整代准入；核对 `ProductVariants.hpp/.cpp` 的角色目录与冷、热消费者。 | 更正新增角色后的预检顺序与缓存说明。 | CR-004 冷热两条入口已复核。 |
| `Runtime/Frame.hpp/.cpp`、`Main.cpp`、`PickReadbacks.hpp/.cpp`、`Resources.cpp` | 将 `RenderFrame` 的合同归回函数声明，说明跨帧读回槽的 owner。资源定位保留原说明。 | 补注空槽、持票但只待退休的槽、捕获表索引和提交失败状态。 | 说明捕获原提交的时机、输入处理后的轮询和结束映射后的解码。 | CR-003 已通过。B 补注整数附件与 image 访问能力的来源。 |
| Shader 接口生成、CMake 与产品请求 | 已核对 `Interface.cpp`、接口 README、生成命令与源码重载入口。 | `ResolveInterface` 的注释说明先验证原名称及原片元输出，再展开并验证所选变体。 | 命令行与热重载共用生成器；校验先于文件写入，CLI 随后才写成功标记。 | CR-001、CR-004、CR-005 均已通过。 |
| `StaticCoverage.glsl`、Forward 的 `Color.glsl`、EditorOverlay 的 `Overlay.vert/.frag`、`OverlayDepth.glsl`、`Pick.vert/.frag`、`PickIcons.vert/.frag` | 在 `Pick.frag` 说明逐实例索引与透明覆盖标志。 | 核对 MASK cutoff、零 alpha 透射、单像素 scissor、共享 Reverse-Z 遮挡函数及整数出口。 | 保留其余 Shader 已有的采样梯度、有效矩形及图标顺序说明。 | CR-004 已通过。 |

## 本轮验收与留存

- **B 首审结论**　基准 `800be3b7a77679f9ad1a402778b1151fdfc16d7e` 加交接工作区。补注前核对了 29 个已修改和 19 个未跟踪文件、空暂存区、2 个产品、756 个包及 40 个原生回放输入的 SHA-256。正式问题 4 项，全部开放，代码交 A 整改。 [A 交接清单](../../../../build/d16-t04/a-handoff/handoff.json)
- **B 实际运行**　用交接的 Release 原生探针重放正常组，退出 0。Forward、Forward+、Deferred 均通过 MASK、BLEND 与透射的实体断言；Pending 期间没有 Map，失败前缀保留原色，三个读回槽占满后可恢复，TAA 点击跨后续颜色票据仍可交付。四项反例的实际入口与结果见各 CR。 [B 正常回放](../../../../build/d16-t04/b-review/native-control.log) · [源码入口探针](../../../../build/d16-t04/b-review/SourceProbe.cpp) · [有序输入探针](../../../../build/d16-t04/b-review/InputProbe.cpp) · [图与 Shader 对照探针](../../../../build/d16-t04/b-review/GpuProbe.cpp)
- **注释结论**　B 编辑了 19 个产品源码、Shader 或 CMake 文件。与交接前副本逐文件核对，去除注释和空行后有效代码及指令一致。`StaticViewportPick` 用产品工具在 Debug、Release 分别重编，输入摘要随注释变化，两配置的顶点和片元模块摘要均与各自交接版本一致。现有实现的职责和失败状态已补注，整改引起的变化随原 CR 再核对。
- **验证边界**　B 的原生回放使用 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。CR-003 使用同机能力注入；CR-004 的 schema 和缺项片元仅在本地夹具中。双配置整产品构建、启动和 A 的其余原生组引用已核对的交接记录。本轮未运行其它 GPU、Vulkan 或整改后的最终验证。 [A 检查记录](tasks.md#a-local-evidence)
- **A 整改交接**　四项自检及正常拾取回放通过。B 可按原编号核对修正、更新后的注释及匹配产物。独立签收后进入 A 最终验证、规格同步与归档。 [整改证据](tasks.md#a-correction-1)
- **B 第一次整改复核**　同一 `v2.0` 基准。编辑复核记录前，核对 36 个已修改文件、19 个未跟踪文件、空暂存区及完整 diff。4 个产品与构建工具、42 个生成接口文件、756 个包、50 个原生输入及清单登记的日志均匹配。B 使用核对后的 Release 可执行探针、独立夹具和配置目录运行六组回放，全部退出 0。正常组再次覆盖三条渲染路径、失败前缀、读回槽压力与跨 TAA 帧的交付。平台仍限本机 Intel OpenGL 4.6；Debug 产品和其它设备未在 B 轮重跑。 [整改交接清单](../../../../build/d16-t04/a-correction-1/handoff.json) · [B 正常组回放](../../../../build/d16-t04/b-recheck-1/normal.log)
- **代码与注释结论**　原四项整改已通过。新增的 Shader 工具改动包括 `BuildDriver.cpp`、`Interface.hpp/.cpp`、`Reload.cpp`、`ProductVariants.hpp/.cpp`、Shader CMake 规则和 `StaticForward.json`。已核对变体名传递、原始 schema 摘要和最终 ABI 的区别；非法基底的拒绝边界留待 CR-005 修正。B 本轮的产品源码编辑仅补充 `EditorSession.cpp` 和 `Runtime/Frame.cpp` 两处流程的注释。可按 CR-005 单项交回 A，最终签收及任务 5.3 保持待办。
- **A 第二次整改交接**　CR-005 自检通过。B 可按本次清单核对基础声明和派生接口的校验顺序、失败保留行为及匹配产物。 [验证记录](tasks.md#a-correction-2) · [整改清单](../../../../build/d16-t04/a-correction-2/handoff.json)
- **B 最终签收**　CR-001 至 CR-005 全部通过，代码行为和相关注释均已验收。B 核对了交接时的 36 个已修改文件、19 个未跟踪文件、空暂存区及完整 diff，4 个产品与工具、42 个生成接口文件、756 个 Shader 包、45 个原生回放输入均与清单相符。本轮保留 A 对生成器和接口文档的注释，签收仅更新本问题单与 change tasks。 [签收清单](../../../../build/d16-t04/b-recheck-2/signed-inputs.json)
- **B 原生与包验证**　Debug、Release 的基础与拾取包均通过正式工具检查，两配置的拾取顶点、片元模块摘要沿用首审对照。B 在本机 Intel OpenGL 4.6（驱动 32.0.101.6129）独立运行 Release 源码热重载与正常组。377 个角色随票据 2273 发布到第 2 代，票据 2277 读回 ID 3 并选中预期实体。正常组通过三条渲染路径、迟到结果丢弃、失败前缀和槽复用。双配置整产品构建及启动复用 A 的匹配记录；原生覆盖限本机 OpenGL。 [包检查](../../../../build/d16-t04/b-recheck-2/packages.log) · [源码热重载](../../../../build/d16-t04/b-recheck-2/reload.log) · [正常拾取](../../../../build/d16-t04/b-recheck-2/normal.log)
- **交回 A**　任务 5.3 已签收。A 按此版本执行 6.1 最终验证、6.2 规格同步与归档，并在归档成功后重置活页。 [任务清单](tasks.md#b-recheck-2)
