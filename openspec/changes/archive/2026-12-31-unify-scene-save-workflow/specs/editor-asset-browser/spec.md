# Spec Delta

## ADDED Requirements

### Requirement: Reflect a successfully saved scene in its project catalog

首次保存、另存成功或普通保存重新创建场景文件后，仍处于原项目的工作区 SHALL 使 Assets 与场景选择器自动取得能反映这次提交的目录。目录未显示时可在下次需要时更新。目标仍存在且位于完整刷新范围时，用户 SHALL 能在相应目录和筛选条件下找到并打开实际文件，无须手动重扫或重进项目。更新不得强行跳转目录、清空筛选、替用户打开场景或改变实体选择。

目录更新与保存分别反馈。提交前的旧观察不能证明新文件不存在或刷新已完成。目录刷新被拒、取消、失败或不完整时 SHALL 说明实际状态并可重新刷新，保留已经成功的保存结果。未提交的草稿不得作为新场景发布。切换项目后旧项目的更新不得改变新项目目录。

#### Scenario: Find the new file despite an earlier in-flight scan

- **WHEN** 用户在一次目录刷新尚未返回时成功另存到子目录，较早的结果没有该文件，随后在 Assets 和打开选择器查找
- **THEN** 两处最终都能按适用目录与筛选找到新文件并打开已保存内容，未要求用户重扫。旧结果不会造成永久缺项，原来正在浏览的其它目录和查询保持可用

#### Scenario: Keep publication separate from catalog refresh

- **WHEN** 用户取消一次另存，另一次写入失败，随后成功另存但目录更新失败或被截断，之后恢复条件并重新刷新
- **THEN** 前两次不虚构新文件。第三次活动路径和最近记录仍反映成功保存，用户能辨认目录限制并恢复。完整刷新后条目对应实际新文件

#### Scenario: Keep delayed catalog results in the saving project

- **WHEN** 用户先在甲项目保存后切换到乙项目，乙项目有同名目录，甲的目录结果迟到
- **THEN** 实际保存与最近场景归甲，乙只展示自身文件。重进甲时仍能按它的实际目录找到新场景
