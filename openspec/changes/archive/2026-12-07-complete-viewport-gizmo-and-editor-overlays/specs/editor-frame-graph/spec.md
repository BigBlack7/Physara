# Spec Delta

## ADDED Requirements

### Requirement: Compose editor overlays from matched graph outputs

主视口存在存活的正常图像消费且配对输入可用时，Editor SHALL 在同一正常图内声明需要的编辑叠加生产者。其读取 SHALL 指向本次同一 View 的实际物理显示色、配对的只读 SceneDepth 和所需的当前帧资源。编辑合成色 SHALL 供本图 UI 采样。物理显示色与编辑合成色 SHALL 各有明确版本。图内版本与绘制资源 SHALL 沿现有帧槽、准入和提交寿命管理。附加离屏 View 与类型化物理预览各消费原有生产角色。

视口隐藏、全裁剪或显示测试图、占位以及安全 UI 时，编辑叠加 SHALL 缺席。叠加独有的准备未就绪或其存活工作单独超出额度时，准备 SHALL 给出原因，并在开放录制前选择无该叠加的正常候选，只在其余图工作完整有效时交付当前物理颜色。编译、执行及提交的通用失败继续按既有安全 UI 和前缀收拢合同处理。叠加读取和写入 SHALL 使用公开 RHI 及图的声明权限。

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

## MODIFIED Requirements

### Requirement: Publish only accepted graph outputs

图执行成功 SHALL 交付所请求的版本和实际对象。场景与 UI 上传确认及 View 有效比例、尺寸和颜色代发布 SHALL 同时满足对应工作实际执行、当前图完整成功，以及本次宿主回执接受完整有效颜色。提交票据、帧槽、录制和准备值 SHALL 属于同一次工作。测试图与安全 UI 的 `NoSceneOutputs` 语义保持实际场景渲染记录。匹配的 Forward 预览获接受时 SHALL 确认本次场景、相机和布局，供该次输出的图像映射消费。

编辑合成被实际采样且其输入是当前正常主 View 物理颜色时，SHALL 视为对该物理颜色的实际消费。View SHALL 以本图确切物理颜色版本发布有效状态及可保留的输出。编辑合成色只属于当前图 UI。相机、深度和时域历史的配对继续使用自身的实际生产版本和本次正常接受回执。

构图、编译、执行、关闭或提交失败 SHALL 保留原始诊断, 结束该候选的 CPU 请求借用, 并阻止该候选成功输出发布。尚未发出命令时按安全 fallback 或归还取得的合同处理。已经发出的工作 SHALL 沿前缀提交或受控退出责任保活, 失败目标不得进入有效颜色复制和交换。交换结果继续独立于已经接受的输出发布。

独立安全 UI 图成功 SHALL 只确认自身实际执行且获匹配有效回执的 UI 上传。失败主图中的上传、候选 View 及读回 SHALL 不借用 fallback 的成功票据发布。安全图重复显示旧输出时 SHALL 保持原 View 有效比例、尺寸和颜色代, 不轮转场景历史。未执行、被裁剪或失败的 UI 或场景请求 SHALL 保留可重试数据和未确认状态，本轮 UI 元数据借用 SHALL 在下一次 UI 帧前结束。

#### Scenario: Accept a sampled view version with its matching submission

- **WHEN** 当前请求对应的视口版本实际被 UI 采样，图及关闭成功，宿主接受完整有效颜色
- **THEN** View 发布对应比例、像素范围及颜色代，相关已执行上传可确认，Forward 预览确认该次实际渲染记录，诊断图沿 `NoSceneOutputs` 合同处理，后续交换状态单独报告

#### Scenario: Preserve pending state when graph work fails

- **WHEN** 某图候选在命令发出前失败, 或已发上传后发生执行错误并只获得前缀票据
- **THEN** 该候选不发布有效颜色、上传完成或 View 有效设置, 首错可定位; 无命令候选结束后才可独立 fallback 或取消取得, 已发前缀及引用按真实完成或受控退出收拢

#### Scenario: Confirm retried UI work only from the successful fallback

- **WHEN** 主图取消后一个 UI 更新在安全图中重新准备并实际执行, 另一个请求未被安全图消费, 且安全图完整获接受
- **THEN** 只有安全图实际完成的更新被确认, 未消费请求仍待处理, 主图候选 View 和读回没有成功结果, 旧 View 输出和有效设置保持原值

#### Scenario: Accept the clean view through an overlay consumer

- **WHEN** 正常图先消费当前 View 的物理显示色以生成叠加，UI 从同图采样编辑合成色，且提交获接受
- **THEN** 窗口显示叠加，View 的保留色是对应的物理版本，TAA 和 SSR 各自发布其现有生产出口及配对深度。按原输入和 Shader 代比较时，叠加仅改变编辑器像素
