# Spec Delta

## ADDED Requirements

### Requirement: Schedule picking as a bounded normal graph readback

正常主 View 的合格请求 SHALL 按需声明图内 ID 光栅生产者及显式单像素 Copy→Staging 消费者。ID 与复制 SHALL 使用同图匹配的 View、几何、相机和布局，图标确认读取该图的配对代表深度。仅拾取所需的附件、程序、上传和复制 SHALL 受现有图准入与真实存活工作的额度约束。空闲、诊断、旧输出安全 UI 和无主视口消费者的图中 SHALL 缺席拾取工作。

在途 staging、查询和捕获表 SHALL 有明确容量。全部在途位置忙时 SHALL 最多保留仍有效的最新未提交需求，等待非阻塞复用。仅拾取的准备或硬容量拒绝 SHALL 有可定位原因，并在录制前以普通图候选保留其余合格输出。实际执行、提交或设备失败 SHALL 沿帧失败及资源退休合同处理。

#### Scenario: Keep the pick branch live only for the matching request

- **WHEN** 相同场景先运行空闲帧，再接受合格点击，随后主视口隐藏而离屏 View 继续渲染
- **THEN** 只有点击对应的正常主 View 图具备存活的 ID 与单像素复制，离屏 View 和普通合成继续交付各自输出

#### Scenario: Continue without an unavailable optional pick producer

- **WHEN** 拾取专用程序没有就绪或实际准备超过拾取专用预算，其它主 View 和窗口资源有效
- **THEN** 该请求以可诊断失败收束，正常候选仍能提交物理色和其它已获准的图工作

### Requirement: Complete and retire exactly the submitted pick readback

运行时 SHALL 在成功执行图内像素复制、关闭录制并取得接受该次复制的非零提交票据之后捕获该提交的 EventQuery。运行时 SHALL 等待后续轮的非阻塞 Poll 确认该票据完成，再映射该次 staging，按返回的真实行跨度取得已复制的整数并结束映射。有效查询未完成 SHALL 保持 `Pending`。缺少复制、有效提交或查询关联，或实际 Poll、Map 与 Unmap 出错，SHALL 结束受影响的结果交付并报告失败。

取消或取代 SHALL 立即撤销选择结果的消费资格。已发复制、图资源和 staging SHALL 继续由原提交及已有退休机制保护，实际安全后才复用。没有有效票据的已发前缀 SHALL 沿受控退出处理。正常拾取过程 SHALL 只使用非阻塞轮询，窗口暂停与退出遵循既有宿主寿命合同。

#### Scenario: Poll a delayed completion without observing another result

- **WHEN** 复制已经接受而查询在后续轮暂未 ready，同一 Graphics 队列继续接受正常帧
- **THEN** 查询持续指向原提交，早期保持 `Pending` 且无 Map，实际完成后只借用与该复制对应的像素一次

#### Scenario: Supersede a request while its copy still owns the slot

- **WHEN** 旧点击的复制仍在途，用户发出更新点击且读回位置用尽
- **THEN** 旧结果失去消费资格，staging 仍受在途保护，仅保留最新有效意图并在安全复用后继续

#### Scenario: Refuse a failed copy or a rejected graph submission

- **WHEN** 正常图已经发出部分工作，但复制、录制恢复或提交失败，后续安全图仍可能获得一个有效票据
- **THEN** 拾取无法借用安全图票据交付旧数据，已发前缀的退休和受影响请求的失败各自完成
