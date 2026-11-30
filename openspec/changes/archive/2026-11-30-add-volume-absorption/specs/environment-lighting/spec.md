# Spec Delta

## MODIFIED Requirements

### Requirement: Replace indirect transmission radiance by screen availability

受支持的薄壁及体积间接透射 SHALL 根据该片元的透射方向、经 IOR 调制的粗糙度和屏幕可用性取得辐亮度。屏幕项 SHALL 使用同次透明前背景的预曝光 RGB。环境项 SHALL 查询同代预滤波环境、有效朝向和配套的 mip 映射，应用该 View 的环境强度及预曝光各一次。环境未启用时环境项为零。视野退路使用照明环境，天空显示按背景生产合同。

屏幕与环境 SHALL 按背景取样范围在同一工作域形成一份间接透射辐亮度，并乘一次有效基底透射预算与基色 tint。完全可用时用背景，取样位置无效或越界时用环境，靠边的粗糙取样按有效范围过渡。所需背景未能交付的计划 SHALL 遵循 View 的准备和失败合同。环境镜面、自发光、未透漫反射及直接 BTDF SHALL 使用各自预算和权重。

活动体积 SHALL 使用该片元估计出口的屏幕可用性，并以同一 IOR 所得的折射方向查询环境退路。背景和环境的替换完成后，间接透射 SHALL 施加一次与逐灯共享的 Beer–Lambert 透过率。零光程和无限距离仍按各自辐亮度输入工作。其它间接项及曝光合同继续适用。

#### Scenario: Observe the environment contribution in the unavailable footprint

- **WHEN** 同一非对称背景在矩形内部和边缘被粗糙薄壁采样，环境颜色可辨且可切换朝向、强度或关闭，另有一档曝光对照
- **THEN** 内部透射取透明前图案，边界欠缺部分使用配套环境方向与预曝光亮度，关闭环境时该部分为零。可表示的间接透射贡献随本轮曝光成比例，屏幕与环境除共享基底透射预算外各按其生产域结算

#### Scenario: Attenuate indirect radiance once across the screen to environment transition

- **WHEN** 有色体积在屏幕内部、背景中心被前景遮挡处和屏幕外分别得到可辨背景与照明环境，同一个光程有有限/无限距离及 +1 EV 对照
- **THEN** 体积对各位置的透射贡献按同一光程衰减，失效背景由对应方向的环境替换。可表示的预曝光 RGB 随曝光成比例，环境镜面、正面受光和发射各沿自身权重
