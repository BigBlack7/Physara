#pragma once

/// @file
/// @brief 单窗口面板共用的输入判断, 排版与文字预览. 在会话线程的当前 ImGui 帧内调用.
/// 字符串仅在调用期间借用. label 是固定界面文案, 外部名称和路径先经 Display 生成预览.

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <Core/Error.hpp>

#include "ImGui/ActivationInput.hpp"

namespace Physara::Editor::Detail::PanelUi
{
    /// @brief 同帧的主键和导航确认可以来自不同文档, 分别决定是否拦截.
    struct RetiredPress
    {
        bool mouse{}, navigation{};
    };

    /// @brief 跟踪控件失去编辑资格时已排队的输入, 包括交接后才由 GLFW 派发的按下.
    /// @note 在同一 ImGui 上下文中使用. 只记录时间与序号, 不改动共享输入.
    class RetiredActivations final
    {
    public:
        /// @brief 在旧目标退役时调用, 包括本轮 GLFW 轮询之后, ImGui 布局之前的文档切换.
        /// @param targetChanged 文档或页面交接时同时采样消息时间, 发布序号与等待次数.
        /// 只读布局传入 false 时更新 ImGui 前缀, 保留最近一次交接的原生边界.
        void CaptureQueue(bool targetChanged = false) noexcept;
        /// @brief 在 NewFrame 后, 绘制共用此记录的控件前调用一次. 未消费的旧事件留待后续帧核对.
        /// @param input 本轮新派发的原生按下仅在调用期间借用. 历史积压由本实例保留序号.
        /// @return 本帧应隔离的主键和导航确认. 同帧有新导航确认时允许目标响应一次.
        [[nodiscard]] RetiredPress Pressed(const ActivationInput &input);

    private:
        /// @brief 退役时已排入 ImGui 的前缀.
        /// @note 仅保存序号. 窗口已收到但 GLFW 尚未派发的按下没有对应序号.
        std::uint32_t m_First{}, m_Count{};
        ActivationTime m_Pending; ///< 最近一次目标交接采到的时间下界, 独立于 ImGui 队列的消费进度.
        std::uint64_t m_PublishedAtChange{}; ///< 与时间下界同时采样. 更晚的发布只影响新回调的判定.
        std::uint64_t m_WaitsAtChange{}; ///< 同次采样的等待完成数, 不按布局帧数或按下次数推断.
        std::vector<std::uint32_t> m_Late; ///< 晚到且仍待 ImGui 消费的旧按下. 不跨帧借用事件存储.
    };

    /// @brief 按连续可用的目标记录输入分界, 同时核对当时积压的事件和后来派发的原生按下.
    /// @note 由面板在换目标时重置. 实例不保存按钮标签或 ImGui ID, 也不跨帧借用输入列表.
    class ActivationBoundary final
    {
    public:
        /// @brief 在控件处理输入前核对上一轮交换与本轮按下.
        /// @pre 在所属窗口内每轮布局对每个实例调用一次. 需要预览的决定和安全返回分别使用独立实例.
        /// @param queuedAtSwap 上一轮窗口交换回执中的 ImGui 排队数, 零表示已交换且队列空, 缺值表示无回执.
        /// @param input 上一轮交换时间及本轮新派发的按下. 旧消息可以在后续多次交换后才到达.
        /// @param decision 会提交处置或停止扫描时为真, 另需同一目标的预览完成及常亮按钮的交换.
        /// @return 本轮消费的旧前缀中有激活按下时为真. 尚无适用回执时检查全部已消费事件.
        [[nodiscard]] bool PreviousActivation(std::optional<int> queuedAtSwap, const ActivationInput &input,
                                              bool decision = false) noexcept;
        /// @brief 当前输入边界已匹配交换回执. 仍须检查当轮的动作资格和旧按下.
        [[nodiscard]] bool Presented() const noexcept { return m_Phase == Phase::Presented; }
        /// @brief 等待预览完成期间以禁用亮度绘制按钮, 保留键盘导航位置. 常亮布局另等交换后才接受按下.
        /// @pre 每个实例每轮至多绘制一个按钮. 先用 PreviousActivation 的结果禁用旧按下, 避免跨帧捕获.
        /// @note 记录本次布局的可用性和裁剪结果, 下一轮与窗口回执配对. 调用本身不能证明桌面已更新.
        [[nodiscard]] bool Button(const char *label, float width = 0.f);

    private:
        // Preview 只展示目标. Showing 可以绘制常亮按钮, 到 Presented 才能接受激活.
        // 普通操作从 Showing 开始, 只需连续布局和交换, 安全返回无需绘制决定按钮.
        enum class Phase { Preview, Showing, Presented };
        Phase m_Phase = Phase::Preview;
        int m_LastLayout{-1}; ///< 只登记非隐藏布局, 中途缺席后重新等待交换.
        int m_QueuedBeforeStep{}; ///< ImGui 仍待分帧消费的旧事件前缀长度.
        ActivationTime m_FirstSwap; ///< 本次取得资格的时间分界. 资格持续期间固定, 重新取得时更新.
        std::uint64_t m_PreviewTicket{}; ///< 预览首张票据, 完成时推进至对应交换. 常亮画面必须晚于它.
        bool m_DrewEnabled{}; ///< 上轮确实按可用状态绘制了按钮. 禁用或缺席时不取得确认资格.
    };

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
