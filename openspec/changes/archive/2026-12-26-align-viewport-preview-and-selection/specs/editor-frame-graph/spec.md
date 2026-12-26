# Spec Delta

## MODIFIED Requirements

### Requirement: Compose editor overlays from matched graph outputs

编辑叠加已开启、主视口实际消费普通受光图像且配对输入可用时，Editor SHALL 在同一正常图内声明需要的编辑叠加生产者。其读取 SHALL 指向本次同一 View 的实际物理显示色、配对的只读 SceneDepth 和所需的当前帧资源。编辑合成色 SHALL 供本图 UI 采样。物理显示色与编辑合成色 SHALL 各有明确版本。图内版本与绘制资源 SHALL 沿现有帧槽、准入和提交寿命管理。附加离屏 View 与类型化物理预览各消费原有生产角色。

关闭编辑叠加、视口隐藏、全裁剪、显示材质或阴影诊断、测试图、占位以及安全 UI 时，编辑叠加 SHALL 缺席，不产生该分支专用的绘制、上传、轮廓目标与图标候选。用户主动关闭 SHALL 不报告叠加故障。合格的普通受光点击仍可按需产生独立几何拾取。选择、图例和叠加开关 SHALL 不写入场景 HDR、深度、时域历史或干净 ViewOutput。窗口输出只包含实际交付的界面与编辑标记。叠加独有的准备未就绪或其存活工作单独超出额度时，准备 SHALL 给出原因，并在开放录制前选择无该叠加的正常候选，只在其余图工作完整有效时交付当前物理颜色。编译、执行及提交的通用失败继续按既有安全 UI 和前缀收拢合同处理。叠加读取和写入 SHALL 使用公开 RHI 及图的声明权限。

#### Scenario: Keep a peer view when the main viewport loses its consumer

- **WHEN** 普通主 View 有叠加需求，面板随后隐藏或完全裁剪，且同场景的另一离屏 View 仍有实际导出请求
- **THEN** 主路叠加的目标、上传和 Draw 都没有实际工作，另一 View 仍按自己的相机、布局和提交结果交付物理显示色

#### Scenario: Recover from a missing overlay program or excess overlay budget

- **WHEN** 当前主视口拥有可交付的正常图，只有叠加子图的程序或资源准入暂不可用，之后恢复
- **THEN** 不可用期间以自己的读写关系交付正常场景色并报告叠加原因。条件恢复时使用同一 token 采样本帧匹配的编辑合成色，其他 View 和时域生产身份继续沿原合同确认

#### Scenario: Keep available physical work when editor costs cross a budget

- **WHEN** 普通主 View 及其现有读者可交付，合入存活的编辑叠加后才超过共享上传或单 View 附件额度
- **THEN** 省去该编辑工作并报告原因，保留原有物理效果、存活预览和附加 View。只有手柄几何超过 UI 额度时，普通 UI 及正常视口继续提交，该次图像只确认实际交付的输入资格

#### Scenario: Rebuild the same sealed UI without upload-limited gizmo geometry

- **WHEN** 已封存普通 UI 可与物理视口及其读者一起准入，合入手柄的顶点及索引才超过设备上传容量
- **THEN** 同一封存帧可省去手柄几何与绘制后重新准入，实际提交确认普通 UI、正常视口和原有物理读者。该次票据携带手柄省略原因，恢复绘制以前的票据不授予新按下资格

#### Scenario: Remove only the optional work in a clean viewport

- **WHEN** 同一有效场景、取景、采样和画质下关闭编辑叠加，随后在普通受光图点击模型，再进入阴影诊断
- **THEN** 关闭叠加时普通颜色继续被采样，编辑标记没有新增工作，点击仍有匹配的几何拾取和单像素复制。阴影诊断不触发拾取。干净视图和独立出口不混入编辑器内容

#### Scenario: Keep a delivered gizmo distinct from a delivered icon overlay

- **WHEN** 叠加已开启，但同轮图在录制前因预算只省去图标合成或只省去手柄，随后恢复
- **THEN** 原因与实际缺少的部分对应，仍可交付的部分保持原合同。未呈现的图标不拦截几何，未呈现的手柄不能启动拖拽，恢复后各自按新图重新获得资格

### Requirement: Schedule picking as a bounded normal graph readback

正常主 View 的合格请求 SHALL 按需声明图内 ID 光栅生产者及显式单像素 Copy→Staging 消费者。ID 与复制 SHALL 使用同图匹配的 View、几何、相机和布局，图标确认读取该图的配对代表深度。仅拾取所需的附件、程序、上传和复制 SHALL 受现有图准入与真实存活工作的额度约束。空闲、诊断、旧输出安全 UI 和无主视口消费者的图中 SHALL 缺席拾取工作。

在途 staging、查询和捕获表 SHALL 有明确容量。全部在途位置忙或正常分帧原生准备尚未覆盖本次拾取所需的所有程序变体时，SHALL 最多保留仍有效的最新未提交点击。等待期间主色继续交付，界面标明正在拾取。后续按原额度非阻塞推进，全部就绪且来源仍匹配才生产 ID 和一次复制。发生程序拒绝、覆盖不配对或硬容量失败时 SHALL 终止该请求并保留选择。仅拾取的准备或硬容量拒绝 SHALL 有可定位原因，并在录制前以普通图候选保留其余合格输出。实际执行、提交或设备失败 SHALL 沿帧失败及资源退休合同处理。

#### Scenario: Keep the pick branch live only for the matching request

- **WHEN** 相同场景先运行空闲帧，再接受合格点击，随后主视口隐藏而离屏 View 继续渲染
- **THEN** 只有点击对应的正常主 View 图具备存活的 ID 与单像素复制，离屏 View 和普通合成继续交付各自输出

#### Scenario: Continue without an unavailable optional pick producer

- **WHEN** 拾取专用程序被拒绝、覆盖不匹配或实际准备超过拾取专用硬预算，其它主 View 和窗口资源有效
- **THEN** 该请求以可诊断失败收束，正常候选仍能提交物理色和其它已获准的图工作

#### Scenario: Preserve a cold click across bounded preparation

- **WHEN** 一次合格点击需要多种顶点布局、绕序或图标程序，当轮原生准备额度只能完成其中一部分
- **THEN** 普通视口正常提交，未就绪时不声明拾取复制。同取景连续帧可继续准备，全部就绪后仅为原点击提交一次复制。新点击、改选、冻结或图像映射失效立即撤销旧需求
