#pragma once

/// @file
/// @brief 单窗口面板共用的排版与文字预览. 在会话线程的当前 ImGui 帧内调用.
/// 字符串仅在调用期间借用. label 是固定界面文案, 外部名称和路径先经 Display 生成预览.

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <Core/Error.hpp>

namespace Physara::Editor::Detail::PanelUi
{
    /// @brief 为只读回执预留固定行数. 预览和展开的完整正文取同一轮值, 作用域内不放操作控件.
    class Report final
    {
    public:
        /// @pre id 在当前面板的 ID 作用域内唯一且跨帧稳定, rows 为正的文本行数.
        /// @note 在对象的生命周期内提交正文. 析构时结束预览或弹层, 外层布局始终占用预留高度.
        /// @param previewId 零值沿用当前控件栈. 非零时为父窗口内唯一的固定槽, 每帧最多使用一次.
        /// @note 同一槽复用预览和展开窗口. 调用方仍须用目标和手势区分按钮身份.
        /// 再次绘制该槽时若身份已变, 收起旧正文, 新目标须单独展开.
        Report(const char *id, int rows, unsigned previewId = 0);
        ~Report();
        /// @brief 本轮预览子窗口或详情弹层需要正文. 用于决定是否请求下一轮明细.
        /// @note 检查的是整个容器, 无需让正文首行留在裁剪区内. 不代表宿主已呈现这一帧.
        [[nodiscard]] bool Visible() const noexcept { return m_Visible; }
        Report(const Report &) = delete;
        Report &operator=(const Report &) = delete;

    private:
        float m_Height{};
        bool m_Expanded{};
        bool m_Visible{};
    };

    /// @brief 分组标题在窄于文字时改用换行标题.
    void Section(const char *label);

    /// @brief 按标签和控件所需空间决定是否换行. 调用者自行安排后续控件的宽度和身份.
    /// @param minEm 同行时为控件预留的最小宽度, 以当前逻辑字号为单位.
    void Label(const char *label, float minEm);

    /// @brief 按 Label 的规则绘制字段名, 让紧接的控件占用剩余宽度.
    /// @return 控件使用的隐藏标签. 同名字段须由调用者用不同的 ID 作用域区分.
    [[nodiscard]] std::string Field(const char *label, float minEm = 8.f);

    /// @brief 按替换选区后的原始 UTF-8 字节校验整次粘贴. 返回是否按下 Enter.
    /// @pre buffer 在可确认长度外留 4 字节容纳超限码点, 另留终止符.
    /// @param rejected 随本次草稿保存. 拒绝后只有实际修改或重新合法粘贴才能确认.
    [[nodiscard]] bool InputLine(const char *id, const char *hint, std::span<char> buffer,
                                 bool &rejected, bool selectAll = true);

    /// @brief 全局字段本轮的确认和诊断. 输入修正回原值时也要结清旧错误, 但不生成编辑.
    struct LineConfirmation
    {
        bool entered{};
        std::optional<Core::BoundedText> error;
    };

    /// @brief 全局字段只在 Enter 确认完整单行. 与 InputLine 使用相同的缓冲约定.
    /// @param result 由本轮布局持有. 拒绝粘贴时写入原因, 不将缓冲中保留的旧文字交给调用方确认.
    /// @return 允许调用方解析该行时为真. 内容长度, 格式和领域范围仍由调用方验证.
    [[nodiscard]] bool ConfirmLine(const char *id, const char *hint, std::span<char> buffer,
                                   LineConfirmation &result, bool selectAll = true);

    /// @brief 将无法直接显示的码点写成可区分的预览. 结果不得作为输入, 路径或选择身份.
    [[nodiscard]] std::string Display(std::string_view text);

    /// @brief 紧跟目标项调用. 悬停时按当前工作区宽度折行展示传入的预览, 禁用项也可查看.
    void Tooltip(std::string_view display);
    /// @brief 调用方已在目标项确认悬停时使用. 可在本帧稍后取得完整正文, 不再查询当前控件.
    /// @param display 已处理的显示文本, 可含调用方添加的换行. 空文本不创建提示窗.
    void ShowTooltip(std::string_view display);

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
