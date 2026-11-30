# Spec Delta

## MODIFIED Requirements

### Requirement: Replace indirect transmission radiance by screen availability

受支持的薄壁及体积间接透射 SHALL 根据该片元的透射方向、经 IOR 调制的粗糙度和屏幕可用性取得辐亮度。屏幕项 SHALL 使用同次透明前背景的预曝光 RGB。环境项 SHALL 查询同代预滤波环境、有效朝向和配套的 mip 映射，应用该 View 的环境强度及预曝光各一次。环境未启用时环境项为零。视野退路使用照明环境，天空显示按背景生产合同。

屏幕与环境 SHALL 按背景取样范围在同一工作域形成一份间接透射辐亮度，并乘一次有效基底透射预算与基色 tint。完全可用时用背景，取样位置无效或越界时用环境，靠边的粗糙取样按有效范围过渡。所需背景未能交付的计划 SHALL 遵循 View 的准备和失败合同。环境镜面、自发光、未透漫反射及直接 BTDF SHALL 使用各自预算和权重。

活动体积 SHALL 使用该片元估计出口的屏幕可用性，并以同一 IOR 所得的折射方向查询环境退路。背景和环境的替换完成后，间接透射 SHALL 施加一次与逐灯共享的 Beer–Lambert 透过率。零光程和无限距离仍按各自辐亮度输入工作。其它间接项及曝光合同继续适用。

RGB 质量的每个波段 SHALL 以本波段出口、方向和粗糙度分别决定透明前背景的可用份额。有效屏幕样本 SHALL 取对应预曝光通道。缺少的份额 SHALL 使用照明环境的对应方向、mip 和通道，使用该 View 的环境强度与预曝光各一次。各通道合成 SHALL 保有其对应的同一基底透射预算和一次体积吸收。环境关闭时只有有效屏幕份额供给间接透射。

#### Scenario: Observe the environment contribution in the unavailable footprint

- **WHEN** 同一非对称背景在矩形内部和边缘被粗糙薄壁采样，环境颜色可辨且可切换朝向、强度或关闭，另有一档曝光对照
- **THEN** 内部透射取透明前图案，边界欠缺部分使用配套环境方向与预曝光亮度，关闭环境时该部分为零。可表示的间接透射贡献随本轮曝光成比例，屏幕与环境除共享基底透射预算外各按其生产域结算

#### Scenario: Attenuate indirect radiance once across the screen to environment transition

- **WHEN** 有色体积在屏幕内部、背景中心被前景遮挡处和屏幕外分别得到可辨背景与照明环境，同一个光程有有限/无限距离及 +1 EV 对照
- **THEN** 体积对各位置的透射贡献按同一光程衰减，失效背景由对应方向的环境替换。可表示的预曝光 RGB 随曝光成比例，环境镜面、正面受光和发射各沿自身权重

#### Scenario: Replace only the unavailable channel footprint

- **WHEN** 同一 RGB 体积片元的一个波段取得可辨的背景，另一个投影被前景遮挡或移出矩形，另有靠边的粗糙取样。使用有色定向照明环境，切换该环境并增加一档曝光
- **THEN** 可用分量保留自己的屏幕贡献，遮挡或越界的分量取得其方向对应的环境值，边缘分量以自己的有效范围混合。关闭环境只移除相应退路份额，单档曝光变化使所有可表示的透射差值按当轮比例变化
