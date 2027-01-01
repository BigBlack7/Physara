# Spec Delta

## MODIFIED Requirements

### Requirement: Explain ordinary and contact shadows for each light

Render 的阴影区 SHALL 允许逐灯查看名称、可辨身份、灯型、当前可见准备、所需级联或面、获准的逻辑层及缺席原因。普通阴影开关、过滤、请求与计划边长、每 View 请求及有效预算、已用层跨度和逻辑字节可对照。未获整组时 SHALL 说明该灯的需求与具体限制，能区分预算、设备、非主方向光、无覆盖、隐藏或裁剪、禁用及尚无匹配准备。Object 的选灯说明 SHALL 与对应记录一致。可查实际受光使用的层和票据，不能由计划或单灯诊断推定。

接触阴影 SHALL 将 Off、Low、High 请求与是否有可用普通阴影主方向光组、有效不透明受光消费者及屏幕输入联系起来。只将已接受的追踪工作归给匹配的主方向光，指明灯、档位、步数上限、工作量及票据。关闭、退回中性、未确认和有效追踪可区分。普通阴影请求与接触档位均随作品保存，切换任一项不得代改另一项。`Render > Shadows` 及随包指南 SHALL 一致列明普通阴影的保存项和接触档位，区分仅供本次查看的预览、级联与局部灯诊断。设备上限、当前计划与已接受结果须与保存值分开。

#### Scenario: Identify the rejected group and recover all six faces

- **WHEN** 参考三灯都有覆盖、方向光四级、设备允许 16 层，开启普通阴影并固定 32 MiB，先取 1024 再改 PCF 512
- **THEN** 在 1024 下可查方向光四层、聚光一层、仅余三层容不下点光六面，点光仍贡献直接光。512 下三组共十一层，逐面可查。已接受的受光结果分别对应实际过滤、层与票据，切换诊断不改变普通阴影预算或层级中的选择

#### Scenario: See contact eligibility before and after switching ordinary shadows

- **WHEN** High 接触请求已保存而普通阴影关闭，在有完整不透明受光输入和可用容量的参考场景启用 PCF 512，确认追踪后查看点光诊断，再回到普通受光并关掉普通阴影
- **THEN** 起初可见缺少主方向光组的原因与开启位置。正常追踪后只有主方向光标为 High、上限 16 步。局部灯和诊断不继承接触结果，诊断期间仍能查原受光票据。关闭普通阴影后请求保留，新普通帧确认中性和原因

#### Scenario: Keep a diagnostic rejection separate from ordinary lighting

- **WHEN** 请求点光诊断时该灯超预算，随后为它恢复整组，再隐藏或删除该灯并用同名灯替代
- **THEN** 无组时可查该灯的拒因和实际交付的基础画面。完整接受诊断后能辨认六面和诊断身份。失效后原回执不能归给替代灯，用户仍可退出诊断

#### Scenario: Distinguish saved settings from inspection on reopening

- **WHEN** 在 `Render > Shadows` 调整过滤和预算，查看级联或单灯诊断后保存并在新进程重开，再对照随包指南
- **THEN** 能识别随作品保存的开关、过滤、边长、距离、级联数、分割权重、过渡、逻辑预算和接触档位。诊断只供查看。重开请求物理受光，当前分配和实际消费可分别核对，未确认时不把旧票据标为当前结果

#### Scenario: Explain an omitted point group after restoring a smaller budget

- **WHEN** 三灯都有覆盖且设备允许 16 层，以 PCF 512、四级方向光、8 MiB 和 High 保存重开，再将预算恢复为 32 MiB
- **THEN** 受限时可见方向光四层和聚光一层，点光需六面、仅余三层，整组缺席但仍有直接光。有合格追踪输入时主方向光仍可使用 High。恢复后可查点光的全部六面和对应新受光票据
