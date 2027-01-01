# Editor 声明 UI 的共享接口和正式程序, 按配置生成绑定头和 Shader 包.
# 包 target 是唯一写入者, 沿生成接口和源依赖决定何时重新编译包.
physara_add_shader_interface(EditorUi "../Engine/Shader/Interface/EditorUi.json")
physara_add_shader_program(EditorUi EditorUi "../Shaders/UI/EditorUi.json" "../Shaders")

# Editor 拥有 UI 会话, 编辑历史, 工作区, 原生输入适配及公共 RHI 绘制入口.
# Commands 随会话编译, 通过 Scene/View 的领域入口应用和重放事务.
# Hierarchy.cpp 与 Inspector 共用 ScenePanels. HierarchyEdit 只转换意图, 无需依赖 ImGui 控件.
# WorkspaceLayout 负责面板分区, WorkspaceIni 供 GLFW 适配在导入前检查本机配置.
# 两者均随 Editor 编译, Runtime 只通过会话选择交互或固定布局.
# WorkspaceFeedback 与菜单共用工作区快照和动作入口, 文件作业和设备回执仍由各自模块推进.
# ViewportGuide 只解释已交给面板的值. 取样对象和本轮图的上传依赖仍由合成阶段确定.
# Session 组合文档与资产工作, JSON 只在私有编解码边界出现.
# PanelUi 由面板和诊断共用. 排版依赖固定版本的 ImGui 内部接口, 不向 Runtime 传递该依赖.
# EditorIcons 私用 Asset 内存解码和 ImGui 纹理协议. PNG 部署由持有程序目录的 Runtime 目标负责.
# 资产面板, 采用会话和缩略图沿同一 Editor 目标编译, ImGui 纹理准备留在私有实现.
# Diagnostics 通过 Session 值类型读取统计并回传可见需求. 原生查询和图资源的寿命由 Runtime 管理.
# Overview 分派诊断页, Explorer 读取图采样, Issues 消费问题记录. 三者共用 Panels 的工作区状态.
# Panels 只收集展示意图, ViewportNavigation 生成相机字段手势; 两者通过 Session/Commands 写领域 owner.
# 截图菜单与 Runtime 共用 Session 的值类型, 图像编码库由 Runtime 私有链接.
add_library(PhysaraEditor STATIC
    Commands/HierarchyEdit.hpp Commands/HierarchyEdit.cpp
    Commands/EditHistory.hpp
    Commands/EditHistory.cpp
    Commands/PhysicalEdits.hpp Commands/PhysicalEdits.cpp
    Session/EditorSession.hpp
    Session/EditorSession.cpp
    Session/UiFrame.hpp
    Session/FrameStatistics.hpp
    Session/Diagnostics.hpp
    Diagnostics/Panels.hpp Diagnostics/Panels.cpp
    Diagnostics/Explorer.cpp Diagnostics/Overview.cpp Diagnostics/Issues.cpp
    Session/ScreenshotTypes.hpp
    Session/ActionRouter.hpp
    Session/ActionRouter.cpp
    Session/SceneDocument.hpp
    Session/SceneDocumentRead.cpp
    Session/SceneDocumentWrite.cpp
    Session/SceneDocumentTypes.hpp
    # 当前用户各自的布局和项目历史, 不进入场景文档.
    Session/UserSettings.hpp Session/UserSettings.cpp
    Session/RecentProjects.hpp Session/RecentProjects.cpp
    Session/SceneDocuments.hpp Session/SceneDocuments.cpp
    # 保存点只在 Editor 的文档边界比较持久化字段, 不引入 JSON 或资产服务依赖到 Scene.
    Session/SceneSavepoint.hpp Session/SceneSavepoint.cpp
    Session/SceneDocumentAssets.hpp Session/SceneDocumentAssets.cpp
    Session/SceneImport.hpp Session/SceneImport.cpp
    Session/AssetBrowser.hpp Session/AssetBrowser.cpp
    Panels/PanelUi.hpp Panels/PanelUi.cpp
    Panels/Workspace.hpp
    Panels/Workspace.cpp
    Panels/WorkspaceFeedback.cpp
    Panels/ViewportGuide.cpp
    Panels/WorkspaceLayout.cpp
    # Assets, 场景打开和项目资源选择器共用目录视图. AssetUse 收集手势, Session 协调正式提交.
    Panels/DirectoryView.hpp Panels/DirectoryView.cpp
    # ModelImpact 与 AssetPanel 共用当前计划的只读视图, 候选和文件复查仍由 Session 管理.
    Panels/AssetPanel.hpp Panels/AssetPanel.cpp Panels/ModelImpact.cpp
    Panels/AssetUse.hpp Panels/AssetUse.cpp
    # 文档模态与保存草稿共用同一组工作区意图, 实际文件操作仍由 Session 受理.
    Panels/DocumentPanel.hpp Panels/DocumentPanel.cpp Panels/DocumentSave.cpp Panels/ProjectMenu.cpp
    Panels/ScenePanels.hpp Panels/ScenePanels.cpp Panels/Hierarchy.cpp
    # ObjectFields 供局部变换和物理面板共用. ImGui 激活与移焦在此收集, 事务仍由 Session 和 Commands 提交.
    Panels/ObjectFields.hpp Panels/ObjectFields.cpp
    Panels/PhysicalInspector.hpp Panels/PhysicalInspector.cpp
    # 对象和渲染页共用主视图阴影明细, 从现有只读统计消费, 不持有帧槽或影图.
    Panels/ShadowInspection.hpp Panels/ShadowInspection.cpp
    Panels/ConfirmNumber.hpp
    Viewport/Viewport.hpp
    Viewport/Viewport.cpp
    # 取样坐标和落点还原只使用当前主视口的生产记录.
    Viewport/PlacementProbe.hpp Viewport/PlacementProbe.cpp
    Viewport/ViewportGizmo.hpp Viewport/ViewportGizmo.cpp
    Viewport/ViewportOverlay.hpp Viewport/ViewportOverlay.cpp
    Viewport/ViewportNavigation.hpp Viewport/ViewportNavigation.cpp
    ImGui/ActivationInput.hpp
    ImGui/GlfwPlatform.hpp
    ImGui/GlfwPlatform.cpp
    ImGui/WorkspaceIni.hpp ImGui/WorkspaceIni.cpp
    ImGui/UiRenderer.hpp
    ImGui/UiRenderer.cpp
    ImGui/UiTextures.hpp
    ImGui/UiTextures.cpp
    ImGui/EditorIcons.hpp ImGui/EditorIcons.cpp
    ImGui/AssetThumbnails.hpp ImGui/AssetThumbnails.cpp
    # 显示用途, 滤波和预览曝光由 Editor 消费. 受控读取和原图解码仍通过 PhysaraAsset.
    ImGui/PreviewPixels.hpp ImGui/PreviewPixels.cpp
    # ModelPreview 用私有 GLM 依赖在 CPU 绘制已发布的模型, 结果与图像预览共用 EditorUi 上传路径.
    ImGui/ModelPreview.hpp ImGui/ModelPreview.cpp
)
# UI 与编辑合成分别消费自己的生成接口. UI 包由本目标接入, 合成及遮罩包随 Renderer 部署.
add_dependencies(PhysaraEditor PhysaraShaderInterfaceEditorUi PhysaraShaderInterfaceEditorOverlay ${EditorUiPackageTarget})
# Runtime 通过目标属性共享同一个生成前置和按配置区分的包路径.
set_property(TARGET PhysaraEditor PROPERTY PHYSARA_UI_PACKAGE "${EditorUiPackage}")
set_property(TARGET PhysaraEditor PROPERTY PHYSARA_UI_PACKAGE_TARGET "${EditorUiPackageTarget}")
target_include_directories(PhysaraEditor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    PRIVATE "${PROJECT_BINARY_DIR}/Generated/Shader/$<CONFIG>")
# Session 公开 Platform 输入, RHI 绘制值和 Renderer 的 View 请求. Shader 加载及 ImGui/GLFW 留在私有实现.
# 场景 JSON, ImGuizmo 与相机/Inspector 的 GLM 数学辅助均留在 Editor 私有实现.
# GlfwPlatform 按面板请求调用 DwmFlush. 静态库的最终消费者负责链接 dwmapi, 公开头不依赖 DWM.
target_link_libraries(PhysaraEditor PUBLIC PhysaraPlatform PhysaraRHI PhysaraRenderer
    PRIVATE PhysaraAsset PhysaraShader imgui imguizmo glfw glm nlohmann_json dwmapi)
target_compile_definitions(PhysaraEditor PRIVATE GLFW_INCLUDE_NONE)
target_compile_features(PhysaraEditor PUBLIC cxx_std_20)
set_target_properties(PhysaraEditor PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraEditor PRIVATE /W4 /WX /utf-8 /permissive-)
