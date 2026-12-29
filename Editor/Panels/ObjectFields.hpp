#pragma once

/// @file
/// @brief 对象页按字段维护临时输入. 每轮只交付一次确认和一个正在预览的手势.

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include "Commands/PhysicalEdits.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 显示单位的输入域. 先检查完整宽值, 再交付给实际存储类型.
    struct NumericDomain
    {
        double step = 0.005; ///< 水平移动一个逻辑像素对应的显示单位增量.
        double low = -std::numeric_limits<float>::max();
        double high = std::numeric_limits<float>::max();
        bool single = true; ///< 为真时按 float 检查和比较, 为假时保留 double 的显示单位数值.
    };

    /// @brief UI 封存后先应用离开字段的确认, 再处理拖动. 首值由场景历史捕获.
    struct ObjectActions
    {
        std::optional<PhysicalEdit> submit;
        std::optional<PhysicalResourceIntent> source; ///< 已确认的路径. 真正写入还需等待资产发布.
        std::optional<PhysicalEdit> preview; ///< 未采到新值或采样超出输入域时可为空.
        bool restore = false; ///< 与 preview 配对, 要求恢复手势最初的精确记录.
        bool dragging = false; ///< 包括正常释放所在轮. 中断时由会话另行决定取消.
        bool released = false; ///< 即使没有新采样, 也须结算此前已经接受的值.
    };

    /// @brief Inspector 只拥有当前对象的输入与展示状态. Scene 持有真实值, 会话拥有提交资格.
    class ObjectFields final
    {
    public:
        /// @brief 在对象区首尾各调用一次. 换目标或中断时清理控件, 普通刷新保留草稿和滚动位置.
        /// @pre 在当前 Inspector 窗口中配对 Begin 和 End, 空选择和只读状态也要配对.
        void Begin(const Scene::Scene &scene, std::optional<Scene::EntityHandle> selected, bool editable);
        /// @brief 将本轮意图移入空的输出. 只读时仅结束控件作用域, 保持输出不变.
        void End(ObjectActions &actions);
        /// @brief 失效时更换控件身份. 仅 Esc 且已无按住项时可保留各组的展开状态.
        /// @note 这里只清理界面. 已接受的预览由会话恢复, 已确认的来源由 PhysicalEdits 管理.
        void Cancel(bool keepGroups = false) noexcept;
        /// @brief 对当前固定网格的非空有序源槽列表绘制选择器, 返回源槽下标. 切槽时只定位一次.
        std::uint32_t Primitive(const Asset::ModelMesh &mesh);

        /// @brief 诊断只借当前选择对应的源槽. 新对象尚未展开时与对象页一样从首槽开始.
        /// @note 返回源 Primitive 编号, 与绘制批次内的次序无关. 调用方按当前网格检查范围后再查参绘记录.
        [[nodiscard]] std::uint32_t SelectedSlot(Scene::EntityHandle entity, const Asset::ModelRecord &model) const
        {
            return m_Entity == entity && m_Model == model.asset && m_Revision == model.revision ? m_Primitive : 0;
        }
        /// @brief 以原始类型的可往返文本开始. 缺少有限值时使用提示, 不凭空构造一个数值.
        /// @param pin 允许显式确认与继承值相同的覆盖. 未改原文直接移焦仍不提交.
        /// @return 返回显示单位的候选. 无操作或解析失败时为空, 确认后在原控件旁显示拒因.
        std::optional<double> Number(const char *label, std::optional<double> value, NumericDomain domain,
                                     bool pin = false, const char *hint = nullptr);
        /// @brief 每分量有独立输入身份. color 为真时使用 RGBA 标签, 第四分量独立保留线性 alpha.
        /// @return 非空时为完整向量, 由调用方按一个领域字段交给 Emit.
        template <class T, std::size_t Size>
        std::optional<std::array<T, Size>> Vector(const char *label, std::array<T, Size> value,
            NumericDomain domain, bool color, bool pin = false);
        /// @brief 仅在选择变化时改写传入的三个线性 RGB 分量, 并返回 true.
        /// @pre 在颜色字段的 ID 作用域绘制. 先用 Emit 交出 Vector 的确认, 再把更新后的颜色传入.
        /// @note 即使颜色未变化, 拖动和释放仍通过 End 交接, 由会话控制历史占用.
        bool Pick(float *rgb);
        /// @brief 仅提供当前确认或活动采样的类型化值. 与 Number/Vector/Rotation 的非空结果或 Pick 的变化配对.
        void Emit(PhysicalEdit edit);
        /// @brief 面板在显示单位转领域单位时发现无法表示的值, 代替 Emit 反馈到原控件.
        void Reject(Core::BoundedText reason);
        /// @brief 在当前纹理槽作用域读写路径草稿. 仅本次绘制借用 source 和 status.
        /// @param source 已接受的项目图像路径. 继承图像或无图像时为空.
        /// @param initialUv 仅在首次建槽且网格只有 UV1 时提供. 已有采样设置由提交端保留.
        void Source(TextureTarget target, const std::filesystem::path *source, std::optional<std::uint32_t> initialUv,
                    const PhysicalResourceStatus &status);
        /// @brief 会话在封存后按本轮结果反馈. 只有原字段能显示被拒绝的草稿.
        void Respond(const std::optional<Core::BoundedText> &error, bool preview = false);
        /// @brief 紧随字段控件调用, 从上一项的点击或激活记录移焦. 滚动不属于字段确认.
        /// @note Tab 到达的非输入控件即使未激活也构成明确转字段.
        void VisitControl();
        /// @brief 控件激活时保存的领域值. 按稀疏成员区分继承和显式同值, 不从显示文字推断.
        /// @note monostate 表示未读到成员. 灯的无界范围和空纹理槽各用对应类型的空 optional.
        using InputValue = std::variant<std::monostate, float, double, bool, std::uint32_t, Asset::ModelAlpha,
            Asset::VolumeDistance, std::array<float, 2>, std::array<float, 3>, std::array<float, 4>,
            std::array<double, 3>, std::array<double, 4>, std::optional<double>,
            std::pair<Asset::AssetId, Asset::ContentRevision>,
            std::optional<Scene::TextureOverride>>;
        /// @brief 重读当前字段. 只捕获成员指针, 类型和槽号等自持值, 不借用场景记录或面板局部变量.
        /// @pre 读取不抛异常. 第二个参数只在存在该 Primitive 的覆盖时非空.
        using ReadField = std::function<InputValue(const Scene::EntityRecord &, const Scene::PrimitiveOverride *)>;
        /// @brief 在一组共用同一领域字段的控件前指定读取方式. 只在实际开始输入时保留值.
        /// @pre 切换领域字段时重新绑定. 已激活的操作各自保存读取函数, 不受下一次 Bind 影响.
        /// @param slot 路径和采样字段所属的纹理槽, 供同轮整槽重置判断是否取代该草稿.
        void Bind(ReadField field, std::optional<Asset::MaterialSlot> slot = {});
        /// @brief 用当前有效材质和可缺席的稀疏记录判断入口是否仍可用.
        /// @pre 回调只捕获自持值, 不抛异常. 两个参数仅在本次检查期间有效.
        using SurfaceCondition =
            std::function<bool(const Scene::EffectiveMaterial &, const Scene::PrimitiveOverride *)>;
        /// @brief 指定随后一组表面控件所需的条件, 直到下一次 RequireSurface 或 End.
        /// @note 空条件仍要求原网格组件存在. 已激活的控件按各自捕获的条件逐笔复查.
        void RequireSurface(SurfaceCondition condition = {});
        /// @brief 每次编辑及重放后调用. 即使下次布局前恢复同值, 已失效的操作也不能重新取得资格.
        /// @param handoff 本轮原框刚提交成功时, 新文字框从已接受的相邻分量继续.
        void ObserveSceneEdit(const Scene::Scene &scene, bool handoff = false) noexcept;
        /// @brief 封存后有其它动作先于按钮生效时, 还须核对这次释放的资格.
        [[nodiscard]] bool CanApplyButton(const PhysicalResourceStatus &status) const noexcept;
        /// @brief 返回 true 时才可提交 value. ImGui 可能已翻转局部副本, 但原按下已失效.
        bool Checkbox(const char *label, bool &value);
        /// @brief 从按下到展开持续核对同一字段. 只有返回 true 时调用者才可列出选项并配对 EndCombo.
        bool BeginCombo(const char *label, const char *preview);
        /// @brief 下拉项对当前有效材质的额外要求. 空指针表示只查字段本身.
        using OptionCondition = bool (*)(const Scene::EffectiveMaterial &) noexcept;
        /// @brief 仅给按住或已选中的选项附加条件. 其它选项和字段重置仍按各自的资格判断.
        /// @pre 仅在 BeginCombo 返回 true 时调用, 调用方已检查本轮选项可用.
        bool SelectOption(const char *label, bool selected, OptionCondition condition);
        /// @brief 在调用方提供的字段 ID 作用域内比较按下时和每次绘制时的值.
        /// @return 按钮触发且仍持有匹配的按下记录时返回 true. 两次布局之间的中间值无法由快照还原.
        /// @note 会话另外逐笔通知 ObserveSceneEdit, 来源操作号区分共用同一资产请求的多次申请.
        /// @param operation 仅整槽重置传入同槽待发操作号. 无对应待发操作时传零.
        /// @param wholeSlot 整槽重置也取代该槽路径和采样项的未确认草稿.
        bool ResetButton(const char *label, std::uint64_t operation = 0,
                         std::optional<Asset::MaterialSlot> wholeSlot = {});
        /// @brief 将局部 xyzw 单位四元数显示为 XYZ 度数. 拖动时保留欧拉分支, 避免跨越 90 度时分量互换.
        /// @return 只在实际编辑时返回新 xyzw. 相邻轴沿用本次确认的角度, 外部换值使草稿失效.
        std::optional<std::array<double, 4>> Rotation(const std::array<double, 4> &rotation);

    private:
        /// @brief 将移焦时的欧拉分支绑定到对应的精确四元数, 只随活动轴保留.
        struct RotationBasis
        {
            std::array<double, 4> quaternion;
            std::array<double, 3> angles;
        };

        /// @brief 当前操作的字段依据. 只在重新激活时创建, 失效后不再比较后续同值.
        struct FieldOrigin
        {
            ReadField read;
            InputValue value;
            bool surface = false;
            SurfaceCondition available;
            OptionCondition option{};
            std::optional<std::size_t> component;
            bool expired = false;
            /// @brief 数值框只绑定被编辑的分量. 旋转和整项操作须比较完整值.
            [[nodiscard]] bool Matches(const InputValue &current) const noexcept;
        };

        /// @brief 同一控件的权威起始文本与可修改副本. 跨帧保存字符串, 不借用 ImGui 的输入缓冲.
        struct Draft
        {
            std::uint32_t id{};
            std::string original;
            std::string text;
            std::string accepted; ///< 仅供拒绝提示, 使用确认前的紧凑显示值.
            std::optional<RotationBasis> rotation;
            bool pasteRejected = false; ///< 无损插入失败后须重新编辑或取消, 不能提交粘贴前的临时值.
            FieldOrigin origin;
        };

        /// @brief 左键按下先保留文字编辑资格, 达到水平拖动阈值后按起点计算增量.
        struct Drag
        {
            std::uint32_t id;
            double before; ///< 按下时的数值, 使用显示单位.
            float start; ///< 按下位置的逻辑 X 坐标.
            bool started;
        };

        /// @brief 按住时保留字段副本. 整槽副本可含图像版本引用, 失配或控件退出时随记录释放.
        struct ButtonPress
        {
            std::uint32_t id;
            FieldOrigin origin;
            std::uint64_t operation{};
        };

        /// @brief 在 Begin 和 End 之间捕获当前字段. 延迟检查只读随后传入的最新记录.
        [[nodiscard]] FieldOrigin Capture() const;
        /// @brief 检查刚绘制的按钮, 同层释放时将资格留到封存后.
        bool AcceptPress(bool pressed, std::uint64_t operation);
        /// @brief 输入框平时显示短值, 激活才保留原文. 面板全部绘完后判断是否有明确移焦目标.
        bool Text(std::string original, const char *compact, const char *hint, bool path);
        /// @brief 统一数值框的文字解析和水平拖动. 调用方已压入唯一字段及可选的分量 ID.
        std::optional<double> Scalar(const char *label, std::optional<double> value, NumericDomain domain,
                                     bool pin, const char *hint);
        /// @brief 仅退役被外部改写的输入, 同轮转入的新控件继续持有焦点.
        /// @pre m_Previous 仍保存上轮被替换的草稿, 调用后该草稿失效.
        void ExpireDraft();
        /// @brief 在原字段下显示当前拒因, 文字被拒时另列已接受值.
        void Feedback(std::uint32_t id);
        /// @brief 退役本地草稿, 错误和预览状态. keepGroups 只控制是否复用控件树的 ID 前缀.
        void Retire(bool keepGroups = false) noexcept;

        std::optional<Scene::EntityHandle> m_Entity;
        Asset::AssetId m_Model{};
        Asset::ContentRevision m_Revision{};
        std::uint32_t m_Primitive{};
        std::uint32_t m_Epoch{};
        bool m_Editable{};
        std::optional<Draft> m_Previous; ///< 上轮活动框. 即使新框先绘制, 仍能按原 ID 读取.
        std::optional<Draft> m_Text; ///< 本轮仍在编辑的草稿, 下轮转交 m_Previous.
        std::optional<Draft> m_Submitted; ///< 暂存至 End 判断确认资格, 供同轮 Respond 定位.
        std::optional<Draft> m_Rejected;
        std::optional<Draft> m_Loading; ///< 原目标仍可见时供异步失败纠错, 不持有资产或发布资格.
        std::optional<Core::BoundedText> m_Error;
        std::optional<Core::BoundedText> m_ParseError;
        std::optional<Drag> m_Drag;
        std::optional<ButtonPress> m_Button;
        std::optional<ButtonPress> m_Combo;
        bool m_ComboSeen{};
        std::optional<ButtonPress> m_Released; ///< 本轮可派发的按钮或下拉项依据, 留到下次 Begin 前复查.
        const Scene::EntityRecord *m_LayoutRecord{}; ///< 只在本轮 Begin 和 End 之间借用.
        ReadField m_Read;
        bool m_Surface{};
        SurfaceCondition m_Available;
        /// @brief 只在一次 Begin/End 内比较文字和重置的作用范围. 跨帧身份仍由 FieldOrigin 和控件 ID 判定.
        struct Binding
        {
            std::size_t index{}; ///< 本轮 Bind 的序号. 同一向量的各分量和该项重置共用一个序号.
            std::optional<Asset::MaterialSlot> slot; ///< 草稿所属槽或整槽重置的目标. 单项重置不填槽号.
        };
        Binding m_Binding;
        Binding m_Leaving;
        std::optional<Binding> m_ResetTarget;
        std::optional<std::array<double, 3>> m_Angles;
        std::array<float, 3> m_ColorStart{};
        std::uint32_t m_ActiveColor{};
        std::uint32_t m_Expanded{};
        std::uint32_t m_ErrorId{};
        std::uint32_t m_PreviewId{};
        bool m_Enter{};
        bool m_Transfer{};
        bool m_Continuous{};
        ObjectActions m_Actions;
    };
}
