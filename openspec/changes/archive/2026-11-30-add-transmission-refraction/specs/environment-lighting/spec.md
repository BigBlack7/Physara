# Spec Delta

## ADDED Requirements

### Requirement: Replace indirect transmission radiance by screen availability

受支持薄壁的间接透射 SHALL 根据该片元的透射方向、经 IOR 调制的粗糙度和屏幕可用性取得辐亮度。屏幕项 SHALL 使用同次透明前背景的预曝光 RGB。环境项 SHALL 查询同代预滤波环境、有效朝向和配套的 mip 映射，应用该 View 的环境强度及预曝光各一次。环境未启用时环境项为零。视野退路使用照明环境，天空显示按背景生产合同。

屏幕与环境 SHALL 按背景取样范围在同一工作域形成一份间接透射辐亮度，并乘一次有效基底透射预算与基色 tint。完全可用时用背景，取样位置无效或越界时用环境，靠边的粗糙取样按有效范围过渡。所需背景未能交付的计划 SHALL 遵循 View 的准备和失败合同。环境镜面、自发光、未透漫反射及直接 BTDF SHALL 使用各自预算和权重。

#### Scenario: Observe the environment contribution in the unavailable footprint

- **WHEN** 同一非对称背景在矩形内部和边缘被粗糙薄壁采样，环境颜色可辨且可切换朝向、强度或关闭，另有一档曝光对照
- **THEN** 内部透射取透明前图案，边界欠缺部分使用配套环境方向与预曝光亮度，关闭环境时该部分为零。可表示的间接透射贡献随本轮曝光成比例，屏幕与环境除共享基底透射预算外各按其生产域结算
