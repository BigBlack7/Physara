# Spec Delta

## ADDED Requirements

### Requirement: Edit the main view depth of field request and inspect its accepted state

主 View 的设置 SHALL 提供 Off／Physical 景深请求，并通过已有的相机物理编辑入口提供对焦距离、适用焦距、传感器高度和光圈的输入或当前派生值。导航镜头 SHALL 使用 View 的导航焦距。固定 yfov 的源透视相机 SHALL 保留其投影，并报告由当前传感器换算的等效焦距。景深开关与对焦编辑 SHALL 通过匹配当前 Scene 和 View 的请求命令生效，保留 Scene 的灯光、材质、几何编辑状态及两类历史的原有所有权。光圈继续按物理相机合同影响曝光。

编辑器 SHALL 显示当前请求和同一 View 最近一次匹配输出实际使用的景深状态。首次接受前、旧输出仍在显示、新请求等待、正交或诊断旁路、镜头条件无效及景深准备受阻时 SHALL 给出可区分的状态。景深的颜色变化 SHALL 通过本次接受的视口图像呈现。拾取及叠加 SHALL 继续消费各自匹配的相机、映射、深度和显示结果。

#### Scenario: Request physical depth of field before a matching viewport output

- **WHEN** 主 View 在正交相机下开启 Physical，随后在透视物理预览编辑对焦，新图仍在准备，最终成功交付景深，再进入诊断预览
- **THEN** 正交旁路时请求保留并显示原因。准备中可区分旧有效场景输出与当前请求。匹配的正常结果确认景深已应用，诊断接受后提示自身的旁路状态。编辑仅改变对应 View 的请求和文档版本，场景灯光数据仍由 Scene 持有。
