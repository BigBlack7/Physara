# Spec Delta

## MODIFIED Requirements

### Requirement: Keep hierarchy interactions bound to their original targets

工作区 SHALL 在普通和窄栏布局中保留检索、添加、改名、显隐、拖放和删除入口。可编辑内容为空、无匹配、不可用或被拒时有可辨反馈。控件、草稿与拖动 SHALL 绑定发起时的文档和实际目标，不能用名称、可见行号或释放时的新选择替代。只有明确放到当前合法目标才可重挂。操作搜索框、编辑名称、点击行内动作、拖放及取消的输入不得穿透到下方视口。

改名 SHALL 可通过 Enter 或明确的确认动作提交一次，Esc 或取消放弃。目标或必要前提失效、文档冻结或替换、失焦或暂停 SHALL 结束相应未提交操作。恢复后旧释放、旧确认和同位置替代控件不能产生编辑。无关异步反馈不得重置正在编辑的文字、焦点或当前目标。普通保存进行中允许继续合法编辑，原保存结果只确认其捕获版本。改名后的未保存提示 SHALL 与当前文档的内容判定一致，保留该改名期间的其它修改。

#### Scenario: Edit a name while the tree updates

- **WHEN** 在窄栏给一个长名称对象改名，期间收到异步反馈，用户输入 W、E、R、F 和 Delete 再确认，另在搜索框执行同类输入并取消
- **THEN** 输入仅交给文本控件。原目标收到一次确认的完整名称，检索没有改变文档，选择和取景未被快捷键改变

#### Scenario: Lose a drop target or a draft while its row is recycled

- **WHEN** 拖动或改名期间，目标因删除后撤销、切换文档、失焦或暂停而失效，列表原位置又显示同名行。另将一行释放在视口或空白区
- **THEN** 旧操作结束，迟到的确认或释放不能写入恢复后的对象或另一文档。没有明确落点的释放不改父级，不发起拾取或导航

#### Scenario: Distinguish an open freeze from a save in progress

- **WHEN** 打开场景冻结原文档时尝试新增、改名、显隐、拖放与删除，另在正常保存捕获快照后提交一次改名
- **THEN** 冻结期间无文档修改，恢复后须重新操作。后一次改名可正常接受，保存成功后仍与捕获内容不同的名称保持未保存提示。仅撤销该改名且其它内容均已匹配时提示消失

#### Scenario: Keep a remaining View edit visible after undoing a rename

- **WHEN** 在已保存文档改主 View 曝光再改名，按 Ctrl+Z 撤销改名、再次撤销曝光，再用 Ctrl+Y 重做
- **THEN** 改名撤销后星号仍在，曝光也恢复后才消失。重做后再次出现，文件与活动路径均未改变
