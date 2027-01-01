# Spec Delta

## ADDED Requirements

### Requirement: Keep model source validity separate from the scene savepoint after refresh

模型刷新、查看、取消和保留旧版 SHALL 不修改活动文档的持久化内容或保存点。即使当前内容与保存点相同，固定模型与实际来源不符或无法核验时，Save 与 Save As 仍须拒绝写出对应快照，说明受影响模型、源 scene 及原因并提供恢复入口。保留旧版只在会话内维持旧引用，不把旧模型写回来源、复制进场景或赋予下次打开资格。

普通采用、确认重建及其 Undo、Redo 后，工作区 SHALL 按当时实际固定的 v1 引用与其他创作值重新判断未保存状态。仅排版变化引起的不同 `sourceVersion` 同样参与比较。每次保存须独立核验所捕获的固定来源和实际依赖。已观察到的冲突不能永久禁止重试，先前的通过也不能替代本次核验。成功只确认该次捕获的内容，失败不推进保存点、不改变活动路径、既有目标或最近记录。

#### Scenario: Keep an old model even when the scene is unmodified

- **WHEN** 已保存的作品仍固定旧版，用户仅改变模型 JSON 空白并刷新，选择保留，再分别尝试保存和另存
- **THEN** 无其他编辑时仍无星号。磁盘源仍不匹配时两次写入都被拒绝，已有目标保持原字节，不产生新作品。可定位原模型并重新处理，直接重开旧文件仍须通过原来源检查

#### Scenario: Restore the original source or explicitly adopt the new one

- **WHEN** 在保留后恢复完全匹配的原始文件和依赖并重试。另在新版来源有效时分别完成兼容采用或明确重建，再保存并冷重开
- **THEN** 恢复原输入可消除该来源障碍，不要求先换绑。采用或重建后相对旧保存点有修改。成功文件记录实际生效的组、源版本、稳定引用及仍适用的覆盖，冷重开还原这些内容，无须新增 v1 字段

#### Scenario: Recheck the endpoint after undo and redo

- **WHEN** 从已保存的旧组采用或重建至新版，在另存前撤销，磁盘仍为新版。随后重做、保存，再撤销和重做
- **THEN** 首次撤销恢复旧内容且无其他修改时无星号，保存旧端仍因源不符受阻。重做后可保存新版。成功后再撤销显示修改，重做至新版清除星号。各次历史移动不改磁盘，不复活过期的覆盖或关闭决定

#### Scenario: Check the snapshot when the source or binding changes again

- **WHEN** 采用后到保存核验前依赖再次改变，或一次旧绑定的保存已成功提交但回执到达前活动组已换绑
- **THEN** 前者不能沿用采用时的检查，拒绝失配写入。后者只确认已经提交的旧快照和路径，当前内容与它不同仍显示未保存，不批准过期的跟进动作
