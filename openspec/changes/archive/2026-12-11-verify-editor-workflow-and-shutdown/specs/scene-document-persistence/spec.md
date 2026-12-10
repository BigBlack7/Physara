# Spec Delta

## ADDED Requirements

### Requirement: Complete an edited scene round trip through the product workspace

用户从正常工作区打开有可绘静态实体的项目场景后，编辑器 SHALL 在同一会话中支持主 View 导航、实例材质与灯光编辑、静态操纵、撤销和重做、渲染路径与效果切换、视口拾取及截图。视口 SHALL 依据实际接受的场景、View 请求和图像更新。请求仍在准备或回退时 SHALL 显示相应状态，保留画面的身份仍归原接受结果。

用户保存并重开后，文档 SHALL 恢复已保存的稳定实体及资产引用、层级与本地变换、实例覆盖、灯参数、主 View 导航姿态和支持的已保存渲染请求。实际生效的渲染配置 SHALL 由新文档的准备和接受结果确定。选择、编辑历史、活动手势、图像回执和依附旧文档的异步资格 SHALL 按各自寿命退役。独立的本机工作区布局 SHALL 仍可使用。

#### Scenario: Edit and replay a lit scene opened from the workspace
- **WHEN** 用户打开有可区分静态实例和灯的文档，导航至可用的受光视口，在面板提交实例材质和灯参数，并用 Gizmo 提交变换，随后撤销并重做该变换
- **THEN** 后续接受的画面与编辑后的姿态、材质和灯状态相符。一次完成的拖动在历史中可作为一次操作重放，未编辑实例的同源状态保持原值

#### Scenario: Use accepted render settings and consume their asynchronous outputs
- **WHEN** 用户在同一文档切换受支持的渲染路径和效果，随后在匹配的受光视口点击可选实体，并从工作区发出有效截图请求
- **THEN** 当前实际画面、设置回执和对应来源可辨认。完成的拾取只应用到其有效选择意图，完成的截图文件与其冻结来源和原请求相符。等待拾取或截图期间，仍有资格的工作区操作继续推进

#### Scenario: Restore the saved edits as a new document lifetime
- **WHEN** 用户另存该编辑版本，等待匹配的保存成功，关闭场景并通过工作区打开保存后的文件
- **THEN** 新文档恢复保存的实体、覆盖、灯和主 View 请求，重新取得匹配的可用场景画面。旧选择、历史和过期的拾取或主 View 截图结果无法作用于新文档。原场景和模型来源仍可独立打开
