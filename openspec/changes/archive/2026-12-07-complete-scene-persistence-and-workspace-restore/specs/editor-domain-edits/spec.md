# Spec Delta

## MODIFIED Requirements

### Requirement: Replay completed edits with undo and redo

会话 SHALL 在有界历史中按完成顺序保存实际编辑及其可重放的原值和末值。Undo 和 Redo SHALL 通过原字段或 Scene 领域事务入口重放，并在该请求被 owner 接受后移动历史记录。恢复实体时 SHALL 重建运行期身份，通过稳定 ID 复原本条记录负责的领域引用，包括受该事务影响的主 View 相机请求。新完成的有效编辑 SHALL 清除被分叉的 Redo 记录。成功切换或关闭文档 SHALL 退役旧编辑历史及选择，保留会话实际布局。输出准备结果和窗口原生设置 SHALL 各自管理其状态。

#### Scenario: Undo and redo an interleaved sequence
- **WHEN** 比例和主视口显隐分别完成有效编辑，用户连续执行 Undo 再执行 Redo
- **THEN** 两个 owner 按反序撤销和原序重做，每次仅修改对应字段，视口有效输出继续按当前比例请求的实际准备和接受结果发布

#### Scenario: Replace the redo branch with a new edit
- **WHEN** Undo 后存在可重做记录，用户完成另一项实际改变字段的编辑
- **THEN** 新编辑成为最新可撤销记录，原分支的 Redo 不再可用

#### Scenario: Replay a scene edit after restoring its target
- **WHEN** 实体被编辑后删除，用户撤销删除再撤销该字段编辑，然后依次重做
- **THEN** 恢复的实体取得新 handle，历史在同一文档按稳定 ID 通过相同领域入口应用，删除和对应相机引用处理随重放保持一致

#### Scenario: Expire the previous document's edit history
- **WHEN** 编辑记录、选择或旧文档请求仍存在，另一文档成功打开或新建，或者当前文档成功关闭后重新打开
- **THEN** 旧记录与身份无法作用于新文档，即使新文档恰好含同名或同 ID 实体，当前工作区布局保持原状

### Requirement: Instantiate models from an eligible editor import

工作区 SHALL 从资源根下的 `Assets/Models` 接受只读 glTF/GLB 路径与可选的源 scene 下标，通过共享资产服务请求模型。会话 SHALL 至多持有一个待实例化的导入意图，提交时同时核对操作、活动 Scene 和准确的资产请求身份。只有匹配的已发布 CPU 版本且文档可编辑时，才 SHALL 在可提交的编辑边界原子创建一棵独立实例子树，作为一笔可撤销编辑。模型导入 SHALL 显示正在加载、CPU 就绪待提交、已实例化、失败或取消的实际进度与可用诊断。已实例化状态 SHALL 与视口的 GPU 等待、拒绝和实际输出确认独立。

取消导入、已接受的 New/Open/Close Scene 或会话终止 SHALL 撤销该导入意图的实例发布资格，保留其它消费者的共享资产请求。准入失败、模型加载失败、请求代失效或实例化失败 SHALL 显示有界原因，活动 Scene 和历史保持有效。正常再次导入同一源可复用不可变记录并创建新的独立实例。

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
