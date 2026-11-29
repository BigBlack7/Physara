# Spec Delta

## MODIFIED Requirements

### Requirement: Assemble one complete opaque subgraph from live demand

同一冻结 View 的正常图 SHALL 通过统一的表面准备及不透明光照入口选用一个已就绪的策略。Forward SHALL 用完整可见灯集合，Forward+ SHALL 用本 View 的共享 Froxel 及全灯退路，两者沿用普通前向表面合同。Deferred SHALL 使用最终配对 GBuffer 和 D32 交付核心照明与等深辅助颜色，实际受光项使用本 View 同一 Froxel 及退路。三路 SHALL 交付同一有效矩形的 RGBA16F 工作色、配对单样本 D32 和实际阶段身份，接续共享天空、按需排序透明及显示。独立表面请求和普通颜色的附加表面仍遵循其各自的准备与读回合同。

所需准备角色 SHALL 来自当前候选的真实材质、阴影、环境和显示消费者。待选策略的原生键 MAY 按共享准备额度推进。本轮图 SHALL 声明选用策略的工作，存活消费者 SHALL 驱动其私有上传及附件。已获准的共享资源和其它 View 的实际需求 SHALL 保持可交付。Forward 或仅表面且无独立受光消费者的计划 SHALL 无专属 Froxel 写入。Forward+ 和 Deferred 的不透明受光消费者 SHALL 使用本 View 的同次 Froxel 生产者，每组包含参数及三个结构化块。只有 Unlit 或天空的 View SHALL 保持现有底色、辅助颜色和覆盖合同。

正常颜色中所需的 BLEND SHALL 随本 View 的选用策略组成同一就绪计划，消费当轮冻结的排序、材质、工作色及深度。受光 BLEND 可独立驱动本 View 的全灯及其实际使用的环境和阴影输入。只有存活的实际 Froxel 消费者才驱动对应块。无透明颜色消费者时 SHALL 无透明 Pass 及其独占准备或上传。仅存在受支持的 BLEND 时 SHALL 能用同 View 的初始化背景及 D32 交付正常颜色。

BLEND 所需准备未就绪时 SHALL 按现有计划状态报告原因。可执行且包含所需透明后段的原有效策略可随本轮输入正常交付，其余情况沿用有读取资格的上次输出或既有占位。构图或执行失败 SHALL 按图失败合同保留上一接受记录，已发工作按真实提交和完成条件保活。只有本 View 的匹配正常提交 SHALL 确认实际合成、参绘角色与票据。裁剪及拒绝须归还失去消费者的额度，仍由其它计划使用的版本继续由实际持有者保护。

#### Scenario: Use the real surface and color producers on each accepted strategy

- **WHEN** 同一冻结静态场景含核心受光、MASK 与不受光辅助表面，View 先后正常接受三种策略
- **THEN** 各次图及生产身份对应实际选用的表面、光照和后段。前向图使用其完整灯表或 Froxel 消费，Deferred 图使用最终表面和辅助等深用途，颜色与配对 D32 交付到同一显示链

#### Scenario: Keep only uploads and attachments with a live consumer when a candidate is dropped

- **WHEN** 主 View 的 Deferred 候选等待、被拒绝或被替换，当前 Forward 继续交付，同一帧的另一 View 有存活的 Froxel 受光消费者
- **THEN** 主 View 的待选表面、私有常量和 Froxel 不进入已提交的 Forward 图。另一 View 可读取自己的完整四块上传，共享生产者按实际读取保留。此后主 View 接受 Deferred 又切回 Forward 时，附件及图写入随真实选用策略变化

#### Scenario: Prepare lighting when blend is the only lit demand

- **WHEN** Forward+ 或 Deferred View 的正常颜色只含受光 BLEND，随后把该目标切至独立表面诊断，或使其不再有可见颜色消费者
- **THEN** 正常颜色有初始化背景、只读深度及匹配的全灯输入，无仅因 BLEND 产生的 Froxel 写入。取消颜色消费后，透明 Pass 及其独占准备和上传消失，仍有效的其它 View 或不透明生产者继续可用

#### Scenario: Preserve truthful composition while one view cannot prepare blend

- **WHEN** 一个 View 的 BLEND 所需角色或共享额度未就绪，另一 View 仍有完整的正常计划，随后第一路恢复就绪
- **THEN** 等待或拒绝的计划不发布部分透明颜色或新材质票据。可用的原有效策略及另一 View 按各自实际需求完成。恢复后以第一路真实接受的合成结果确认该角色

#### Scenario: Honor granted residency through either view's finish order

- **WHEN** 主路的有效策略可取得当轮所需驻留，离屏路因可见集改变需要更多驻留，设备余量无法同时满足两路的有效策略，离屏进入先收尾分支
- **THEN** 离屏资源分配仍保护主路已获准的字节和条目。可交付的主路取得新票据，未获准的路保留上一接受结果并报告实际容量原因

#### Scenario: Retry a peer after a successful switch releases residency

- **WHEN** 离屏 View 首次因驻留额度未能完成准备，主路成功选用更轻的策略并释放了一部分预留，使余量足以完成离屏准备
- **THEN** 离屏沿用冻结的输入和同一帧的 Shader 预算重试一次。两路以匹配的同帧票据确认实际选用的计划，离屏的透明角色随正常颜色提交更新

#### Scenario: Reprepare a peer after its early finish is rejected

- **WHEN** 已规划的离屏 View 先收尾，因主路预留而未取得驻留容量，主路随后因准备等待撤回并释放足够容量
- **THEN** 离屏沿用冻结输入和同一帧的原生 Shader 预算重新规划及收尾一次。离屏以自己的新票据确认实际透明角色，主路保留上一接受票据
