# Spec Delta

## ADDED Requirements

### Requirement: Admit contact shadows only for a live opaque lighting consumer

每个 View SHALL 通过类型化入口持有和校验独立的 Off、Low 或 High 请求。新 View 缺省 Off，非法档位 SHALL 报告原因并保留原请求。准备 SHALL 根据当前实际颜色分支、已准入的主方向光、完整不透明表面、设备能力及所需屏幕输入决定有效状态。只有存活的正常不透明受光消费者 SHALL 驱动接触专用 Pass、附件和上传。Off、无合格消费、无主方向光有效组或输入不可用时 SHALL 使用现有中性接触路径。共享表面与深度级数 SHALL 由所有实际存活的读者决定。

在录制前可恢复的可选准备或容量拒绝中，该 View 的可用中性候选 SHALL 继续消费已有阴影图，并报告效果退回的原因。重试 SHALL 按实际选用的 View 和读者重算资源，保持其余读者所需工作。其它 View SHALL 继续按各自实际准入独立交付。已发命令和图执行错误 SHALL 按既有失败合同结算。

#### Scenario: Prune contact work with an independent screen reader still live

- **WHEN** 正常受光 View 使用接触阴影及 AO 或独立表面预览，随后撤去接触请求或普通受光读者，仍有自身存活的其它屏幕读者
- **THEN** 接触专有工作随其消费者消失，共同表面与被其它读者使用的深度级仍正确交付。只有独立表面或透明受光时，没有接触专有工作。

#### Scenario: Recover an optional contact capacity rejection independently

- **WHEN** 两路 View 从同一 Scene 使用不同的接触请求，其中一路的接触候选超过可恢复容量，且该路的普通阴影图候选可接受
- **THEN** 受限路只确认其实际接受的单位接触因子和容量原因，原阴影图仍被正确消费。另一 View 的当前状态取自自己的可接受候选。额度恢复后，受限路按本轮有效请求和配对表面重新追踪。

### Requirement: Confirm contact usage with the accepted color that consumed it

已接受接触状态 SHALL 与实际普通颜色的 Scene、View、请求版本、渲染矩形、灯身份、相关 Shader 生产身份和提交票据配对。关闭或退回中性时 SHALL 发布该次普通颜色对应的实际中性状态。候选等待、取消、拒绝、独立预览、诊断和安全 UI SHALL 保留上一份相同场景的普通颜色接触回执。视口颜色的可读性与替换 SHALL 继续遵守既有 ViewOutput 合同。

本 View 的颜色兼容判断 SHALL 反映实际接触生产的配方与相关程序。普通颜色对同一接触生产具有连续的前驱资格时 SHALL 按既有兼容规则接续。接受不同有效档位、有效灯或相关配方后 SHALL 按已有边界更新对应历史资格。当前尚未被消费的请求 SHALL 与已接受生产分开。

#### Scenario: Preserve an accepted contact result through an unaccepted change

- **WHEN** 一路 View 接受 Low 颜色后请求 High，经历未接受候选和级联诊断，随后恢复并接受匹配 High 的普通颜色
- **THEN** 继任普通颜色接受前仍可辨认 Low 的票据与状态。接受切换以实际 High 消费确认接触档位和颜色兼容身份，只结算该 View 的历史。
