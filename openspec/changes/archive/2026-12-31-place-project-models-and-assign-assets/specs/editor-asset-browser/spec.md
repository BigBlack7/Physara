# Spec Delta

## ADDED Requirements

### Requirement: Use project assets directly or through a matching chooser

用户 SHALL 能从 Assets 的列表和网格直接使用当前项目资源，无须先 Load 或手输路径。双击 glTF/GLB 默认在世界原点新建实例，拖到视口指定位置。File > Import Model SHALL 提供同目录的模型选择器，可选原点或进入视口点选同样的落点。原 Instantiate 和显式项目相对路径导入继续可用。每条入口都能识别默认或明确选择的源 scene。用户显式查阅时能按名称和从零开始的编号选择，无默认且只有一项时沿用唯一项，无默认且有多项时须经明确选择才继续。

项目纹理 SHALL 能从 Assets 拖至对象页的材质槽，EXR 能拖至 World 的环境区域或从当前 EXR 的菜单直接指派。对象槽和 World 各有只选对应类别的选择器。所有选择器 SHALL 可区分同名来源，可导航、搜索、确认和取消，沿用项目目录的完整性提示。原手输、预览、打开场景、加载、卸载、刷新与采用各自独立。单击选择、滚动或筛选不启动模型正文读取或领域编辑。

#### Scenario: Place an unloaded model in either view

- **WHEN** 在列表中双击未登记的模型，再在网格中将同名但不同目录的模型拖入视口，另从 File 分别选取同样的来源与位置
- **THEN** 每次明确操作仅实例化所指来源一次。原点与所选视口点均可不拖动完成，来源相对路径、源 scene 和结果与对应直接操作一致，双击场景仍只打开场景

#### Scenario: Choose a particular scene before using a model

- **WHEN** 查阅一个有默认项的多 scene 模型并选择另一项，再双击另一个没有默认项的多 scene 模型，分别尝试取消和选择
- **THEN** 可核对名称、编号和默认项。显式选择对应的卡片、加载与实例使用同一项。缺少选择时可补选，无须猜编号，取消不创建实例

#### Scenario: Assign without dragging or entering a path

- **WHEN** 从材质槽选择一张 JPEG，再从 World 选择 EXR，并从另一张 EXR 的菜单换源，期间尝试取消选择器
- **THEN** 只列适用的项目文件，工具图标、模型内依赖和不匹配类型不作为候选。每次确认与相应拖放的目标、校验和历史相同，取消保留底区浏览位置、已接受值和在途的独立操作

### Requirement: Locate the project source of the current binding

用户 SHALL 能从新实例或其源节点、外置纹理槽及世界环境定位实际使用的项目路径，模型可核对所选源 scene。继承的模型图像须能辨认来自哪个模型，不冒充独立项目纹理。定位 SHALL 使目标在 Assets 中可辨，或说明缺失、目录不完整等原因，不把同名项或新版本当作原绑定。定位本身不加载、刷新、采用或改变场景选择及历史。

#### Scenario: Return to a source outside the current results

- **WHEN** 当前只显示另一目录的纹理，从使用处依次定位模型子节点、外置图像和 EXR，期间完整刷新确认一项缺失
- **THEN** 可见来源的目录、文件和适用的源 scene 正确，缺失来源仍有原身份和原因。定位不会卸载前一张纹理，也不会把当前登记的版本标成固定版本
