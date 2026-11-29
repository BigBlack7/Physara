# Spec Delta

## MODIFIED Requirements

### Requirement: Assemble the supported visible draws before graph execution

Forward SHALL 使用已准备的 View、对象与可见 Primitive 集，交付预解析的有序 Draw、批次、资源版本、索引区间、绑定和 Pipeline。支持的 OPAQUE、MASK 和核心 BLEND 绘制 SHALL 使用实际生效材质。超出本 profile 的可见 Primitive SHALL 有可定位的原因，已有可绘项仍可明确标记降级后合成。仅有不可绘项时返回带原因的不可用结果。构图和执行 SHALL 消费帧内准备值，执行只按本图权限访问资源和录制命令，Pipeline、布局和 Shader SHALL 在执行前就绪。

#### Scenario: Render supported primitives alongside an unsupported route

- **WHEN** 一个可见场景同时包含 OPAQUE、MASK Unlit、核心 BLEND 与需要当前不透明扩展着色家族的 BLEND Primitive
- **THEN** 前两项使用各自真实几何及材质参与遮挡。核心 BLEND 进入共享后段颜色合成。需要扩展着色家族的 BLEND 按实际源槽报告受限原因，其他可绘项继续交付

#### Scenario: Reuse fixed preparation after the source scene has advanced

- **WHEN** 一份已封存的帧引用确定的场景快照与几何，CPU owner 随后有其它场景或资产版本可用
- **THEN** 此图的 Draw 只消费原准备代及许可范围，后续准备按后来版本产生自己的 Draw

#### Scenario: Admit a cold geometry range before optional page growth

- **WHEN** 帧槽上次提交已完成，新可见集需要冷几何，当前余量与安全槽可回收的绘制容量合计足够容纳实际几何、材质和绘制输入
- **THEN** 当前区间与可选增长分别准入。容量只够必要准备时，新页取当前区间所需字节，本 View 同帧交付实际可绘项。对端已获准的预留和其他在途槽的存储继续保有

### Requirement: Consume the live froxel upload of the same view

Forward+ 的不透明受光颜色 Pass SHALL 读取本 View 同轮图上传写出的完整参数及三个结构化块，并使用同轮完整灯表和对应的阴影引用。图 SHALL 有精确的写版本、读用途和读范围。只有存活的 Froxel 消费者 SHALL 驱动该组原生上传。全灯颜色、表面准备、阴影生产、单灯诊断及后处理 SHALL 有各自实际使用的绑定。仅有不受光表面或背景时 SHALL 能由共享阶段交付颜色及所需深度。失败的图 SHALL 按真实提交保存已发工作所引用的资源和上传区段。

准备被拒或未选入图的 View SHALL 在仍可追加的上传批次中撤回其独占写入及额度。对仍有需求的候选 SHALL 保留可共享的生产者，失去所有候选消费者时 SHALL 归还其上传额度。后继需要未接受的资源时 SHALL 能重新建立对应生产者。

#### Scenario: Use separate view inputs and remove uploads with their consumer

- **WHEN** 主视图和离屏视图读取同次冻结场景，只有一路存在存活的 Forward+ 受光颜色 Pass，随后取消该 Pass 的最后一个实际输出消费者
- **THEN** 第一轮只有对应 View 的四个块参与原生上传与颜色绑定，每块由唯一生产者写出。取消消费后这组上传失去活性，另一路和仍被实际消费者读取的共享资源维持自己的访问合同

#### Scenario: Release unconsumed geometry within a shared upload budget

- **WHEN** 同一冷帧中的第二路 View 在登记仅自己需要的几何后被拒，另一 View 仍需共享几何和自己的 Froxel 数据
- **THEN** 只剩该 View 可用的生产者及其额度，未被它消费的上传不阻塞后续准入。被拒 View 用合法输入恢复时，所需但尚未接受的几何重新取得生产版本

#### Scenario: Protect the primary view's fixed upload demand during peer admission

