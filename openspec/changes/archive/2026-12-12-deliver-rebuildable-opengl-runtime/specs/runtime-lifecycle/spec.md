# Spec Delta

## ADDED Requirements

### Requirement: Resolve the installed workspace from the running product

已安装的产品 SHALL 从实际可执行文件所在位置确定本副本的 `Assets` 根和本配置的 Shader 包位置。整体搬移后，普通可见模式和隐藏模式 SHALL 使用同一资源定位规则及同一带编辑器的渲染入口。默认启动 SHALL 展示空文档并允许随后打开场景。工作目录、作者机器路径、旧构建及缓存 SHALL NOT 成为隐式资源来源或写入退路。工作区布局和截图 SHALL 保持各自的用户目录语义。产品 SHALL 仅在显式请求开发源码时尝试启用源码热重载。

#### Scenario: Launch a relocated directory from an unrelated working directory

- **WHEN** 用户将完整安装目录移到含空格及中文的路径，从另一个含同名资源的目录无参数启动，再用同一程序执行隐藏有界运行
- **THEN** 普通启动显示可交互的停靠编辑器及空场景状态，隐藏运行在可绘制时也通过正式 UI 和宿主。两次都使用搬移后的同配置资源并能正常退出，工作目录中的同名文件未被采用或改写

#### Scenario: Run without the development checkout

- **WHEN** 用户在没有 Shader 源码和旧缓存的环境中打开可用场景，随后在另一会话显式指定不可用的开发源码根
- **THEN** 普通会话通过随包资源取得有效输出，无开发源缺失告警。显式请求的会话给出可辨的热重载失败原因，仍可使用有效的随包程序

### Requirement: Report installed resource failures at their actual consumption boundary

产品 SHALL 在资源首次需要时按其职责报告失败，有限长度的诊断 SHALL 标明受影响的资源或角色及实际原因。基础 UI 初始化失败 SHALL 保留首因并有序退出。交互会话中，场景包、资产或文档写入失败 SHALL 保留可用编辑器及仍有效的状态，不得将失败请求报告为已呈现或已保存。缺项 SHALL NOT 通过另一配置、工作目录或源码树中的同名文件静默补齐。

#### Scenario: Lose the required editor package

- **WHEN** 本配置的基础 UI Shader 包缺失或不兼容，其他位置存在同名有效包
- **THEN** 启动诊断可定位基础 UI 包及失败原因，程序释放已取得的资源并退出 1，没有报告编辑器呈现成功

#### Scenario: Lose a shader first requested by a scene

- **WHEN** 基础 UI 可用，用户首次请求某受光路径时缺少所需的场景包，随后选择资源齐全的受支持路径
- **THEN** 编辑器保留响应并显示缺失角色和原因，缺包请求没有新的正常受光输出。后续合法请求可取得匹配的实际呈现

#### Scenario: Save to a location without write access

- **WHEN** 用户编辑已打开的文档后向不可写的场景目标执行另存，随后改用本副本中可写的新目标
- **THEN** 首次失败显示写入原因，保留原路径、原文件和未保存状态，没有向其他目录写入替代场景。仅后一次匹配当前版本的成功写入更新文档路径和保存状态
