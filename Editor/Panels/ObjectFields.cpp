#include "ObjectFields.hpp"

/// @file
/// @brief 数字, 颜色和项目路径共享确认与中断协议. 界面只产生字段意图, 不直接写 Scene.

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <type_traits>
#include <utility>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    // 文本和释放不能跨目标. 控件树也换代, 使 ImGui 的活动 ID 和旧弹层不能接到同名新对象.
    void ObjectFields::Retire(bool keepGroups) noexcept
    {
        if (!keepGroups)
        {
            ++m_Epoch;
        }
        m_Text.reset();
        m_Previous.reset();
        m_Submitted.reset();
        m_Rejected.reset();
        m_Loading.reset();
        m_Drag.reset();
        m_Button.reset();
        m_Combo.reset();
        m_Released.reset();
        m_Angles.reset();
        m_Error.reset();
        m_ParseError.reset();
        m_Expanded = m_ActiveColor = m_ErrorId = 0;
        m_Actions = {};
    }

    void ObjectFields::Cancel(bool keepGroups) noexcept
    {
        if (m_Editable)
        {
            Retire(keepGroups);
            m_Editable = false;
        }
    }

    void ObjectFields::Bind(ReadField field, std::optional<Asset::MaterialSlot> slot)
    {
        m_Read = std::move(field);
        ++m_Binding.index;
        m_Binding.slot = slot;
    }

    void ObjectFields::RequireSurface(SurfaceCondition condition)
    {
        m_Surface = true;
        m_Available = std::move(condition);
    }

    // 继承与显式同值的类型不同. 同为显式向量时, 相邻分量由下一次绘制从当前场景合入.
    bool ObjectFields::FieldOrigin::Matches(const InputValue &current) const noexcept
    {
        // 旋转框的分量是欧拉轴, 和四元数的四个元素没有逐项对应关系, 须比较整个 xyzw.
        if (value.index() != current.index())
        {
            return false;
        }
        return std::visit([&](const auto &before)
        {
            using T = std::decay_t<decltype(before)>;
            const auto &after = std::get<T>(current);
            if constexpr (std::is_same_v<T, std::array<float, 2>> || std::is_same_v<T, std::array<float, 3>> ||
                          std::is_same_v<T, std::array<float, 4>> || std::is_same_v<T, std::array<double, 3>>)
            {
                if (component)
                {
                    return before[*component] == after[*component];
                }
            }
            return before == after;
        }, value);
    }

    // 只在布局期间解引用实体. 以后由会话传入新记录, 用同一个读取函数重取原字段.
    ObjectFields::FieldOrigin ObjectFields::Capture() const
    {
        if (!m_Read || !m_LayoutRecord)
        {
            return {};
        }
        return {m_Read, m_Read(*m_LayoutRecord, FindSurfaceOverride(*m_LayoutRecord, m_Primitive)),
                m_Surface, m_Available};
    }

    // 公开编辑, 历史重放和异步发布都可能在两次布局之间改变字段. 此处只记录失效, 不调用 ImGui.
    void ObjectFields::ObserveSceneEdit(const Scene::Scene &scene, bool handoff) noexcept
    {
        if (!m_Editable || !m_Entity)
        {
            return;
        }
        const auto entity = scene.Get(*m_Entity);
        const auto *model = entity && entity->model ? entity->model->get() : nullptr;
        if (!entity || m_Model != (model ? model->asset : Asset::AssetId{}) ||
            m_Revision != (model ? model->revision : Asset::ContentRevision{}))
        {
            Cancel();
            return;
        }
        const auto &record = entity->record;
        const auto *sparse = FindSurfaceOverride(record, m_Primitive);
        // 各操作可能依赖不同条件, 但本次通知内都读取同一源槽. 按需解析, 不跨编辑保存有效材质.
        std::optional<Scene::EffectiveMaterial> effective;
        const auto check = [&](auto &operation, bool adopt = false)
        {
            if (!operation || !operation->origin.read || operation->origin.expired)
            {
                return;
            }
            auto &origin = operation->origin;
            // 值仍相同也可能失去入口. 先判资格, 同轮转入的新框也不能接续已消失的字段.
            // false 只表示不投射阴影. 只有成员缺席才表示网格组件已经移除.
            if (origin.surface && !record.properties.castsShadow.has_value())
            {
                origin.expired = true;
                return;
            }
            if (origin.available || origin.option)
            {
                if (!effective)
                {
                    effective = scene.Material(*m_Entity, m_Primitive);
                }
                if (!effective || (origin.available && !origin.available(*effective, sparse)) ||
                    (origin.option && !origin.option(*effective)))
                {
                    origin.expired = true;
                    return;
                }
            }
            auto current = origin.read(record, sparse);
            if (adopt)
            {
                // 同一轮换到新分量时, 先前文字的提交可能刚刚创建这一整项覆盖.
                origin.value = std::move(current);
            }
            else
            {
                origin.expired = !origin.Matches(current);
            }
        };
        // 只有刚接手的文字框可采用新值. 此前拒绝的草稿和已按下的按钮仍受原值约束.
        check(m_Text, handoff);
        check(m_Rejected);
        check(m_Loading);
        check(m_Button);
        check(m_Combo);
        check(m_Released);
    }

    bool ObjectFields::CanApplyButton(const PhysicalResourceStatus &status) const noexcept
    {
        return m_Released && !m_Released->origin.expired &&
            (!m_Released->operation || (status.phase == PhysicalResourcePhase::Pending &&
                                        m_Released->operation == status.operation));
    }

    // 先核对带场景代的实体句柄和固定模型版本. 普通属性修改也会推进文档代, 不能据此重置滚动位置.
    void ObjectFields::Begin(const Scene::Scene &scene, std::optional<Scene::EntityHandle> selected, bool editable)
    {
        const auto entity = selected ? scene.Get(*selected) : std::nullopt;
        const auto *source = entity && entity->model ? entity->model->get() : nullptr;
        const auto model = source ? source->asset : Asset::AssetId{};
        const auto revision = source ? source->revision : Asset::ContentRevision{};
        if (m_Entity != selected || m_Model != model || m_Revision != revision)
        {
            Retire();
            m_Entity = selected;
            m_Model = model;
            m_Revision = revision;
            m_Primitive = 0;
            ImGui::SetScrollY(0.f);
        }
        if (!editable || !entity)
        {
            Cancel();
        }
        ObserveSceneEdit(scene);
        m_Editable = editable && entity.has_value();
        m_LayoutRecord = entity ? &entity->record : nullptr;
        m_Surface = false;
        m_Binding = {};
        m_ResetTarget.reset();
        m_Released.reset();
        m_ComboSeen = false;
        m_Enter = m_Transfer = m_Continuous = false;
        m_PreviewId = 0;
        m_Actions = {};
        m_Previous = std::exchange(m_Text, std::nullopt);
        if (m_Previous && m_Previous->origin.expired)
        {
            ExpireDraft();
        }
        if (m_Rejected && m_Rejected->origin.expired)
        {
            m_Rejected.reset();
            m_Error.reset();
        }
        if (m_Loading && m_Loading->origin.expired)
        {
            m_Loading.reset();
        }
        m_Submitted.reset();
        m_ParseError.reset();
        ImGui::PushID(static_cast<int>(m_Epoch));
        ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    }

    // 绘完对象区才知道失活的原因. 仅移走本轮意图, 留下原稿供封存后的领域拒绝使用.
    void ObjectFields::End(ObjectActions &actions)
    {
        ImGui::PopStyleColor();
        ImGui::PopID();
        m_LayoutRecord = nullptr;
        m_Read = {};
        m_Available = {};
        if (!m_ComboSeen)
        {
            m_Combo.reset();
        }
        if (!m_Editable)
        {
            return;
        }
        // 旧控件消失时 ImGui 可能尚未清除活动 ID. 本轮还需实际提交过该控件才能保留按下记录.
        if (m_Button && (ImGui::GetActiveID() != m_Button->id ||
                         ImGui::GetCurrentContext()->ActiveIdIsAlive != m_Button->id))
        {
            m_Button.reset();
        }
        // 按下其它字段的重置即完成移焦, 松开时再独立核对重置. 自身重置直接取代原稿.
        // 等两个控件都提交后再比较, 使反向点击和整槽内的采样项不受绘制顺序影响.
        if (m_Submitted && m_ResetTarget)
        {
            m_Transfer = m_Leaving.index != m_ResetTarget->index &&
                (!m_ResetTarget->slot || m_Leaving.slot != m_ResetTarget->slot);
        }
        if (!m_Enter && !m_Transfer)
        {
            m_Submitted.reset();
            m_ParseError.reset();
            m_Actions.submit.reset();
            m_Actions.source.reset();
        }
        if (m_Submitted)
        {
            // 解析错误没有领域命令. 先反馈解析结果, 后续实际提交仍可能被 Scene 拒绝.
            Respond(m_ParseError);
        }
        if (m_Actions.source)
        {
            m_Loading = m_Submitted;
        }
        if (m_ActiveColor && !m_Actions.dragging)
        {
            m_Expanded = 0;
        }
        if (!m_Actions.dragging || m_Actions.released)
        {
            if (!m_Drag || m_Drag->started || !m_Text || m_Text->id != m_Drag->id || !ImGui::IsMouseDown(0))
            {
                m_Drag.reset();
            }
            m_ActiveColor = 0;
            m_Angles.reset();
        }
        actions = std::move(m_Actions);
    }

    // 预览错误跟随采样控件, 文字错误保留可修改的原稿. 成功回执只清除对应 ID 的错误.
    void ObjectFields::Respond(const std::optional<Core::BoundedText> &error, bool preview)
    {
        const auto id = preview ? m_PreviewId : m_Submitted ? m_Submitted->id : 0;
        if (error || id == m_ErrorId)
        {
            m_Error = error;
            m_ErrorId = id;
            if (preview && error)
            {
                m_Angles.reset();
            }
            m_Rejected = error && !preview ? m_Submitted : std::nullopt;
        }
    }

    static constexpr auto PasteError = "Paste rejected. Use one complete line within the field limit.";

    // 画面上的已接受值只是读数. 再次激活被拒的字段时仍以草稿原文开始.
    void ObjectFields::Feedback(std::uint32_t id)
    {
        if (m_Text && m_Text->id == id && m_Text->pasteRejected)
        {
            PanelUi::Issue(PasteError);
            return;
        }
        if (m_Error && m_ErrorId == id)
        {
            PanelUi::Issue(m_Error->View());
            if (m_Rejected && m_Rejected->id == id)
            {
                ImGui::TextDisabled("Accepted: %s", m_Rejected->accepted.empty() ? "unset" :
                                                    m_Rejected->accepted.c_str());
            }
        }
    }

    // Tab 到按钮时只有导航焦点, 没有按下和激活. 仅确认确实到达当前字段控件的移焦.
    static bool TabbedToItem()
    {
        const auto &context = *ImGui::GetCurrentContext();
        return context.NavJustMovedToIsTabbing && context.NavJustMovedToId == ImGui::GetItemID();
    }

    void ObjectFields::VisitControl()
    {
        if (ImGui::IsItemActivated() || ImGui::IsItemClicked() || TabbedToItem())
        {
            m_Transfer = true;
        }
    }

    // 按下时固定稀疏字段, 不能仅凭同一按钮 ID 删除后来写入的覆盖. 修改邻项不影响当前资格.
    bool ObjectFields::AcceptPress(bool pressed, std::uint64_t operation)
    {
        const auto id = ImGui::GetItemID();
        m_Transfer |= TabbedToItem();
        if (ImGui::IsItemActivated())
        {
            m_Button.emplace(ButtonPress{id, Capture(), operation});
            if (m_ErrorId == id)
            {
                m_Error.reset();
            }
        }
        if (m_Button && m_Button->id == id && (m_Button->origin.expired || m_Button->operation != operation))
        {
            m_Button.reset();
            m_ErrorId = id;
            m_Error.emplace("Value changed. Review the current value and try again.");
        }
        Feedback(id);
        if (pressed && m_Button && m_Button->id == id)
        {
            m_Released = std::exchange(m_Button, std::nullopt);
            return true;
        }
        return false;
    }

    bool ObjectFields::ResetButton(const char *label, std::uint64_t operation,
                                   std::optional<Asset::MaterialSlot> wholeSlot)
    {
        const bool pressed = ImGui::SmallButton(label);
        // 鼠标按下时记录移焦目标. 随后移出按钮只取消重置, 不撤销已经确认的其它字段.
        // 键盘可先移焦再决定是否按下, 由 AcceptPress 单独识别 Tab.
        if (ImGui::IsItemActivated() && ImGui::IsItemClicked())
        {
            m_ResetTarget = Binding{m_Binding.index, wholeSlot};
        }
        return AcceptPress(pressed, operation);
    }

    bool ObjectFields::Checkbox(const char *label, bool &value)
    {
        const bool pressed = ImGui::Checkbox(label, &value);
        VisitControl();
        return AcceptPress(pressed, 0);
    }

    // 选择器的按下, 展开和选中可能分属三轮. 字段中途被替换时关闭原弹层, 不接受旧选项.
    bool ObjectFields::BeginCombo(const char *label, const char *preview)
    {
        const auto id = ImGui::GetID(label);
        const bool open = ImGui::BeginCombo(label, preview);
        if ((!open && ImGui::IsItemActivated()) || (open && (!m_Combo || m_Combo->id != id)))
        {
            m_Combo.emplace(ButtonPress{id, Capture()});
        }
        if (m_Combo && m_Combo->id == id)
        {
            m_ComboSeen = open || ImGui::IsItemActive();
            if (open && m_Combo->origin.expired)
            {
                ImGui::CloseCurrentPopup();
                ImGui::EndCombo();
                m_Combo.reset();
                PanelUi::Issue("Value changed. Select again.");
                return false;
            }
            if (open)
            {
                // 调用方随后在弹层内选择具体选项. 会话只在收到实际命令时消费这份依据.
                // 上一轮的按住条件已参与逐笔检查. 本轮移动或松开后不把它留给其它选项.
                m_Combo->origin.option = nullptr;
                m_Released = m_Combo;
            }
        }
        return open;
    }

    // 按住时由弹层记录跨帧条件. 选中后即使弹层已关闭, 封存后的派发仍须复查本次选择.
    bool ObjectFields::SelectOption(const char *label, bool selected, OptionCondition condition)
    {
        const bool chosen = ImGui::Selectable(label, selected);
        if (ImGui::IsItemActive())
        {
            m_Combo->origin.option = condition;
        }
        if (chosen)
        {
            m_Released->origin.option = condition;
        }
        return chosen;
    }

    // 切槽会退出旧字段的操作范围, 即使两个槽的标签和材料参数相同也要丢弃旧输入.
    std::uint32_t ObjectFields::Primitive(const Asset::ModelMesh &mesh)
    {
        if (mesh.primitives.size() == 1)
        {
            ImGui::TextUnformatted("Primitive 0");
        }
        else
        {
            const float top = ImGui::GetCursorPosY();
            bool locate = false;
            char label[48]{};
            std::snprintf(label, sizeof(label), "Primitive %u", m_Primitive);
            if (ImGui::BeginCombo(PanelUi::Field("Surface").c_str(), label))
            {
                for (const auto &item : mesh.primitives)
                {
                    std::snprintf(label, sizeof(label), "Primitive %u", item.sourceSlot);
                    if (ImGui::Selectable(label, item.sourceSlot == m_Primitive) && item.sourceSlot != m_Primitive)
                    {
                        Retire();
                        m_Primitive = item.sourceSlot;
                        locate = true;
                    }
                }
                ImGui::EndCombo();
            }
            if (locate)
            {
                ImGui::SetScrollFromPosY(top, 0.f);
            }
        }
        return m_Primitive;
    }

    // 控件仍同名, 但输入依据已经变化. 撤下活动项, 避免旧缓冲继续写回.
    void ObjectFields::ExpireDraft()
    {
        m_ErrorId = m_Previous->id;
        if (ImGui::GetActiveID() == m_ErrorId)
        {
            ImGui::ClearActiveID();
        }
        if (m_Drag && m_Drag->id == m_ErrorId)
        {
            m_Drag.reset();
        }
        m_Error.emplace("Value changed. Edit the current value again.");
        m_Rejected.reset();
        m_Previous.reset();
    }

    // 单行 InputText 在字符回调之前就会丢弃制表符, 替换换行, 插入时还可能截短 UTF-8.
    // 在控件实际读取时只取一次原文, 按替换选区后的字节数和原始字符判断整次粘贴能否无损完成.
    static bool FitsPaste(const ImGuiInputTextState &state, const char *text, int limit)
    {
        // 此版本的选区端点和 TextLen 都以 UTF-8 字节计. 反向选区也会被整段替换.
        const int selected = std::abs(state.GetSelectionEnd() - state.GetSelectionStart());
        const int available = limit - (state.TextLen - selected);
        const std::string_view value(text);
        if (available < 0 || value.size() > static_cast<std::size_t>(available))
        {
            return false;
        }
        const auto *end = text + value.size();
        while (text < end)
        {
            unsigned int code{};
            const int count = ImTextCharFromUtf8(&code, text, end);
            // 解码器可能用替代字符消费坏字节. 回编码后还须与原始字节相同.
            char encoded[5]{};
            if (code < 0x20 || code == 0x7f || count <= 0 || ImTextCharToUtf8(encoded, code) != count ||
                !std::equal(text, text + count, encoded))
            {
                return false;
            }
            text += count;
        }
        return true;
    }

    // 仅在一个同步 InputText 调用内接管剪贴板. 读写共用平台上下文, 转给原回调之前即恢复全部入口.
    class ObjectClipboard final
    {
    public:
        explicit ObjectClipboard(int limit) : m_Limit(limit)
        {
            m_IO.Platform_ClipboardUserData = this;
            m_IO.Platform_GetClipboardTextFn = [](ImGuiContext *context) -> const char *
            {
                auto &guard = Restore(context);
                const char *value = guard.m_Read ? guard.m_Read(context) : nullptr;
                if (value && *value)
                {
                    guard.accepted = FitsPaste(context->InputTextState, value, guard.m_Limit);
                    if (!*guard.accepted)
                    {
                        return nullptr;
                    }
                }
                return value;
            };
            if (m_Write)
            {
                m_IO.Platform_SetClipboardTextFn = [](ImGuiContext *context, const char *value)
                {
                    Restore(context).m_Write(context, value);
                };
            }
        }

        ~ObjectClipboard() { Reset(); }
        ObjectClipboard(const ObjectClipboard &) = delete;
        ObjectClipboard &operator=(const ObjectClipboard &) = delete;

        std::optional<bool> accepted; ///< 没有实际读取非空文字时为空.

    private:
        // 原回调可能读取自己的用户数据. 在转发前撤下临时入口, 局部 guard 仍存活到同步调用结束.
        static ObjectClipboard &Restore(ImGuiContext *context)
        {
            auto &guard = *static_cast<ObjectClipboard *>(context->PlatformIO.Platform_ClipboardUserData);
            guard.Reset();
            return guard;
        }

        void Reset() noexcept
        {
            m_IO.Platform_GetClipboardTextFn = m_Read;
            m_IO.Platform_SetClipboardTextFn = m_Write;
            m_IO.Platform_ClipboardUserData = m_Data;
        }

        ImGuiPlatformIO &m_IO = ImGui::GetPlatformIO();
        decltype(ImGuiPlatformIO::Platform_GetClipboardTextFn) m_Read = m_IO.Platform_GetClipboardTextFn;
        decltype(ImGuiPlatformIO::Platform_SetClipboardTextFn) m_Write = m_IO.Platform_SetClipboardTextFn;
        void *m_Data = m_IO.Platform_ClipboardUserData;
        int m_Limit;
    };

    // 两次绘制之间 ImGui 可能先激活后一项, 或先结束前一项. 分别保留两者直到 End.
    bool ObjectFields::Text(std::string original, const char *compact, const char *hint, bool path)
    {
        const auto id = ImGui::GetID("##value");
        const auto &context = *ImGui::GetCurrentContext();
        const bool previous = m_Previous && m_Previous->id == id;
        if (m_Rejected && m_Rejected->id == id && m_Rejected->original != original)
        {
            m_Rejected.reset();
            m_Error.reset();
        }
        const bool rejected = m_Rejected && m_Rejected->id == id;
        const auto pos = ImGui::GetCursorScreenPos();
        const bool starting = context.NavActivateId == id ||
            (ImGui::IsMouseClicked(0) && ImGui::IsMouseHoveringRect(pos,
                {pos.x + ImGui::CalcItemWidth(), pos.y + ImGui::GetFrameHeight()}));
        // 在 ImGui 初始化编辑缓冲前切到原精度. 只在未编辑的数值框中使用短读数.
        const auto &initial = previous ? m_Previous->text : rejected ? m_Rejected->text : original;
        const char *shown = previous || rejected || starting || path ? initial.c_str() : compact;
        // 额外容纳一个最长的 UTF-8 码点, 键盘输入即使触及物理边界也会超过可确认长度.
        constexpr int pathLimit = 2046;
        const int limit = path ? pathLimit : 94;
        std::array<char, pathLimit + 5> buffer;
        const std::size_t capacity = limit + 5;
        const auto length = std::min(capacity - 1, std::char_traits<char>::length(shown));
        std::copy_n(shown, length, buffer.data());
        buffer[length] = 0;

        constexpr auto flags = ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue;
        const auto *draft = previous ? &*m_Previous : rejected ? &*m_Rejected : nullptr;
        bool invalid = draft && draft->pasteRejected;
        bool enter;
        {
            // 只有已激活的输入框会消费粘贴. 其它字段不触碰平台回调.
            std::optional<ObjectClipboard> clipboard;
            if (context.ActiveId == id)
            {
                clipboard.emplace(limit);
            }
            enter = ImGui::InputTextWithHint("##value", hint, buffer.data(), capacity, flags);
            // 粘贴被拒后框内仍是原稿. 要有新的完整粘贴或实际编辑, 才能再次确认这份文字.
            invalid = clipboard && clipboard->accepted ? !*clipboard->accepted : invalid && !ImGui::IsItemEdited();
        }
        if (!m_Editable)
        {
            return false;
        }
        VisitControl();
        const bool active = ImGui::IsItemActive();
        const bool wasEditing = previous && m_Previous->original == original;
        if (previous && !wasEditing)
        {
            ExpireDraft();
            return false;
        }
        if (active && !enter)
        {
            m_Text.emplace(Draft{id, std::move(original), buffer.data(), {}});
            m_Text->pasteRejected = invalid;
            m_Text->origin = previous ? std::move(m_Previous->origin) : Capture();
            return false;
        }
        if (!enter && !wasEditing)
        {
            return false;
        }
        // 第一次失活可能先于后绘制控件的激活. End 只放行 Enter 或明确转字段.
        m_Enter = enter;
        // 取本轮重绘原框时的绑定. 展开分组可能改变前后两轮的绑定顺序.
        m_Leaving = m_Binding;
        m_Submitted.emplace(Draft{id, original, buffer.data(), path ? original : compact});
        m_Submitted->origin = previous ? std::move(m_Previous->origin) : Capture();
        if (invalid)
        {
            m_Submitted->pasteRejected = true;
            m_ParseError.emplace(PasteError);
            return false;
        }
        if (m_Submitted->text.size() > static_cast<std::size_t>(limit))
        {
            m_ParseError.emplace("Input too long. Enter the complete value again.");
            return false;
        }
        return true;
    }

    // 记录按下时的首值, 每帧依据总位移生成候选, 避免细小移动来回累加误差.
    std::optional<double> ObjectFields::Scalar(const char *label, std::optional<double> value,
                                               NumericDomain domain, bool pin, const char *hint)
    {
        const auto id = ImGui::GetID("##value");
        const bool dragging = m_Drag && m_Drag->id == id && m_Drag->started;
        char precise[64]{};
        char compact[64]{};
        if (value)
        {
            if (domain.single)
            {
                std::to_chars(precise, precise + sizeof(precise) - 1, static_cast<float>(*value));
            }
            else
            {
                std::to_chars(precise, precise + sizeof(precise) - 1, *value);
            }
            std::to_chars(compact, compact + sizeof(compact) - 1, *value == 0 ? 0. : *value,
                          std::chars_format::general, 6);
        }
        if (dragging)
        {
            // 持有原输入框的鼠标归属. 改用本轮实际接受值显示, 释放时不再解析临时文字.
            if (auto *input = ImGui::GetInputTextState(id))
            {
                input->ReloadUserBufAndSelectAll();
            }
            ImGui::InputText("##value", compact, sizeof(compact), ImGuiInputTextFlags_ReadOnly);
        }
        else if (Text(precise, compact, hint, false))
        {
            // 前面绘制的色板可能已经取得拖动资格. 当前文字仍是独立确认.
            m_Continuous = false;
            const std::string_view text = m_Submitted->text;
            if (text == m_Submitted->original)
            {
                return m_Enter && pin ? value : std::nullopt;
            }
            const auto *first = text.data() + (text.starts_with('+') ? 1 : 0);
            const auto *end = text.data() + text.size();
            double number{};
            const auto parsed = std::from_chars(first, end, number);
            if (text.starts_with("+-") || parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(number))
            {
                m_ParseError.emplace(label).Append(" requires one complete finite number.");
                return std::nullopt;
            }
            if (number < domain.low || number > domain.high ||
                (domain.single && (std::abs(number) > std::numeric_limits<float>::max() ||
                    (number != 0 && static_cast<float>(number) == 0))))
            {
                m_ParseError.emplace(label).Append(" is outside the supported range.");
                return std::nullopt;
            }
            // 仅更改数字拼写不创建覆盖. 显式固定仍按调用字段的语义提交.
            const double stored = domain.single ? static_cast<double>(static_cast<float>(number)) : number;
            return stored != value || pin ? std::optional(stored) : std::nullopt;
        }
        if (!m_Editable || !value)
        {
            return std::nullopt;
        }
        if (ImGui::IsItemHovered() && !ImGui::IsItemActive())
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        }
        if (!dragging && ImGui::IsItemActivated() && ImGui::IsItemClicked() && !ImGui::GetIO().KeyCtrl)
        {
            m_Drag = Drag{id, *value, ImGui::GetIO().MousePos.x, false};
        }
        if (!m_Drag || m_Drag->id != id || !ImGui::IsItemActive())
        {
            return std::nullopt;
        }
        const auto distance = ImGui::GetIO().MousePos.x - m_Drag->start;
        if (!dragging && std::abs(distance) < ImGui::GetIO().MouseDragThreshold)
        {
            return std::nullopt;
        }
        m_Drag->started = true;
        m_Text.reset();
        m_Continuous = true;
        m_PreviewId = id;
        m_Actions.dragging = true;
        m_Actions.released = ImGui::IsMouseReleased(0);
        if (m_Actions.released)
        {
            ImGui::ClearActiveID();
        }
        // 正常释放结算先前的合法采样. 窗口外的无位置哨兵不能被当成巨大位移.
        if (!ImGui::IsMousePosValid())
        {
            return std::nullopt;
        }
        const double candidate = m_Drag->before + domain.step * distance;
        if (candidate < domain.low || candidate > domain.high || !std::isfinite(candidate))
        {
            Core::BoundedText error(label);
            error.Append(" is outside the supported range.");
            Respond(error, true);
            return std::nullopt;
        }
        m_Actions.restore = domain.single ? static_cast<float>(candidate) == m_Drag->before :
                                             candidate == m_Drag->before;
        return candidate;
    }

    // 单精度字段为右侧继承状态预留空间. 余宽不足时由调用处的重置控件另起一行.
    std::optional<double> ObjectFields::Number(const char *label, std::optional<double> value,
                                               NumericDomain domain, bool pin, const char *hint)
    {
        ImGui::PushID(label);
        const float em = ImGui::GetFontSize();
        const auto &style = ImGui::GetStyle();
        const bool material = domain.single;
        const float status = ImGui::CalcTextSize("Reset override").x + style.FramePadding.x * 2.f + style.ItemSpacing.x;
        const float width = ImGui::GetContentRegionAvail().x;
        const float column = std::max(7.f * em, ImGui::CalcTextSize(label).x + style.ItemSpacing.x);
        if (material && width >= column + status + 6.f * em)
        {
            const float start = ImGui::GetCursorPosX();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(label);
            ImGui::SameLine(start + column);
        }
        else
        {
            PanelUi::Label(label, material ? 6.f + status / em : 7.f);
        }
        const float remaining = ImGui::GetContentRegionAvail().x;
        const bool inlineStatus = material && remaining >= status + 6.f * em;
        ImGui::SetNextItemWidth(std::clamp(remaining - (inlineStatus ? status : 0.f), em, 10.f * em));
        auto number = Scalar(label, value, domain, pin, hint);
        Feedback(ImGui::GetID("##value"));
        ImGui::PopID();
        return number;
    }

    // 顶点色使用 sRGB. 针对色块限制显示范围, 原始线性值和独立 alpha 不经过量化.
    static float Display(float linear)
    {
        return linear >= 1.f ? 1.f : linear <= .0031308f ? 12.92f * linear :
            1.055f * std::pow(linear, 1.f / 2.4f) - .055f;
    }

    // 选色器返回归一化 sRGB. 逆变换只作用于 RGB, 写入 Scene 后不再重复解码.
    static float Linear(float color)
    {
        return color >= 1.f ? 1.f : color <= .04045f ? color / 12.92f :
            std::pow((color + .055f) / 1.055f, 2.4f);
    }

    // 色块只切换展开状态. 拖动期间保留选择器身份和初始显示色, 用于识别释放和回到起点.
    bool ObjectFields::Pick(float *rgb)
    {
        const auto id = ImGui::GetID("Picker");
        float color[]{Display(rgb[0]), Display(rgb[1]), Display(rgb[2])};
        constexpr auto flags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoSidePreview |
            ImGuiColorEditFlags_NoSmallPreview | ImGuiColorEditFlags_NoOptions | ImGuiColorEditFlags_NoDragDrop |
            ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_PickerHueBar | ImGuiColorEditFlags_NoLabel;
        const float em = ImGui::GetFontSize();
        if (ImGui::ColorButton("##color", {color[0], color[1], color[2], 1.f}, flags,
                               {std::min(3.f * em, ImGui::GetContentRegionAvail().x), ImGui::GetFrameHeight()}))
        {
            m_Expanded = m_Expanded == id ? 0 : id;
        }
        VisitControl();
        if (ImGui::GetContentRegionAvail().x > 9.f * em)
        {
            ImGui::SameLine();
        }
        const bool clipped = rgb[0] > 1.f || rgb[1] > 1.f || rgb[2] > 1.f;
        ImGui::TextWrapped("%s", clipped ? "sRGB preview clipped. Edit linear values above." :
                           m_Expanded == id ? "sRGB picker - click swatch to close" : "Pick sRGB");
        if (m_Expanded != id)
        {
            return false;
        }
        ImGui::SetNextItemWidth(std::min(14.f * em, ImGui::GetContentRegionAvail().x));
        const bool changed = ImGui::ColorPicker3("Picker", color, flags);
        if (ImGui::IsItemActive() || changed || m_ActiveColor == id)
        {
            if (!m_ActiveColor)
            {
                // 展开后的色板本身也是移焦目标. 先前文字可能在色板之后才绘制.
                m_Transfer = true;
                m_ColorStart = {Display(rgb[0]), Display(rgb[1]), Display(rgb[2])};
            }
            m_ActiveColor = id;
            m_Continuous = true;
            m_PreviewId = id;
            m_Actions.dragging = true;
            m_Actions.released = !ImGui::IsMouseDown(0);
        }
        Feedback(id);
        if (changed)
        {
            m_Actions.restore = std::equal(m_ColorStart.begin(), m_ColorStart.end(), color);
            for (int i = 0; i < 3; ++i)
            {
                rgb[i] = Linear(color[i]);
            }
        }
        return changed;
    }

    // 每个轴有独立输入身份. 窄栏逐行显示, 标题和换行均不进入分量 ID.
    template <class T, std::size_t Size>
    std::optional<std::array<T, Size>> ObjectFields::Vector(const char *label, std::array<T, Size> value,
        NumericDomain domain, bool color, bool pin)
    {
        ImGui::PushID(label);
        const float em = ImGui::GetFontSize();
        const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
        PanelUi::Label(label, 7.f * Size);
        const float width = ImGui::GetContentRegionAvail().x;
        const float column = (width + gap) / Size - gap;
        const bool wrap = column < 5.4f * em;
        constexpr const char *axes = "XYZ";
        constexpr const char *channels = "RGBA";
        bool edited = false;
        for (std::size_t i = 0; i < Size; ++i)
        {
            ImGui::PushID(static_cast<int>(i));
            if (!wrap && i)
            {
                ImGui::SameLine(0.f, gap);
            }
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%c", color ? channels[i] : axes[i]);
            ImGui::SameLine(0.f, gap);
            const float available = (wrap ? width : column) - ImGui::CalcTextSize("X").x - gap;
            ImGui::SetNextItemWidth(std::clamp(available, em, 10.f * em));
            if (const auto number = Scalar(label, value[i], domain, pin, nullptr))
            {
                value[i] = static_cast<T>(*number);
                edited = true;
            }
            if (m_Text && m_Text->id == ImGui::GetID("##value"))
            {
                m_Text->origin.component = i;
            }
            ImGui::PopID();
        }
        for (std::size_t i = 0; i < Size; ++i)
        {
            ImGui::PushID(static_cast<int>(i));
            Feedback(ImGui::GetID("##value"));
            ImGui::PopID();
        }
        ImGui::PopID();
        return edited ? std::optional(value) : std::nullopt;
    }

    template std::optional<std::array<double, 3>> ObjectFields::Vector(
        const char *, std::array<double, 3>, NumericDomain, bool, bool);
    template std::optional<std::array<float, 2>> ObjectFields::Vector(
        const char *, std::array<float, 2>, NumericDomain, bool, bool);
    template std::optional<std::array<float, 3>> ObjectFields::Vector(
        const char *, std::array<float, 3>, NumericDomain, bool, bool);
    template std::optional<std::array<float, 4>> ObjectFields::Vector(
        const char *, std::array<float, 4>, NumericDomain, bool, bool);

    // 确认与预览分别交付. 领域记录和撤销顺序由会话在封存 UI 后决定.
    void ObjectFields::Emit(PhysicalEdit edit)
    {
        if (m_Continuous)
        {
            m_Actions.preview = std::move(edit);
        }
        else
        {
            m_Actions.submit = std::move(edit);
        }
    }

    // 数字解析成功后, 单位换算仍可能失败. 采样拒因立即反馈, 文字则等待 End 确定移焦或取消.
    void ObjectFields::Reject(Core::BoundedText reason)
    {
        if (m_Continuous)
        {
            Respond(reason, true);
        }
        else
        {
            m_ParseError = reason;
        }
    }

    // 将 XYZ 度转换为 Rz * Ry * Rx 的单位四元数, 沿当前值的半球保持表示连续.
    static std::array<double, 4> EncodeRotation(const std::array<double, 3> &numbers,
                                                 const std::array<double, 4> &currentRotation)
    {
        auto next = glm::normalize(glm::dquat(glm::radians(glm::dvec3(numbers[0], numbers[1], numbers[2]))));
        const auto &q = currentRotation;
        if (glm::dot(next, glm::dquat{q[3], q[0], q[1], q[2]}) < 0)
        {
            next = -next;
        }
        return std::array{next.x, next.y, next.z, next.w};
    }

    // GLM 构造顺序为 wxyz. 同一拖动沿用上次输入的度数, 结束后再从四元数求展示分支.
    std::optional<std::array<double, 4>> ObjectFields::Rotation(const std::array<double, 4> &rotation)
    {
        if (m_Previous && m_Previous->rotation)
        {
            // 只延续与实际接受值精确相符的分支. 其它轴被外部改写时也不能沿用原稿.
            if (rotation == m_Previous->rotation->quaternion)
            {
                m_Angles = m_Previous->rotation->angles;
            }
            else
            {
                ExpireDraft();
            }
        }
        if (!m_Angles)
        {
            const auto xyz = glm::degrees(glm::eulerAngles(
                glm::dquat{rotation[3], rotation[0], rotation[1], rotation[2]}));
            m_Angles = std::array{xyz.x, xyz.y, xyz.z};
        }
        constexpr double limit = std::numeric_limits<double>::max();
        // 先画的其它字段也可能已经取得焦点. 只给本次 Vector 新取得的文字框保存旋转依据.
        const auto active = m_Text ? m_Text->id : 0;
        auto next = Vector("Rotation (deg)", *m_Angles, {.25, -limit, limit, false}, false);
        if (next)
        {
            // GLM 用弧度的半角构造四元数. 仅检查本次修改的轴, 未改分量的反解尾差不属于本次输入.
            for (std::size_t axis = 0; axis < next->size(); ++axis)
            {
                const double degrees = (*next)[axis];
                if (degrees != (*m_Angles)[axis] && degrees != 0. && glm::radians(degrees) * .5 == 0.)
                {
                    // 保留原轴的文字供纠正. 同轮转入的另一轴继续从原四元数开始.
                    Reject(Core::BoundedText("Rotation is too small to store as a quaternion."));
                    next.reset();
                    break;
                }
            }
        }
        std::optional<std::array<double, 4>> result;
        if (next)
        {
            result = EncodeRotation(*next, rotation);
        }
        if (m_Text && m_Text->id != active)
        {
            // 任一绘制顺序都在三轴画完后交接. 仅聚焦时保存原四元数, 不做往返构造.
            m_Text->rotation = RotationBasis{result.value_or(rotation), next.value_or(*m_Angles)};
        }
        if (m_Continuous && next)
        {
            m_Angles = next;
        }
        return result;
    }

    // 从项目相对路径构造 UTF-8 文本. 这里只产生请求, 路径准入和图像加载结果由会话反馈.
    void ObjectFields::Source(TextureTarget target, const std::filesystem::path *source,
                              std::optional<std::uint32_t> initialUv, const PhysicalResourceStatus &status)
    {
        // 路径相同也可能对应另一版图像. 只记录已接受的图像身份, 采样器变化不替换来源.
        Bind([index = static_cast<std::size_t>(target.slot)](const Scene::EntityRecord &,
            const Scene::PrimitiveOverride *sparse) -> InputValue
        {
            if (sparse && sparse->textures[index] && sparse->textures[index]->image)
            {
                const auto &image = *sparse->textures[index]->image;
                return std::pair{image.asset, image.revision};
            }
            return {};
        }, target.slot);
        const auto id = ImGui::GetID("##value");
        const auto path = source ? source->generic_u8string() : std::u8string{};
        const std::string original(reinterpret_cast<const char *>(path.data()), path.size());
        const bool matching = status.target == PhysicalResourceTarget{target};
        // 路径可能超过状态摘要长度. 仅在原目标保留完整的失败输入, 不把摘要当作新路径.
        const bool failed = matching && status.phase == PhysicalResourcePhase::Failed;
        if (m_Loading && m_Loading->id == id && failed)
        {
            if (!m_Previous || m_Previous->id != id)
            {
                m_Rejected = std::move(m_Loading);
            }
            m_Loading.reset();
        }
        PanelUi::Label("Source path", 16.f);
        ImGui::SetNextItemWidth(-1.f);
        if (Text(original, nullptr, "Assets/Textures/...", true) && m_Submitted->text != original)
        {
            if (m_Submitted->text.empty())
            {
                m_ParseError.emplace("Enter a texture path or reset the slot.");
            }
            else
            {
                m_Actions.source = PhysicalResourceIntent{target, m_Submitted->text, initialUv};
            }
        }
        if (source && ImGui::IsItemHovered())
        {
            PanelUi::Tooltip(PanelUi::Display(original));
        }
        // 异步完成只替换预留行, 不改变其它采样字段的位置.
        PanelUi::Report report("Texture source", 2);
        if ((m_Text && m_Text->id == id && m_Text->pasteRejected) || (m_Error && m_ErrorId == id))
        {
            Feedback(id);
        }
        else if (failed)
        {
            PanelUi::Issue(status.reason.View());
        }
        else if (matching && status.phase == PhysicalResourcePhase::Pending)
        {
            ImGui::TextWrapped("Pending: %s", status.path.View().data());
        }
        else
        {
            ImGui::TextWrapped("%s", source ? PanelUi::Display(original).c_str() : "Use an Assets/Textures image.");
        }
    }
}
