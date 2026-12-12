# Spec Delta

## ADDED Requirements

### Requirement: Install a complete OpenGL product from clean configuration outputs

维护者 SHALL 能在声明的 Windows x64 工具链上，从仓库输入和空构建目录离线构建 Debug 与 Release，并按配置分别安装到新的独立目录。每份安装 SHALL 包含该配置的唯一产品程序、必需的基础 UI 资源，以及该次构建的全部正式 Shader 包，包括按需加载的路径、材质、屏幕效果及编辑器角色。除说明中列出的系统组件和图形驱动外，程序所需运行库 SHALL 随产品提供，可以直接链接进程序。两种布局均 SHALL 能在脱离源码、原构建目录、开发工具搜索路径及既有缓存后运行。

#### Scenario: Install each configuration from a clean build

- **WHEN** 维护者从没有历史产物的构建目录依次构建两个配置，并按说明分别安装
- **THEN** 每个目录中的程序和每个正式角色的包都与所选配置的当次产物相符，没有混入另一配置、目录中偶然遗留的包、生成工具、开发测试材料或缓存。仅复制完整安装目录即可在相应支持环境启动

#### Scenario: A required output is absent at installation

- **WHEN** 所选配置缺少一个按需使用的正式 Shader 包，而另一配置有同名文件
- **THEN** 安装失败并指出缺项，另一配置的文件不能补位。恢复所选配置的构建产物后可以重新得到完整安装

### Requirement: Deliver authorized reference inputs and offline user guidance

每份运行包 SHALL 提供 `Assets/Scenes/ForwardReference.scene.json` 及其原相对位置的 glTF、外部几何和 EXR，保留可核对的原始内容身份。随包资产 SHALL 限于有明确随项目分发依据的输入。交付材料 SHALL 覆盖实际使用的第三方组件、移植内容、内嵌资源及随包资产的来源、适用许可、版权与必要通知。用户 SHALL 可离线查明配置用途、环境和驱动要求、入口、可写位置、基本操作及常见失败的处理方法。

#### Scenario: Inspect a package without the repository

- **WHEN** 用户仅取得一份运行包并查阅其中的说明及许可
- **THEN** 能区分 Release 用户版和 Debug 本机验证用途，找到实际程序、示例及另存路径，了解安装和设备前提、资源缺失与写入失败的处置，并在包内找到对应许可正文和通知

#### Scenario: Establish the scope of bundled content

- **WHEN** 仓库同时含有四份已授权参考输入、其他来源或许可待核实的素材以及开发者自己的场景
- **THEN** 安装后的参考场景能解析全部依赖，内容与登记输入一致。未获随包授权的素材、个人场景和工作区设置均未被收录

### Requirement: Qualify the installed product against the declared OpenGL baseline

交付验收 SHALL 对应实际安装的候选、配置、资源、运行依赖和原生环境，包含两配置的无源码启动与退出，以及 Release 用户在可写副本中完成的真实编辑流程。支持声明 SHALL 能追溯到已验证的设备、三路径与抗锯齿组合、目标静态 glTF/GLB profile 和编辑器行为。当前实跑、匹配复用、失败及未覆盖项 SHALL 分开记录。未满足的必需条件 SHALL 阻止相应基线验收。

#### Scenario: Edit and reopen the installed reference scene

- **WHEN** 用户在搬移后的 Release 产品中打开参考场景，选择 Physical Lighting，修改一个可持久化的灯光参数，另存至新的项目场景路径，退出后重新启动并打开新文件
- **THEN** 主视口呈现与请求一致的正常受光结果，重开后可核对修改值、模型引用及有效画面，原四份输入未改变。保存和重开均使用该安装副本中的文件

#### Scenario: Resolve a gap in candidate evidence

- **WHEN** 较早的一次验收使用了不同的有效 Shader 输入或运行环境，或当前候选只有空编辑器的启动证据
- **THEN** 记录指出不匹配或尚未证明的交付行为，相关配置保持待验收，直至取得对应结果或能核实等效输入和条件的已有证据
