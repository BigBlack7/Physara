# Spec Delta

## ADDED Requirements

### Requirement: Explain settings against the image they produced

World、Shot 和 Render SHALL 分清当前合法请求、准备或拒绝原因、视口所示图像和最近接受的对应结果。World 说明环境源、标定与实际照明和天空用途。Shot 说明当前请求的相机、投影、镜头与曝光及已接受的相机和曝光。Render SHALL 标明当前取景来源，按路径与质量、阴影、屏幕效果、成像分组，保留六种基础预览与三条路径、渲染比例、色散质量、普通阴影和诊断、接触阴影、AO、SSR、雾、景深、Bloom、AA 和调色。各项可查请求、有效值及差异原因，保留已有工作量、限制和来源说明。

声明画面配置 SHALL 依据对应 View 真正采样的输出。尚待接受的候选、正常交付、只读旧图、诊断、测试图和占位 SHALL 可区分。最近接受值须带原场景、目标及票据等必要身份，尚无对应记录时明示未确认。旁路、退路、准备或另一 View 的成功 SHALL NOT 覆盖请求、创建历史或代替匹配确认。

#### Scenario: Follow a camera and environment edit through an old image

- **WHEN** 参考场景正常显示后，用户依次将方向灯从 96 lux 改为 48 lux、曝光补偿从 0 改为 +2 EV、只关天空。其间新候选等待或失败，视口沿用旧色，随后接受新图
- **THEN** 三处分别说明真实灯值、曝光、环境用途，灯名不随数值重写。请求与旧画面的原曝光、天空和票据可分辨。新图确认后照明仍用环境，天空已停用。逐次撤销和重做只恢复对应字段

#### Scenario: Compare requested effects with a diagnostic and a fallback

- **WHEN** 有效路径仍为 Forward 时主 View 请求另一条路径，保有 AA 和非中性调色，切入材质或阴影诊断再返回物理受光
- **THEN** Render 保留路径请求与准备原因。旧路径交付只确认其实际配置。诊断时可读出真实模式、AA None 和调色旁路。恢复后按匹配受光输出票据显示实际路径、AA、调色、显示配置及渲染和输出尺寸

### Requirement: Explain ordinary and contact shadows for each light

Render 的阴影区 SHALL 允许逐灯查看名称、可辨身份、灯型、当前可见准备、所需级联或面、获准的逻辑层及缺席原因。普通阴影开关、过滤、请求与计划边长、每 View 请求及有效预算、已用层跨度和逻辑字节可对照。未获整组时 SHALL 说明该灯的需求与具体限制，能区分预算、设备、非主方向光、无覆盖、隐藏或裁剪、禁用及尚无匹配准备。Object 的选灯说明 SHALL 与对应记录一致。可查实际受光使用的层和票据，不能由计划或单灯诊断推定。

接触阴影 SHALL 将 Off、Low、High 请求与是否有可用普通阴影主方向光组、有效不透明受光消费者及屏幕输入联系起来。只将已接受的追踪工作归给匹配的主方向光，指明灯、档位、步数上限、工作量及票据。关闭、退回中性、未确认和有效追踪可区分。普通阴影的会话设置与可保存的接触请求须可辨，切换任一项不得代改另一项。

#### Scenario: Identify the rejected group and recover all six faces

- **WHEN** 参考三灯都有覆盖、方向光四级、设备允许 16 层，开启普通阴影并固定 32 MiB，先取 1024 再改 PCF 512
- **THEN** 在 1024 下可查方向光四层、聚光一层、仅余三层容不下点光六面，点光仍贡献直接光。512 下三组共十一层，逐面可查。已接受的受光结果分别对应实际过滤、层与票据，切换诊断不改变普通阴影预算或层级中的选择

#### Scenario: See contact eligibility before and after switching ordinary shadows

- **WHEN** High 接触请求已保存而普通阴影关闭，在有完整不透明受光输入和可用容量的参考场景启用 PCF 512，确认追踪后查看点光诊断，再回到普通受光并关掉普通阴影
- **THEN** 起初可见缺少主方向光组的原因与开启位置。正常追踪后只有主方向光标为 High、上限 16 步。局部灯和诊断不继承接触结果，诊断期间仍能查原受光票据。关闭普通阴影后请求保留，新普通帧确认中性和原因

#### Scenario: Keep a diagnostic rejection separate from ordinary lighting

- **WHEN** 请求点光诊断时该灯超预算，随后为它恢复整组，再隐藏或删除该灯并用同名灯替代
- **THEN** 无组时可查该灯的拒因和实际交付的基础画面。完整接受诊断后能辨认六面和诊断身份。失效后原回执不能归给替代灯，用户仍可退出诊断
