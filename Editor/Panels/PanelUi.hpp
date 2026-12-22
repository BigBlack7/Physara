#pragma once

/// @file
/// @brief 单窗口面板共用的排版与文字预览. 在会话线程的当前 ImGui 帧内调用.
/// 字符串仅在调用期间借用. label 是固定界面文案, 外部名称和路径先经 Display 生成预览.

#include <string>
#include <string_view>

namespace Physara::Editor::Detail::PanelUi
{
    /// @brief 为只读回执预留固定行数. 预览和展开的完整正文取同一轮值, 作用域内不放操作控件.
    class Report final
    {
    public:
        /// @pre id 在当前面板的 ID 作用域内唯一且跨帧稳定, rows 为正的文本行数.
        /// @note 在对象的生命周期内提交正文. 析构时结束预览或弹层, 外层布局始终占用预留高度.
        Report(const char *id, int rows);
        ~Report();
        Report(const Report &) = delete;
        Report &operator=(const Report &) = delete;

    private:
        float m_Height{};
        bool m_Expanded{};
    };

    /// @brief 分组标题在窄于文字时改用换行标题.
    void Section(const char *label);

    /// @brief 按标签和控件所需空间决定是否换行. 调用者自行安排后续控件的宽度和身份.
    /// @param minEm 同行时为控件预留的最小宽度, 以当前逻辑字号为单位.
    void Label(const char *label, float minEm);

    /// @brief 按 Label 的规则绘制字段名, 让紧接的控件占用剩余宽度.
    /// @return 控件使用的隐藏标签. 同名字段须由调用者用不同的 ID 作用域区分.
    [[nodiscard]] std::string Field(const char *label, float minEm = 8.f);

    /// @brief 将无法直接显示的码点写成可区分的预览. 结果不得作为输入, 路径或选择身份.
    [[nodiscard]] std::string Display(std::string_view text);

    /// @brief 紧跟目标项调用. 悬停时按当前工作区宽度折行展示传入的预览, 禁用项也可查看.
    void Tooltip(std::string_view display);

    /// @brief 在调用者的稳定 ID 作用域内绘制等高选择行. 文本可含字面双井号.
    /// @param height 行内容的逻辑高度, 不含行间距. 默认值和不足一行的值均按一行文字高处理.
    /// @param leadingWidth 行内前置图像及间距的逻辑宽度. 正文右移, 整行共用同一选择目标.
    /// @return 本轮是否激活该行. 选择值和业务目标仍由调用者持有.
    [[nodiscard]] bool SelectText(std::string_view display, bool selected, float height = 0.f, float leadingWidth = 0.f);

    /// @brief 紧接预览值为空指针的组合框绘制当前名称. 展开时先结束弹层, 收起时也要调用.
    /// @pre 选项中不嵌套其它组合框, 以免覆盖 ImGui 暂存的预览矩形.
    void ComboPreview(std::string_view display);

    /// @brief 用可见前缀和颜色共同区分异常, 正文在当前栏内换行.
    void Issue(std::string_view text, bool warning = false);
}
