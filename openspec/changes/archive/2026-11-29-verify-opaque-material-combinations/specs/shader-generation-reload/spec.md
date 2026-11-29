# Shader Generation and Reload Delta

## ADDED Requirements

### Requirement: Resolve readiness for the finite opaque material combinations

产品目录 SHALL 依据受支持的有限材质颜色家族提供全灯或 Froxel、Direct 或 Physical 的实际环境需求及阴影配方所需角色。受支持的 lit 叠层匹配现有 IOR/specular、clearcoat、sheen、sheen + clearcoat、anisotropy、iridescence、iridescence + clearcoat 家族。连续材质数值、单槽变换、贴图存在性及可共用的基底组合 SHALL 通过既有材质输入求值，无额外角色排列。Forward+ 与 Deferred 的扩展颜色在相同输入配置下 SHALL 消费相同的 Froxel 颜色角色。

当前设备上的组合受光配置 SHALL 在实际需要的程序、ABI、反射资源和原生绑定限额校验通过，且相应 Pipeline、表面、覆盖及光照配方、图资源和上传准备就绪后才有资格进入正常图。绑定限额 SHALL 按实际活动阶段、采样纹理与 sampler 对及合计资源核对。不可用情况 SHALL 给出实际角色或资源和等待或拒绝状态。独立的表面或诊断结果 SHALL 沿其所需资源交付，颜色准备状态由实际的受光计划确定。

冷包及热候选 SHALL 按扩展颜色角色核对必需的顶点属性、阶段间插值和片元输入，包含独立 IOR/specular 的 UV0 与 UV1。支持 IOR/specular 基底的角色 SHALL 用实际反射的图像与 sampler 配对确认镜面强度图和镜面色图各自只使用本槽的 sampler。合格配方仍须通过实际设备限额。

候选代 SHALL 校验必需的产品包及已变化扩展角色的 ABI、反射与设备绑定准入，包含当前 View 未选但在目录声明的颜色角色。候选当前需要的原生 Pipeline 及配方 SHALL 随完整代在预算内准备。在任何必须检查失败时，当前有效代与兼容计划保有资格，错误 SHALL 指明候选程序和原因。旧代仍可完成已接受的图形工作，组合可用状态仅归属于实际生效代的可执行计划。

#### Scenario: Admit the declared color families using actual device limits

- **WHEN** 使用正式包准备受支持的 lit 组合，所需阶段在相同逻辑槽使用不同 sampler 或同时引用阴影和环境采样
- **THEN** 相关颜色角色只在实际阶段及合计资源处于设备限额且完整计划就绪时可用。超限或缺项给出可定位原因，独立表面输出仍依据自己的配方

#### Scenario: Keep a complete active generation through a failed combination candidate

- **WHEN** 旧代正常交付某个组合，新候选遇到变更扩展角色的编译失败或设备绑定拒绝，包括当前画面未选的角色，随后修复输入并完成准备
- **THEN** 候选等待或失败有对应角色和诊断，期间继续使用完整兼容旧代。完成后所需角色、Pipeline 和配方按一次代发布生效，相应组合颜色需由此代的匹配正常票据确认

#### Scenario: Reject a missing UV varying or crossed specular samplers

- **WHEN** 独立 IOR/specular 包缺少活动的片元 UV1，或其两个镜面图与 sampler 交叉配对，且尝试冷准备或作为本 View 未选中的热候选角色
- **THEN** 两条入口拒绝对应角色并定位片元缺项或错误配对。正常旧代继续提交，合法包恢复后由新的正常颜色票据确认镜面槽的 UV 选择
