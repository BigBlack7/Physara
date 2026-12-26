# Spec Delta

## MODIFIED Requirements

### Requirement: Display an explicit unlit and material preview profile

Forward 预览 SHALL 在现有 View Settings 提供 Base Color、World Normal、Material Channels、Emissive、Direct Lighting 和 Physical Lighting 模式。基础 View 仍以 Base Color 初始化。交互编辑器每次成功打开场景时，主 View SHALL 随新文档请求 Physical Lighting 并退出前一文档的阴影诊断。此举保留打开文件的相机、曝光、路径、AA 和其它持久化请求，不增加历史或未保存修改。Open 失败、取消或过期 SHALL 不改变原文档的预览和阴影诊断。空文档启动、New、Close、向当前文档导入模型、离屏 View 和固定输入采样各自保持原有行为。

打开成功后的手动切换 SHALL 保持到用户另选模式或下次成功打开。退出单项阴影诊断仍恢复原基础模式。就地返回物理受光 SHALL 同时解除阴影诊断并请求 Physical Lighting。预览请求不得写入 v1 文件。等待、拒绝及只读旧图期间 SHALL 区分最新请求、实际显示的来源和失败原因，只有匹配的新输出按原接受条件确认实际模式。

Unlit 在各模式使用标准基色。其余已支持表面在四种诊断模式显示基色、世界法线映射、`R=AO/G=roughness/B=metallic` 或线性自发光，在 Direct Lighting 显示直接光结果。Physical Lighting SHALL 使用同一表面模型、完整直接光、DFG 与自发光，并按实际环境用途加入 IBL 和天空。场景省略环境时，Physical Lighting SHALL 交付带 DFG 补偿的直接光及自发光。工作颜色 SHALL 保持有限的线性值并保留附件可表示的超白值。Physical Lighting SHALL 由固定 ACESToneMapper/ColorGrading profile 得到 display-linear 颜色，包括该视图内 Unlit 表面所交付的基色。Base Color、World Normal、Material Channels、Emissive 与 Direct Lighting 仍 SHALL 用线性限幅 [0,1] 定义诊断显示颜色，诊断值的含义沿用其工作色合同。ViewOutput SHALL 提供 display-linear 采样语义，UI 沿现有合成与窗口编码合同消费。界面 SHALL 如实报告当前请求、正常图已接受模式、物理照明范围及显示 profile 的可用性。模式切换沿现有 View 运行请求处理，已有 v1 场景 SHALL 可直接恢复。

#### Scenario: Change material preview without rebuilding static storage

- **WHEN** 用户在同一已加载场景的现有视口切换到法线、材质通道或自发光预览
- **THEN** 当前匹配帧显示对应诊断值与模式标识，Unlit 保持基色，已驻留且解释相同的模型、纹理与实例行可复用

#### Scenario: Preserve an emissive value above display white in the working output

- **WHEN** 非 Unlit 表面在 Emissive 预览中产生附件可表示的线性自发光值大于 1
- **THEN** 工作颜色保留该值，视口采样得到固定映射后的显示线性颜色，颜色转换和窗口编码各在自己的边界生效

#### Scenario: Select Direct Lighting from the existing viewport

- **WHEN** 用户打开含灯和已支持表面的场景，主动选择 Base Color 再请求 Direct Lighting，随后切回诊断模式
- **THEN** 合法请求先在面板可见，正常图实际采样并接受后确认匹配的模式和色值，暂时不可用时保留旧输出资格，诊断颜色与 Unlit 的标准基色仍可得到

#### Scenario: Shade a scene without an environment in Physical Lighting
- **WHEN** 现有 v1 场景无环境请求，用户选择 Physical Lighting，并使用已支持的受光几何
- **THEN** 正常帧交付带核心 DFG 补偿的直接光和预曝光自发光，视口报告场景未配置环境，遮挡及有效图像矩形符合当轮 View

#### Scenario: Open a scene directly into physical lighting

- **WHEN** 用户首次打开有受光几何的 v1 场景，随后选择材质预览或阴影诊断，再成功重开同一路径或打开另一文档
- **THEN** 每次新文档首个未经用户改选的正常场景画面均为 Physical Lighting，原相机和画质请求恢复，未遗留旧诊断。进入后仍能自由切换六种预览

#### Scenario: Distinguish an unsuccessful open from an unavailable new image

- **WHEN** 原文档使用阴影诊断，用户取消打开或打开非法文件，随后成功打开合法文档但其首张受光图等待资源或遭遇拒绝
- **THEN** 前两次原文档和预览保持。最后一次新文档保留物理受光请求，展示实际原因与有来源的旧图或占位，恢复后才确认新画面，不把等待改记为基色成功

#### Scenario: Return to lighting without changing the saved scene

- **WHEN** 用户在 World Normal 上开启有效级联诊断，先正常关闭诊断，随后再次开启并使用返回物理受光动作
- **THEN** 首次关闭回到 World Normal。返回动作直接请求无诊断的 Physical Lighting，保留阴影质量、相机、文档保存状态和撤销历史