- **WHEN** 同一帧的主 View 可独立交付，随后规划的离屏 View 可生成网格及绘制输入，但连同它的固定 Froxel 写入无法满足批次上限
- **THEN** 主 View 的固定需求已经纳入准入，离屏 View 的超限不影响主 View 的输出。主 View 收尾使用同额的实际写入，共享上传仍只计一次

#### Scenario: Retry a viable offscreen view after the primary plan releases its upload demand

- **WHEN** 附加 View 在规划时因上传额度被拒，主 View 随后在收尾阶段因 Pending 或 Failed 归还先前的额度
- **THEN** Runtime 允许附加 View 使用同一工作集重试一次。可独立交付的附加 View SHALL 能提交自己的正常输出，共享生产者保持单次计费，原生补备遵守同帧额度

## ADDED Requirements

### Requirement: Composite core alpha blend in one shared ordered stage

在单样本的正常场景颜色中，系统 SHALL 支持有效材质为核心 metallic-roughness 或标准 Unlit 的 BLEND。它们可使用各自适用的标准基色、纹理变换和发射输入。有效材质需要 IOR/specular、clearcoat、sheen、anisotropy 或 iridescence 着色家族时，该 BLEND 组合 SHALL 交付可定位的受限原因并保留实例的有效参数，按既有跳过合同处理。单独的表面与阴影诊断只消费其现有用途所需的 Draw。

每个 View SHALL 以变换后 Primitive 包围盒中心的稳定相机空间正向深度为依据，按远到近提交 BLEND Draw。同深时按实体下标、实体代和源 Primitive 槽升序。批次仅可包含排序后相邻且完整状态兼容的 Draw，批内命令及实例次序 SHALL 保留合成顺序。

Forward、Forward+ 和 Deferred SHALL 在该 View 的不透明颜色、所需辅助着色和天空之后使用同一透明阶段。BLEND SHALL 加载上游工作色，用对应的最终不透明 D32 进行只读 Reverse-Z `GreaterOrEqual` 比较，并以预乘覆盖率的 `over` 合成 RGB。目的色的访问由附件加载与混合声明，深度和目的几何覆盖 alpha 保留原值。显示和显示前 HDR 读回 SHALL 使用该 View 实际合成的颜色版本。

在受光模式下，核心 BLEND SHALL 消费同一冻结 View 的完整可见灯集及该模式需要的阴影和环境输入，沿用共享表面、BRDF、间接光与预曝光自发光。阴影接收沿用现有不透明与 MASK caster 的可见性，BLEND Draw 只产生颜色。Unlit 及其他材质颜色预览使用各自既有的颜色求值，随后按相同覆盖及顺序合成。

#### Scenario: Composite the same visible layers across the three opaque paths

- **WHEN** 同一单样本场景的两层透明色跨越不透明接收面、MASK 孔及天空，另有一层在不透明深度之后，三种路径分别正常接受同一视角及曝光
- **THEN** 透明重叠处按实际背景与从远到近的 `over` 得到预显示 HDR，深度之后的片元不改变像素。目的覆盖 alpha、D32 和不透明表面仍来自各自匹配的上游版本，有效矩形外维持原底色

#### Scenario: Preserve an order that conflicts with state grouping

- **WHEN** 同一 View 中远近两项具有兼容绑定，中间隔着不同状态的透明项，且另有相同深度的重叠实例
- **THEN** 隔开的两项保留中间项的合成位置，同深结果遵循稳定身份。在相机使深度次序交叉后，实际颜色与命令顺序随该 View 的新排序变化，合并其它相邻兼容项时仍保持原顺序

#### Scenario: Shade transparent receivers in the current working domain

- **WHEN** 核心 BLEND 的镜像双面实例接收有限局部光、来自 MASK caster 的阴影和非单位曝光下的环境光与自发光，另有 Unlit BLEND 对照
- **THEN** 分别切去灯、阴影或环境所得差值体现对应的共享受光响应，发射的可见贡献应用一次预曝光及一次覆盖率。Unlit 只使用其基色响应和覆盖，BLEND 实例无额外影图深度
