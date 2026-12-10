# Spec Delta

## MODIFIED Requirements

### Requirement: Keep input responsive during suspension and retire on exit

窗口最小化或 framebuffer 为零时 Runtime SHALL 先处理事件及输入清理，跳过正常帧槽取得、UI 帧构建与新提交。正常运行中的回收 SHALL 在所属线程和有效 context 上推进。等待编辑器确认未保存文档的关闭意图时 SHALL 保持现有帧槽与回收规则。窗口关闭得到授权或达到 poll limit 时 SHALL 停止发出新帧，按设备的完成与关闭协议处理最后的已接受或未获可靠票据的访问。

#### Scenario: Resume from a suspended window with current metrics
- **WHEN** 窗口在有未退休工作的情况下最小化，并以新的有效像素范围恢复
- **THEN** 暂停期间不为新帧占槽或分配替代目标，事件和非阻塞回收继续，恢复后的正常帧使用当前尺寸及可安全取得的槽

#### Scenario: Keep the slots valid while a close decision is pending
- **WHEN** 原生窗口请求关闭有未保存修改的文档，任一帧槽仍有未退休的工作，用户随后取消关闭
- **THEN** 等待确认及取消期间只按真实完成复用槽，等待界面和继续运行使用既有帧槽与事件等待协议

#### Scenario: Close with the last frame still outstanding
- **WHEN** 窗口关闭已获确认或达到 poll limit 时仍有在途使用
- **THEN** 结束待用的帧准备并停止提交，保活涵盖最后的实际访问，正常关闭等待真实设备收拢，失败则按既有退出协议保留主因
