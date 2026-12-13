# Spec Delta

## MODIFIED Requirements

### Requirement: Keep exported ranges available at the end of the plan

导出 SHALL 保留所声明的版本、范围和外部用途，并把该范围的图内存储保留到图尾交接。若仍会执行的较新写入覆盖导出所需的任何部分，编译 SHALL 报告导出版本和冲突写入并拒绝计划。无活性的写入和不相交的写入不能使该导出失效。有效的导入版本可直接导出，计划 SHALL 保留其外部身份、允许范围以及进出状态。

纹理 `ShaderRead` 导出 SHALL 具备所选范围的同格式采样视图能力。`Presentation` 导出 SHALL 满足宿主要求的完整结束状态。OpenGL 的 `PresentColor` 要求 `ShaderResource`，Vulkan 借入的窗口目标要求 `Present`。计划 SHALL 校验本次窗口角色、范围、样本、格式能力和完整出口，不能根据导入方自行填写的结束值放宽宿主要求。呈现能力不授予采样用途。

#### Scenario: Export an old version only while its content survives

- **WHEN** 输出指定旧版本，较新写入在一个图中被裁剪，在另一个图中因独立输出而存活并覆盖该范围
- **THEN** 前者交接所请求的旧版本，后者报告冲突并拒绝计划

#### Scenario: Compile only the presentation contract of the selected host

- **WHEN** 对相同单样本颜色格式，OpenGL 要求可采样出口，Vulkan 提供只支持颜色附件与传输的窗口图像并要求 Present
- **THEN** 两个合法计划分别通过。交换两种结束状态、追加冲突状态或对不具采样用途的图像声明采样时，图在执行前拒绝并定位到相应资源或出口，不要求 Vulkan 窗口图像额外支持采样
