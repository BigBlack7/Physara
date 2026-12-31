# Spec Delta

## MODIFIED Requirements

### Requirement: Instantiate models from an eligible editor import

工作区 SHALL 从资源根下的 `Assets/Models` 接受只读 glTF/GLB 路径与可选的源 scene 下标，通过共享资产服务请求模型。会话 SHALL 至多持有一个待实例化的导入意图，提交时同时核对操作、活动 Scene 和准确的资产请求身份。只有匹配的已发布 CPU 版本且文档可编辑时，才 SHALL 在可提交的编辑边界原子创建一棵独立实例子树，作为一笔可撤销编辑。模型导入 SHALL 显示正在加载、CPU 就绪待提交、已实例化、失败或取消的实际进度与可用诊断。已实例化状态 SHALL 与视口的 GPU 等待、拒绝和实际输出确认独立。

取消导入、已接受的 New/Open/Close Scene 或会话终止 SHALL 撤销该导入意图的实例发布资格，保留其它消费者的共享资产请求。准入失败、模型加载失败、请求代失效或实例化失败 SHALL 显示有界原因，活动 Scene 和历史保持有效。正常再次导入同一源可复用不可变记录并创建新的独立实例。

双击、拖放、选择器和原导入操作 SHALL 使用同一实例化规则。活动项目和文档、对应源 scene、来源版本、已确认位置及操作须保持有效。创建成功后 SHALL 报告实例名称和可定位的根，能展开并编辑源子节点。没有更新选择意图时会话须选中新根，层级、对象属性、名称和合格的变换手柄指向同一个根。旧拾取、旧手柄和同名实体不得改变这一结果。加载期间的新选择、显式清空、重选同项或新拾取优先于自动选择，不影响其它条件仍满足的实例提交。用户可随即对新根显式聚焦，不自动切相机、切全局属性页或添加取景历史。

#### Scenario: Import a project model into the active scene
- **WHEN** 用户导入一个有效模型，CPU 记录发布后正有一项尚未结束的领域手势
- **THEN** 会话显示 CPU 就绪且等待实例化，手势结束后的有效编辑边界只提交一棵完整实例，导入报告可查看，一次 Undo 移除该实例，视口颜色仍须经自己的接受回执确认

#### Scenario: Reuse the same asset for two imports
- **WHEN** 用户完成一次导入后，再明确导入同一路径和源 scene
- **THEN** 两次各创建独立实体和各自的历史，选中并修改其中一个实例的创作值只改变该实例

#### Scenario: Discard a cancelled or superseded import
- **WHEN** 用户取消一个待实例化导入或已接受 New/Open/Close Scene，之后原模型的 CPU 结果仍到达
- **THEN** 原请求无法向任何活动文档添加实例或历史，其它使用同一资产请求的消费者仍可按原合同取得结果

#### Scenario: Report a rejected model without a partial instance
- **WHEN** 导入路径越界、模型无法加载，或该请求因其它资产操作推进源代而失效
- **THEN** 导入显示对应的失败原因，已有实体和选择保持有效，失败请求留下的旧 CPU 版本不能成为本次实例

#### Scenario: Rotate the new instance after selecting a light

- **WHEN** 先选中灯，另有更早的拾取尚未返回，在灯附近放置模型，随后旧命中或背景到达，再操作已显示的旋转手柄
- **THEN** 层级、Object 和手柄均指向新根，旋转仅改变该实例。撤销旋转后再撤销一次移除完整实例，灯保持原值。重做不复活旧手柄

#### Scenario: Respect a later selection while loading

- **WHEN** 加载期间另选实体、重选原灯、清空或发起更新的合格拾取，模型随后在视野外提交
- **THEN** 实例仅增加一次，完成反馈可以定位它，自动选择不覆盖更新的意图。新拾取仍按自身资格结算。显式选中新根后可用 F 聚焦整个子树，取景净变化独立可撤销

#### Scenario: Keep accepted placement separate from browsing

- **WHEN** 已接受模型导入后仅清空搜索或收起 Assets，另一次在提交前完整刷新确认来源缺失，或成功切换至同名项目
- **THEN** 仅改变浏览状态的导入仍按原来源与位置完成。缺失和换根的旧导入均不提交，不改选择或历史

## ADDED Requirements

### Requirement: Assign project images to the intended material slot or world

拖放、选择器、适用菜单和原路径入口 SHALL 使用相同的项目读取、目标校验、状态提示和历史规则。只接受受支持的 `Assets/Textures` PNG/JPEG 和 `Assets/Environments` EXR，按目标类别区分。等待时保留已生效值，可定位并取消原操作。只将合格的新确认作为替代请求。每次成功的净变化 SHALL 形成一笔可撤销、可重做的编辑，保留 v1 的项目相对引用。仅查看、无净变化、拒绝、取消、取代或失效不得产生相应编辑或清除可重做历史。CPU 完成、创作值已接受与当前画面实际采用须可区分。

对象页 SHALL 标出当前实例及源 Primitive 可接收的各材质槽、颜色域、通道和实际 UV 解释。以目标槽用途解释图像，保持已接受的采样器、UV 集和变换。无合格 UV、切线条件不满足、组合受限或类型不符时说明原因并保留原值。已确认的来源只在原实体代、固定模型、槽、原绑定和请求仍匹配时合入该槽的最新合法设置。改看另一对象不得重定向已确认请求。

World SHALL 无须实体选择即可设置环境，明确标识背景天空与照明。初次设置沿用两项均开的现有默认值，替换时保留当前合法用途、朝向和倍率。不得用预览曝光代替环境或主 View 参数。用途至少开启一项，移除仍为独立操作。

#### Scenario: Interpret one image differently in two slots

- **WHEN** 对共享模型的两个实例，向其中一个 Primitive 的基色和金属粗糙度槽分别拖入和选取同一张有通道标记的图像，等待期间修改合法采样设置并改看另一实例
- **THEN** 只有原目标改变，基色 RGB 按 sRGB、覆盖 alpha 按线性解释，线性 G 和 B 分别表示粗糙度和金属度。保留各自最新采样，另一实例和源模型不变。单次撤销仅回退最后完成的编辑

#### Scenario: Refuse or invalidate a texture assignment

- **WHEN** 向缺 UV 或无合格切线的受限槽尝试指派，向颜色槽拖 EXR，或在合法请求完成前清除同槽、替换来源、换固定模型、删除后撤销或取消
- **THEN** 不可接收时给出目标和原因，无改投或迟到回填。旧请求不覆盖新操作，失败可重新选择，原合法覆盖或继承状态仍按各次已接受编辑生效

#### Scenario: Assign and replace an environment without changing the shot

- **WHEN** 无选择时拖入有效 EXR，随后只保留照明并改动朝向、倍率，再用菜单和选择器换源，撤销、重做并另存重开
- **THEN** 首次可核对天空与照明，换源保留最新设置。每次只改场景环境，标定、请求用途及匹配普通帧的实际用途可查，主 View 曝光、雾和灯不变。重开可恢复同一项目引用与设置

#### Scenario: Discard an obsolete world request

- **WHEN** 已有环境时选中损坏或分类越界的输入，或在新 EXR 就绪前移除环境、取消、取代或更换文档，旧结果随后返回
- **THEN** 只有合法且未失效的操作能修改原场景。未被替换的既有环境可继续使用，主动移除不会被回填，失败不伪装成新图已绘制
