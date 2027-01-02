#include "Workspace.hpp"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"
#include "Viewport/Viewport.hpp"

/// @file
/// @brief 从会话本轮借用的值绘制固定状态入口和详情. 只有用户明确操作时才交出业务意图.

namespace Physara::Editor::Detail
{
    /// @brief 为截图动作和状态行使用同一个来源名称.
    static const char *ScreenshotName(ScreenshotSource source) noexcept
    {
        switch (source)
        {
        case ScreenshotSource::SceneHdr: return "SceneHDR";
        case ScreenshotSource::ViewOutput: return "ViewOutput";
        case ScreenshotSource::FrameOutput: return "FrameOutput";
        }
        return "";
    }

    // Writing 覆盖编码和文件提交. 是否仍能撤销发布, 由 Runtime 收到取消意图时裁决.
    static const char *ScreenshotPhaseName(ScreenshotPhase phase, bool compact = false) noexcept
    {
        switch (phase)
        {
        case ScreenshotPhase::Queued: return compact ? "Queued" : "Waiting for capture";
        case ScreenshotPhase::Pending: return compact ? "GPU wait" : "Waiting for GPU";
        case ScreenshotPhase::Writing: return compact ? "Writing" : "Encoding or saving";
        case ScreenshotPhase::Cancelling: return "Cancelling";
        case ScreenshotPhase::Saved: return "Saved";
        case ScreenshotPhase::Cancelled: return "Cancelled";
        case ScreenshotPhase::Stale: return "Source expired";
        case ScreenshotPhase::Failed: return "Failed";
        }
        return "";
    }

    // 活动槽和诊断记录的编号可能超过 32 位, 用完整十进制串区分. 截图结果行另由 BeginRow 分配作用域.
    static void PushOperation(std::uint64_t id)
    {
        char label[24];
        std::snprintf(label, sizeof(label), "%llu", static_cast<unsigned long long>(id));
        ImGui::PushID(label);
    }

    // 阶段只描述仍占用文件槽的工作. Idle 时上一操作的结果另由文档快照给出.
    static const char *FilePhaseName(SceneFilePhase phase) noexcept
    {
        switch (phase)
        {
        case SceneFilePhase::Reading: return "Reading scene";
        case SceneFilePhase::LoadingAssets: return "Loading scene assets";
        case SceneFilePhase::Validating: return "Validating scene";
        case SceneFilePhase::Saving: return "Saving scene";
        case SceneFilePhase::Cancelling: return "Cancelling scene operation";
        case SceneFilePhase::Idle: return "Idle";
        }
        return "Unknown file phase";
    }

    // CPU 版本就绪后还可能等待编辑事务结束. 实例化成功只确认场景写入, 参绘要查对应 View.
    static const char *ImportName(SceneImportPhase phase) noexcept
    {
        switch (phase)
        {
        case SceneImportPhase::Idle: return "Idle";
        case SceneImportPhase::Loading: return "Loading model (CPU)";
        case SceneImportPhase::CpuReady: return "CPU ready - waiting to instantiate";
        case SceneImportPhase::Instantiated: return "Instantiated - see Frame for rendering";
        case SceneImportPhase::Cancelled: return "Import cancelled";
        case SceneImportPhase::Failed: return "Import failed";
        }
        return "Unknown import phase";
    }

    // 窗口交接与 View 的生产票据分开解释. 旧色可显示, 但不代表当前请求已经生效.
    static const char *ImageName(FrameImage image) noexcept
    {
        switch (image)
        {
        case FrameImage::Current: return "Current viewport";
        case FrameImage::NoViewport: return "No viewport";
        case FrameImage::Placeholder: return "Viewport unavailable";
        case FrameImage::Retained: return "Old image (read-only)";
        case FrameImage::TestPattern: return "Test pattern";
        case FrameImage::Unconfirmed: return "Window output unconfirmed";
        }
        return "Unknown image";
    }

    // 仅将仍待准备或提交的原因归入进度. 摘要另行处理已确认的 None.
    static bool Waiting(Renderer::ViewSettingReason reason) noexcept
    {
        using enum Renderer::ViewSettingReason;
        return reason == LayoutPending || reason == SlotPending || reason == SubmissionPending ||
               reason == UploadPending || reason == ShaderPending || reason == SceneResidencyPending ||
               reason == EnvironmentPending || reason == ViewportSamplingPending;
    }

    // 窗口截图跨文档仍属于同一窗口. 主视口截图按 Scene 身份判断, 重开同一路径也要重新匹配.
    static bool SameDocument(const WorkspaceState &state, const ScreenshotActivity &entry) noexcept
    {
        return entry.source == ScreenshotSource::FrameOutput ||
               (state.scene && entry.scene == state.scene->Id());
    }

    // 每来源最新受理的失败由 Runtime 持有. 最近完成列表的淘汰和其它来源的成功都不能解除它.
    static bool CaptureIssue(const WorkspaceState &state)
    {
        const auto &shots = *state.screenshots;
        return (shots.rejection && SameDocument(state, shots.rejected)) ||
            std::ranges::any_of(shots.issues, [&](const ScreenshotResult *result)
            {
                return result && SameDocument(state, result->activity);
            });
    }

    // 正文按传入范围复制, 绝不把文件名作为格式串或把显示转义写回剪贴板.
    bool Workspace::Explain(const char *field, std::string_view reason, const char *caption, std::string_view display,
                            const char *button, const ScreenshotActivity *capture)
    {
        if (reason.empty())
        {
            return false;
        }
        // 普通诊断按原字节计算正文摘要, 包含字面的 ###. 截图行已逐字节核对正文并分配独立作用域.
        // 同一秒的路径尾部也含请求号, 再将正文摘要叠加到请求号上可能使两个按钮得到相同 ID.
        ImGui::PushID(field);
        if (!capture)
        {
            ImGui::PushID(static_cast<int>(ImHashData(reason.data(), reason.size())));
        }
        const bool pressed = ImGui::SmallButton(button);
        if (capture ? CaptureActivation(pressed, *capture) != nullptr : pressed)
        {
            // 写入回调没有成功返回值. 只在两个回调都存在时尝试, 读回串仅在这里比较.
            m_CopyResult = "Clipboard unavailable";
            const auto &platform = ImGui::GetPlatformIO();
            if (platform.Platform_SetClipboardTextFn && platform.Platform_GetClipboardTextFn)
            {
                const std::string text(reason);
                ImGui::SetClipboardText(text.c_str());
                const auto *read = ImGui::GetClipboardText();
                m_CopyResult = read && text == read ? "Copied" : "Could not confirm copy";
            }
        }
        const bool copying = ImGui::IsItemActive();
        if (!capture)
        {
            ImGui::PopID();
        }
        ImGui::PopID();
        if (!caption || *caption)
        {
            ImGui::SameLine();
            ImGui::TextUnformatted(caption ? caption : field);
        }
        // 缺字转义仅供查看. 复制按钮的身份和内容均取原始字节.
        const auto text = display.empty() ? reason : display;
        ImGui::TextUnformatted(text.data(), text.data() + text.size());
        return copying;
    }

    // 内容缩短时 ImGui 会在下轮限制滚动量, 仅固定内容坐标仍会挪动已按下的按钮.
    // 在滚动子窗口的正文全部提交且原操作仍排队或活动时调用. 松开或目标失效后恢复自然高度.
    static void PreserveScrollRange()
    {
        // ContentSize 是子窗口开始时采用的高度, 截图列表可在开始前指定. 此处只补足下沿, 不回写本轮偏移.
        const auto *window = ImGui::GetCurrentWindow();
        const auto bottom = window->DC.CursorStartPos.y + window->ContentSize.y;
        if (ImGui::GetScrollY() > 0.f && window->DC.CursorMaxPos.y < bottom)
        {
            // 移动光标本身不扩展内容范围. 提交零尺寸占位来登记下沿, 仍允许用户主动滚动.
            ImGui::SetCursorScreenPos({window->DC.CursorStartPos.x, bottom});
            ImGui::Dummy({});
        }
    }

    // 行序与滚动范围必须保护同一组操作. 菜单和详情各自判断, 不从另一个入口借用手势.
    bool Workspace::CaptureListHeld(unsigned list) const noexcept
    {
        const auto inList = [list](const CapturePress &press) { return press.button.window == list; };
        return m_CaptureShown.list == list && (inList(m_CaptureMouse) || inList(m_CaptureKey) ||
            std::ranges::any_of(m_QueuedCapture, inList));
    }

    // BeginChild 在提交按钮之前就会按上轮 CPU 布局限制滚动量. 先查已交换的范围, 避免未显示的短列表移走目标.
    // 只为同一入口的连续布局设置下一窗口参数. 子窗口 ID 还要与当前父窗口及页签的 ID 栈匹配.
    void Workspace::PrepareCaptureScroll(const WorkspaceState &state, const char *child)
    {
        const auto &shown = m_CaptureShown;
        if (!shown.list || shown.scrollY <= 0.f || shown.metricsRevision != state.metricsRevision)
        {
            return;
        }
        auto *window = ImGui::FindWindowByID(shown.list);
        if (!window || window->ChildId != ImGui::GetID(child) || window->LastFrameActive != ImGui::GetFrameCount() - 1)
        {
            return;
        }
        // BeginChild 会消费滚轮和导航的滚动目标, 此处先记下. 滚动条直接调整偏移, 开始后再查活动状态.
        m_CaptureScrollInput |= window->ScrollTarget.y < FLT_MAX;
        // 已交换且空闲时允许自然收紧. 否则只补上次布局缩短的部分, 更高的内容仍由 ImGui 量测.
        if (state.queuedAtSwap && !CaptureListHeld(shown.list))
        {
            return;
        }
        const float height = window->DC.CursorMaxPos.y - window->DC.CursorStartPos.y;
        if (height < shown.contentHeight)
        {
            ImGui::SetNextWindowContentSize({0.f, shown.contentHeight});
        }
        // 补回高度只能防止继续收紧. 若偏移已在未交换的空闲布局中缩减, 且期间无主动滚动, 还要恢复纵向位置.
        if (!m_CaptureScrollInput && window->Scroll.y < shown.scrollY)
        {
            ImGui::SetNextWindowScroll({-1.f, shown.scrollY});
        }
    }

    // 取消按钮在每个固定槽的行首, 不随阶段文字长度移动. 两个入口都只交出请求号.
    void Workspace::DrawCaptureFeedback(const WorkspaceState &state, WorkspaceFrame &frame, bool details)
    {
        if (!state.screenshots)
        {
            ImGui::TextDisabled("Capture service unavailable");
            return;
        }
        const auto &shots = *state.screenshots;
        auto *window = ImGui::GetCurrentWindow();
        m_CaptureDrawn.list = window->ID;
        m_CaptureDrawn.scrollY = window->Scroll.y;
        m_CaptureDrawn.contentHeight = window->ContentSize.y;
        m_CaptureDrawn.metricsRevision = state.metricsRevision;
        m_CaptureScrollInput |= ImGui::GetActiveID() == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y);
        const bool held = CaptureListHeld(window->ID);
        bool cancelHeld = false;
        for (const auto &entry : shots.active)
        {
            // 快照保留物理槽序. 前项先完成时仍为它留出按钮高度, 后项不向上补位.
            if (!entry.id)
            {
                ImGui::Dummy({0.f, ImGui::GetFrameHeight()});
                continue;
            }
            PushOperation(entry.id);
            const bool canCancel = state.allowActions && entry.phase != ScreenshotPhase::Cancelling &&
                                   entry.phase != ScreenshotPhase::Failed;
            ImGui::BeginDisabled(!canCancel);
            if (CaptureActivation(ImGui::Button("Cancel"), entry) && canCancel)
            {
                frame.screenshots.cancel = entry.id;
            }
            ImGui::EndDisabled();
            cancelHeld |= ImGui::IsItemActive();
            // 行高只由按钮决定. 窄行先显示编号和阶段, 悬停按钮或文字都能查完整来源和原文档提示.
            const auto id = static_cast<unsigned long long>(entry.id);
            char status[128];
            const bool waiting = shots.waitingForMenu && entry.phase == ScreenshotPhase::Queued &&
                                 entry.source == ScreenshotSource::FrameOutput;
            std::snprintf(status, sizeof(status), "#%llu %s / %s%s", id, ScreenshotName(entry.source),
                waiting ? "Waiting for File menu to close" : ScreenshotPhaseName(entry.phase),
                SameDocument(state, entry) ? "" : " (previous scene)");
            const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
            const float width = right - ImGui::GetItemRectMax().x - ImGui::GetStyle().ItemSpacing.x;
            const bool clipped = ImGui::CalcTextSize(status).x > width;
            if (clipped)
            {
                // 高位编号可能占满短行. 在提交文字前先为按钮提供全文, 取消中也能查询.
                PanelUi::Tooltip(status);
            }
            ImGui::SameLine();
            ImGui::PushTextWrapPos(-1.f);
            if (clipped)
            {
                ImGui::Text("#%llu %s", id, waiting ? "Menu open" : ScreenshotPhaseName(entry.phase, true));
                PanelUi::Tooltip(status);
            }
            else
            {
                ImGui::TextUnformatted(status);
            }
            ImGui::PopTextWrapPos();
            ImGui::PopID();
        }
        ImGui::SeparatorText(shots.full ? "Capture queue full" : "Capture results");

        // 只在当前快照中读取状态和原文. 结果行在调用前已分配独立的控件作用域.
        const auto draw = [&](const ScreenshotResult *result, bool retained)
        {
            if (!result)
            {
                const auto &entry = shots.rejected;
                if (entry.id)
                {
                    ImGui::Text("Cancel declined for #%llu", static_cast<unsigned long long>(entry.id));
                }
                else
                {
                    ImGui::Text("Not queued: %s", ScreenshotName(entry.source));
                }
                if (!SameDocument(state, entry))
                {
                    ImGui::TextDisabled("Previous scene");
                }
                return Explain("Request declined", shots.rejection->View(), nullptr, {}, "Copy", &entry);
            }
            const auto &entry = result->activity;
            ImGui::Text("#%llu %s / %s%s", static_cast<unsigned long long>(entry.id),
                ScreenshotName(entry.source), ScreenshotPhaseName(entry.phase),
                SameDocument(state, entry) ? "" : " (previous scene)");
            if (entry.phase == ScreenshotPhase::Saved && !result->path.empty())
            {
                // 斜线用于路径展示, 避免把分隔符显示成转义对. 剪贴板保留系统原文.
                auto display = result->path;
                std::ranges::replace(display, '\\', '/');
                display = PanelUi::Display(display);
                if (!details)
                {
                    ImGui::TextUnformatted(display.c_str());
                    return false;
                }
                ImGui::Text("%u x %u px / ticket %llu", result->pixels.width, result->pixels.height,
                            static_cast<unsigned long long>(result->submission));
                // 复制在本轮借用期内读取原路径. 定位要等呈现结束, 只交出编号让 Runtime 先留存路径.
                const bool oneRow = ImGui::GetContentRegionAvail().x >
                    ImGui::CalcTextSize("Show in folderCopy path").x + 4 * ImGui::GetStyle().FramePadding.x +
                    ImGui::GetStyle().ItemSpacing.x;
                ImGui::BeginDisabled(!state.allowActions);
                if (CaptureActivation(ImGui::SmallButton("Show in folder"), entry) && state.allowActions)
                {
                    frame.screenshots.locate = entry.id;
                    m_CopyResult = nullptr;
                }
                const bool locating = ImGui::IsItemActive();
                if (oneRow)
                {
                    ImGui::SameLine();
                }
                const bool copying = Explain("File", result->path, "", display, "Copy path", &entry);
                ImGui::EndDisabled();
                return locating || copying;
            }
            // 最近记录转入同来源的未解决问题时, 操作仍属于同一请求和正文. 只换标题.
            return Explain("Capture details", result->detail.View(),
                retained ? "Unresolved capture" : nullptr, {}, "Copy", &entry);
        };
        // 上次交换的布局只读. 按照实际绘制顺序重新登记每行, 包括按住或释放另一行时新出现的结果.
        // 这样下一次按下即使紧跟释放, 也能查到完整的行序和操作位置.
        bool copying = false;
        const auto submit = [&](const ScreenshotResult *result, bool retained, bool pinned = false)
        {
            const auto id = result ? result->activity.id : 0;
            const auto text = !result ? shots.rejection->View() : result->activity.phase == ScreenshotPhase::Saved ?
                std::string_view(result->path) : result->detail.View();
            const auto control = m_CaptureDrawn.BeginRow(m_CaptureShown, id, text, pinned);
            if (!control)
            {
                return;
            }
            ImGui::PushID(*control);
            copying |= draw(result, retained);
            ImGui::PopID();
        };
        if (held)
        {
            // 先按已交换的次序提交仍有效的行. 消失的记录不再登记, 后续行可按原内容坐标留出空隙.
            // recent 与 issues 可能指向同一请求的两份结果. 优先展示最近记录, 超出历史容量再查该来源.
            for (const auto &row : m_CaptureShown.rows)
            {
                const auto item = std::ranges::find_if(shots.recent, [&](const ScreenshotResult &result)
                {
                    return result.activity.id == row.id;
                });
                if (item != shots.recent.end())
                {
                    submit(&*item, false, true);
                }
                else if (!row.id && shots.rejection)
                {
                    submit(nullptr, false, true);
                }
                else
                {
                    const auto issue = std::ranges::find_if(shots.issues, [&](const ScreenshotResult *result)
                    {
                        return result && result->activity.id == row.id && SameDocument(state, result->activity);
                    });
                    if (issue != shots.issues.end())
                    {
                        submit(*issue, true, true);
                    }
                }
            }
        }
        if (shots.rejection)
        {
            submit(nullptr, false);
        }
        for (const auto *issue : shots.issues)
        {
            if (issue && SameDocument(state, issue->activity) &&
                std::ranges::none_of(shots.recent, [&](const ScreenshotResult &result)
                {
                    return result.activity.id == issue->activity.id;
                }))
            {
                submit(issue, true);
            }
        }
        for (const auto &result : shots.recent)
        {
            submit(&result, false);
        }
        // 定位回执可以晚于列表换序或淘汰. 单独展示原编号和原因, 保留各笔文件的保存结论.
        if (details && shots.located)
        {
            ImGui::Text("Show in folder #%llu", static_cast<unsigned long long>(shots.located));
            if (shots.locationError.empty())
            {
                ImGui::TextDisabled("Sent to File Explorer");
            }
            else
            {
                ImGui::TextUnformatted(shots.locationError.data(),
                    shots.locationError.data() + shots.locationError.size());
            }
        }
        ImGui::TextDisabled("New capture: File > Capture Screenshot");
        if (held || cancelHeld || copying)
        {
            PreserveScrollRange();
        }
    }

    // 同一列表按请求号和原文延续控件, 拒因行统一用零号. 仅固定行序时沿用位置, 动作资格另由 CaptureActivation 核对.
    std::optional<int> Workspace::CaptureLayout::BeginRow(const CaptureLayout &shown, std::uint64_t id,
                                                          std::string_view text, bool pinned)
    {
        if (std::ranges::find(rows, id, &CaptureRow::id) != rows.end())
        {
            return std::nullopt; // 此行已随固定前缀提交.
        }
        const auto old = std::ranges::find(shown.rows, id, &CaptureRow::id);
        const bool same = shown.list == list && old != shown.rows.end() && old->text == text;
        if (pinned && !same)
        {
            return std::nullopt; // 正文已换, 作为新行排在仍有效的操作之后.
        }

        int control = 0;
        if (same)
        {
            control = old->control;
            if (pinned && ImGui::GetCursorPosY() < old->top)
            {
                // 前面的行已淘汰或变短. 只向下补足到本行的空隙, 避免回退光标覆盖前文.
                ImGui::SetCursorPosY(old->top);
            }
        }
        else
        {
            // 上次交换的行可能尚未轮到本次提交, 也可能仍有排队的输入. 新行避开两份布局的作用域, 每份至多七行.
            while (std::ranges::find(shown.rows, control, &CaptureRow::control) != shown.rows.end() ||
                   std::ranges::find(rows, control, &CaptureRow::control) != rows.end())
            {
                ++control;
            }
        }
        rows.push_back({id, ImGui::GetCursorPosY(), control, std::string(text)});
        return control;
    }

    /// @brief 在当前详情子窗口内保持有效操作的位置. 每轮仍按最新快照绘制, 不保存正文和资格.
    class Workspace::FeedbackLayout final
    {
    public:
        // 同一子窗口内仍有活动项时, 先限制目标上方的正文高度. 回执照常更新, 用户仍可滚动.
        // 此时尚未匹配具体按钮. 旧锚点只用于排版, 操作资格由本轮快照和按钮状态决定.
        explicit FeedbackLayout(Workspace &owner)
            : m_Owner(owner), m_Anchor(std::exchange(owner.m_FeedbackAnchor, {}))
        {
            const auto &context = *ImGui::GetCurrentContext();
            m_Pinned = m_Anchor.field && context.ActiveId && context.ActiveIdWindow == ImGui::GetCurrentWindow();
            if (m_Pinned)
            {
                ClipAbove(m_Anchor.record ? m_Anchor.groupTop : m_Anchor.top);
            }
        }

        FeedbackLayout(const FeedbackLayout &) = delete;
        FeedbackLayout &operator=(const FeedbackLayout &) = delete;

        ~FeedbackLayout()
        {
            if (m_Pinned)
            {
                // 原组或字段消失时 Place 不会解除裁剪. 在离开正文前配平最后一次 ClipAbove.
                ImGui::PopClipRect();
            }
            if (m_ButtonHeld || m_Owner.m_FeedbackAnchor.field)
            {
                PreserveScrollRange();
            }
        }

        // 从这里到下一次 BeginGroup 或本页结束属于同一组. 先固定来源标题, 再由 Place 固定字段.
        // 新主图故障不能顶替离屏错误的标题.
        // 同理, 文件操作回执可以更新, 但不能把原有的模型导入组挤到指针下方.
        void BeginGroup(std::uint64_t id)
        {
            m_Record = id;
            if (m_Pinned && m_Anchor.record == id)
            {
                ImGui::PopClipRect();
                ImGui::SetCursorPosY(m_Anchor.groupTop);
                ClipAbove(m_Anchor.top);
            }
            m_GroupTop = ImGui::GetCursorPosY();
        }

        void Copy(const char *field, std::string_view reason, std::string_view display = {})
        {
            const auto target = Place(field);
            if (m_Owner.Explain(field, reason, nullptr, display))
            {
                m_Owner.m_FeedbackAnchor = target;
            }
        }

        // 固定操作区不会随回执换行. 按住时只保留滚动范围, 不裁掉同一行的其它按钮.
        bool FixedButton(const char *label, bool enabled)
        {
            ImGui::BeginDisabled(!enabled);
            const bool pressed = ImGui::Button(label);
            ImGui::EndDisabled();
            m_ButtonHeld |= enabled && ImGui::IsItemActive();
            return pressed && enabled;
        }

        // 正文中的定位按钮还会因前文增减而移动.
        bool LocateButton(const char *label, bool enabled)
        {
            const auto target = Place(label);
            const bool pressed = FixedButton(label, enabled);
            if (enabled && ImGui::IsItemActive())
            {
                m_Owner.m_FeedbackAnchor = target;
            }
            return pressed;
        }

    private:
        static void ClipAbove(float top)
        {
            // 锚点与当前光标的差值不含窗口位置. 从本轮屏幕光标换算裁剪边界, 不保存旧窗口矩形.
            const auto *window = ImGui::GetCurrentWindow();
            const auto bottom = ImGui::GetCursorScreenPos().y + top - ImGui::GetCursorPosY();
            ImGui::PushClipRect(window->ClipRect.Min, {window->ClipRect.Max.x, bottom}, true);
        }

        // 布局锚点按记录及字段匹配. Explain 还校验正文, 目标失效时旧释放不能复制新文字.
        FeedbackAnchor Place(const char *field)
        {
            const auto key = ImGui::GetID(field);
            if (m_Pinned && m_Anchor.field == key && m_Anchor.record == m_Record)
            {
                ImGui::PopClipRect();
                if (ImGui::GetCursorPosY() != m_Anchor.top)
                {
                    ImGui::SetCursorPosY(m_Anchor.top);
                }
                m_Pinned = false;
            }
            return {key, ImGui::GetCursorPosY(), m_Record, m_GroupTop};
        }

        Workspace &m_Owner;
        const FeedbackAnchor m_Anchor;
        std::uint64_t m_Record{};
        float m_GroupTop{};
        bool m_Pinned{};
        bool m_ButtonHeld{};
    };

    // 操作行先于可变长度的正文. 过期的放弃/保存授权不会保存在详情中.
    void Workspace::DrawSceneFeedback(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (!state.document)
        {
            ImGui::TextDisabled("No scene document");
            return;
        }
        const auto &doc = *state.document;
        const auto &model = state.model;
        const bool available = state.allowActions && !m_Documents.HasDialog();
        FeedbackLayout layout(*this);
        // 窄窗按当前按钮的实际文字宽度折行, 可用性和异步正文均不改变操作位置.
        const auto continueRow = [](const char *next)
        {
            const auto &style = ImGui::GetStyle();
            const float width = ImGui::CalcTextSize(next).x + 2.f * style.FramePadding.x;
            const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
            if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right)
            {
                ImGui::SameLine();
            }
        };
        // 文件和导入各自推进. 整页操作绑定当前文档身份, 不因同一文档内的保存或编辑失效.
        PushOperation(doc.version.scene.index);
        PushOperation(doc.version.scene.generation);
        PushOperation(doc.operation);
        if (layout.FixedButton("Cancel file", available && doc.operation && doc.phase != SceneFilePhase::Cancelling))
        {
            frame.cancelDocument = doc.operation;
        }
        ImGui::PopID();
        continueRow("Cancel import");
        PushOperation(model.operation);
        if (layout.FixedButton("Cancel import", available && model.Pending()))
        {
            frame.cancelImport = model.operation;
        }
        ImGui::PopID();

        // 重试只进入相应的对话框, 不能直接重复 I/O 或实例化.
        const auto retry = [&](const char *label, ActionId action, bool failed)
        {
            if (layout.FixedButton(label, available && failed && !DisabledReason(action, state)))
            {
                Activate(action, state, frame);
                ImGui::CloseCurrentPopup();
            }
        };
        retry("Open...", ActionId::OpenScene, doc.lastFailure || state.fileError);
        continueRow(m_Documents.HasDeferredSave() ? "Resume save..." : "Save As...");
        if (m_Documents.HasDeferredSave())
        {
            // 本轮文件模态已经布局完毕. 关闭详情后由下次布局复核原尝试, 此按钮不重发文件请求.
            if (layout.FixedButton("Resume save...", available && !DisabledReason(ActionId::SaveSceneAs, state)))
            {
                m_Documents.ResumeSave();
                ImGui::CloseCurrentPopup();
            }
        }
        else
        {
            retry("Save As...", ActionId::SaveSceneAs, doc.lastFailure || state.fileError);
        }
        continueRow("Import...");
        retry("Import...", ActionId::ImportModel, model.phase == SceneImportPhase::Failed || state.importError);

        ImGui::SeparatorText("Scene status");
        if (doc.path)
        {
            const auto path = doc.path->generic_u8string();
            ImGui::TextUnformatted(PanelUi::Display(reinterpret_cast<const char *>(path.c_str())).c_str());
        }
        else
        {
            ImGui::TextUnformatted("Untitled scene");
        }
        ImGui::Text("%s / %s", doc.modified ? "Unsaved changes" : "Unmodified", FilePhaseName(doc.phase));
        // 操作号只解释已受理的文件任务. 保存后的替换未获受理时, 另列拒因并保留成功的保存回执.
        if (doc.activity.id)
        {
            ImGui::Text("%s #%llu%s", doc.activity.action == SceneFileAction::Open ? "Open" :
                doc.activity.action == SceneFileAction::SaveAs ? "Save As" : "Save",
                static_cast<unsigned long long>(doc.activity.id),
                doc.operation ? "" : doc.activity.cancelled ? " cancelled" :
                doc.activity.needsOverwrite ? " not saved (file exists)" :
                doc.lastFailure && !doc.activity.continuationDeclined ? " failed" : " complete");
            if (doc.activity.followsSave)
            {
                ImGui::TextUnformatted("Previous save completed before this open.");
            }
            if (const auto &full = doc.activity.longTarget)
            {
                // 受理路径已有 Assets/Scenes/ 前缀. 从末尾回找两级以区分同名文件, 原文另供复制.
                const auto parent = full->rfind('/', full->rfind('/') - 1);
                const auto tail = std::string_view(*full).substr(parent);
                ImGui::TextUnformatted(("..." + PanelUi::Display(tail)).c_str());
            }
            else
            {
                ImGui::TextUnformatted(PanelUi::Display(doc.activity.target.View()).c_str());
            }
        }
        if (state.fileError)
        {
            layout.Copy("File request declined", state.fileError->View());
        }
        if (doc.lastFailure)
        {
            // 文件结算后活动槽已清空. 失败详情仍属于最近受理的那次操作, 包括保存后被拒的跟进动作.
            PushOperation(doc.activity.id);
            layout.Copy(doc.activity.continuationDeclined ? "After save" : "File operation", doc.lastFailure->View());
            ImGui::PopID();
        }
        // 来源带路径和源 scene, 定位前核对身份, 保留原有的冲突及导入恢复入口.
        const auto locate = [&](const char *label, const ModelSource &source)
        {
            const auto path = source.path.generic_u8string();
            ImGui::PushID(static_cast<int>(ImHashData(path.data(), path.size())));
            PushOperation(source.scene);
            if (layout.LocateButton(label, available && state.assetBrowser && state.assets))
            {
                frame.focusAsset = source;
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopID();
            ImGui::PopID();
        };
        if (doc.modelConflict.has_value())
        {
            // 拒因可能只指向外部依赖. 用失败快照的模型路径和源 scene 定位, 不跟随当前卡片.
            const auto path = doc.modelConflict->path.generic_u8string();
            ImGui::TextWrapped("Scene %u / %s", doc.modelConflict->scene,
                PanelUi::Display(reinterpret_cast<const char *>(path.c_str())).c_str());
            locate("Show conflicting model in Assets", *doc.modelConflict);
            ImGui::TextWrapped("Restore matching files or refresh and apply the model before saving.");
        }
        else if (state.fileError || doc.lastFailure)
        {
            ImGui::TextUnformatted(doc.activity.continuationDeclined ?
                "Review the current scene before trying the next action again." :
                "Check the target and permissions. Use File to retry with the current scene.");
        }
        // 同一回执可能既要展开保存路径又要说明跟进失败的目标. 各自用原文复制, 展示时才转义缺字.
        if (doc.activity.longTarget || doc.activity.declinedOpen || doc.activity.declinedProject)
        {
            PushOperation(doc.activity.id);
            if (const auto &full = doc.activity.longTarget)
            {
                layout.Copy("Full file target", *full, PanelUi::Display(*full));
            }
            if (const auto &next = doc.activity.declinedOpen)
            {
                layout.Copy("Open not started", *next, PanelUi::Display(*next));
            }
            if (const auto &project = doc.activity.declinedProject)
            {
                layout.Copy("Project switch failed", *project, PanelUi::Display(*project));
            }
            ImGui::PopID();
        }
        // 导入拒因可能没有受理号, 分组随文档保留. 已受理的任务另用自己的操作号区分同文回执.
        layout.BeginGroup(ImGui::GetID("Model import"));
        ImGui::SeparatorText("Model import");
        if (state.importError)
        {
            layout.Copy("Import request declined", state.importError->View());
        }
        if (model.phase != SceneImportPhase::Idle)
        {
            ImGui::Text("#%llu %s", static_cast<unsigned long long>(model.operation), ImportName(model.phase));
            ImGui::TextUnformatted(PanelUi::Display(model.path.View()).c_str());
            PushOperation(model.operation);
            layout.Copy("Import details", model.detail.View());
            // 名称用于回看导入记录. 定位只接受创建时的运行句柄, 重做恢复的同名根也须重新选择.
            if (model.root && state.scene && state.scene->Get(*model.root))
            {
                ImGui::TextWrapped("Instance root: %s", PanelUi::Display(model.name.View()).c_str());
                if (layout.LocateButton("Select instance root", available && !state.frozen))
                {
                    frame.selection = *model.root;
                    SetVisible(ActionId::ToggleHierarchy, true, frame);
                    Reveal(ActionId::ToggleHierarchy);
                    ImGui::CloseCurrentPopup();
                }
            }
            if (model.phase == SceneImportPhase::Failed && model.modelSource)
            {
                locate("Show model source in Assets", *model.modelSource);
            }
            ImGui::PopID();
        }
        else
        {
            ImGui::TextDisabled("Idle");
        }
        if (state.importError || model.phase == SceneImportPhase::Failed)
        {
            ImGui::TextWrapped("Check the source model and dependencies, then retry Import Model.");
        }
        if (state.editError)
        {
            layout.Copy("Edit declined", state.editError->View());
        }
        if (state.gizmoError)
        {
            layout.Copy("Transform", state.gizmoError->View());
        }
        ImGui::PopID();
        ImGui::PopID();
    }

    // 最近窗口的合成事实和 View 已接受的颜色分开列出. 显示旧图不能推进请求状态.
    void Workspace::DrawFrameFeedback(const WorkspaceState &state)
    {
        FeedbackLayout layout(*this);
        ImGui::SeparatorText("Frame status");
        ImGui::TextUnformatted(ImageName(state.display.image));
        if (state.display.ticket)
        {
            ImGui::Text("Window ticket %llu", static_cast<unsigned long long>(state.display.ticket));
        }
        else
        {
            ImGui::TextDisabled("Window ticket unconfirmed");
        }
        if (state.view && state.scene)
        {
            // 确认值来自已接受颜色, 与当前的请求和准备原因分开显示.
            const auto &view = *state.view;
            const auto path = view.OpaqueSettings(state.scene->Id());
            ImGui::Text("Requested %s / %s", OpaquePathNames[std::size_t(path.requested)],
                ViewStatus(view.Settings().reason));
            if (path.HasPreparationIssue())
            {
                layout.Copy("Path preparation", path.detail ? path.detail->View() : ViewStatus(path.reason));
            }
            if (const auto *last = view.AcceptedScenePreview())
            {
                ImGui::Text("Last accepted %s / %u x %u / ticket %llu%s", ScenePreviewName(*last),
                    last->outputExtent.width, last->outputExtent.height,
                    static_cast<unsigned long long>(last->submission),
                    last->scene == state.scene->Id() ? "" : " (previous scene)");
                if (last->degradation)
                {
                    layout.Copy("Last accepted degradation", last->degradation->View());
                }
            }
            // 工作区只借用当前请求的准备报告, 不从全局 Shader 队列推断各效果是否失败.
            if (const auto *effects = view.EffectFailures(*state.scene))
            {
                const auto show = [&](const char *label, const Renderer::EffectShaderFailures::Detail &detail)
                {
                    if (detail)
                    {
                        layout.Copy(label, detail->View());
                    }
                };
                show("Ambient occlusion", effects->ambientOcclusion);
                show("Contact shadows", effects->contactShadows);
                show("Reflections", effects->reflections);
                show("Height fog", effects->heightFog);
                show("Depth of field", effects->depthOfField);
                show("Bloom", effects->bloom);
            }
        }
        if (state.overlayReason)
        {
            layout.Copy("Overlay", state.overlayReason->View());
        }
        // 主图首错与所属文档保持相邻. 并发到达的离屏诊断另起一组, 不插入主因与操作之间.
        if (const auto &issue = state.frameDiagnostic)
        {
            layout.BeginGroup(issue->record);
            ImGui::SeparatorText(issue->Historical() ? "Frame history" : "Frame issue");
            using enum FrameRecovery;
            const auto result = issue->recovery;
            ImGui::TextUnformatted(result == Normal ? "Recovered" : result == PreviousDocument ? "Previous document" :
                result == Superseded ? "Request replaced" : result == SafeUi ? "Safe UI" :
                result == Stopped ? "Rendering stopped" : result == Cancelled ? "Frame cancelled" : "Failed attempt");
            const auto &target = issue->subject;
            ImGui::TextUnformatted(PanelUi::Display(issue->document.View()).c_str());
            ImGui::Text("Scene %u:%llu / View %u:%llu / layout %llu / content %llu", target.scene.index,
                static_cast<unsigned long long>(target.scene.generation), target.view.index,
                static_cast<unsigned long long>(target.view.generation), static_cast<unsigned long long>(target.layout),
                static_cast<unsigned long long>(target.content));
            if (issue->ticket)
            {
                ImGui::Text("Window ticket at failure %llu", static_cast<unsigned long long>(issue->ticket));
            }
            PushOperation(issue->record);
            layout.Copy("Primary failure", issue->primary.View());
            if (issue->additional)
            {
                layout.Copy("Additional causes", issue->additional->View());
            }
            ImGui::PopID();
            if (!issue->Historical())
            {
                ImGui::TextWrapped("Check View Settings and Log. Recoverable frames retry on the next attempt.");
            }
        }
        if (const auto &issue = state.offscreenDiagnostic)
        {
            layout.BeginGroup(issue->record);
            using enum FrameRecovery;
            const auto &request = issue->request;
            ImGui::SeparatorText(issue->recovery == Failed ? "Offscreen issue" : "Offscreen history");
            ImGui::TextUnformatted(PanelUi::Display(issue->document.View()).c_str());
            ImGui::Text("Scene %u:%llu / View %u:%llu / layout %llu", issue->scene.index, issue->scene.generation,
                request.view.index, request.view.generation, request.requestRevision);
            ImGui::Text("Render %u x %u / Output %u x %u", request.renderExtent.width, request.renderExtent.height,
                request.outputExtent.width, request.outputExtent.height);
            if (issue->recovery == Normal)
            {
                ImGui::Text("Recovered / offscreen ticket %llu", issue->submission);
            }
            else if (issue->recovery != Failed)
            {
                ImGui::TextUnformatted(issue->recovery == PreviousDocument ? "Previous document" :
                    "Request replaced or withdrawn");
            }
            PushOperation(issue->record);
            layout.Copy("Offscreen failure", issue->detail.View());
            ImGui::PopID();
        }
    }

    // 多来源同时工作时只选一条主要提示, 其余计入摘要并在各页保留原身份.
    void Workspace::DrawFeedback(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto *doc = state.document;
        const auto *view = state.view;
        const auto *shots = state.screenshots;
        const auto *window = state.window;
        using enum FrameImage;
        const auto image = state.display.image;
        const char *message = image == Current ? "Ready" : ImageName(image);
        Page page = Page::Frame;
        int priority = 0;
        int notices = 0;
        // 每个提示计数一次. 同级沿用先登记的来源, 页签打开后只由用户切换.
        const auto offer = [&](Page source, const char *text, int rank)
        {
            ++notices;
            if (priority < rank)
            {
                message = text;
                priority = rank;
                page = source;
            }
        };
        if (state.fileError || (doc && doc->lastFailure))
        {
            offer(Page::Scene, m_Narrow ? "File error" : "Scene file error", 3);
        }
        if (state.importError || state.model.phase == SceneImportPhase::Failed)
        {
            offer(Page::Scene, "Import failed", 3);
        }
        if (state.editError || state.gizmoError)
        {
            offer(Page::Scene, "Edit issue", 3);
        }
        if (const auto *stats = state.statistics)
        {
            if (stats->shaderIssue && stats->shaderIssue->Current())
            {
                const bool pending = stats->shader.state == Renderer::ShaderPreparationState::Pending;
                offer(Page::Frame, pending ? "Shader pending" : "Shader failed", pending ? 2 : 3);
            }
            if (stats->uploadIssue && stats->uploadIssue->Current())
            {
                offer(Page::Frame, stats->uploadIssue->waiting ? "Upload pending" : "Upload failed",
                      stats->uploadIssue->waiting ? 2 : 3);
            }
            if (stats->presentIssue && stats->presentIssue->Current())
            {
                offer(Page::Frame, "Not presented", 3);
            }
        }
        if (state.frameDiagnostic && !state.frameDiagnostic->Historical())
        {
            offer(Page::Frame, "Frame issue", 3);
        }
        if (state.offscreenDiagnostic && state.offscreenDiagnostic->recovery == FrameRecovery::Failed)
        {
            offer(Page::Frame, "Offscreen issue", 3);
        }
        if (shots && CaptureIssue(state))
        {
            offer(Page::Capture, "Capture issue", 3);
        }
        if (window && (window->swapIntervalFailure || window->titleFailure))
        {
            offer(Page::Window, "Window request declined", 3);
        }
        if (image == Retained || image == Placeholder)
        {
            offer(Page::Frame, ImageName(image), 2);
        }
        if (doc && doc->operation)
        {
            offer(Page::Scene, FilePhaseName(doc->phase), 1);
        }
        if (state.model.Pending())
        {
            offer(Page::Scene, ImportName(state.model.phase), 1);
        }
        if (shots)
        {
            for (const auto &entry : shots->active)
            {
                if (entry.id)
                {
                    offer(Page::Capture, ScreenshotPhaseName(entry.phase), 1);
                }
            }
        }
        const auto *current = view && state.scene ? view->CurrentScenePreview(*state.scene) : nullptr;
        if (view && state.scene && state.edits.viewportVisible)
        {
            const auto path = view->OpaqueSettings(state.scene->Id());
            const auto reason = path.HasPreparationIssue() ? path.reason : view->Settings().reason;
            if (reason != Renderer::ViewSettingReason::None)
            {
                offer(Page::Frame, m_Narrow ? (Waiting(reason) ? "View pending" : "View failed") :
                    ViewStatus(reason), Waiting(reason) ? 1 : 3);
            }
            if (view->EffectFailures(*state.scene) || state.overlayReason || (current && current->degradation))
            {
                offer(Page::Frame, "Rendering degraded", 2);
            }
        }

        const float em = ImGui::GetFontSize();
        const bool compact = ImGui::GetWindowWidth() < em * 26.f;
        std::string selection;
        if (m_Narrow && state.scene && state.selection)
        {
            if (const auto selected = state.scene->Get(*state.selection))
            {
                const auto &name = selected->record.properties.name;
                selection = PanelUi::Display(name.empty() ? "(Unnamed)" : name);
            }
        }
        if (ImGui::SmallButton(compact ? "...###Details" : "Details###Details") && state.allowActions)
        {
            m_OpenDetails = page;
        }
        // 空间不足以单列名称时仍可从详情按钮查询当前选择.
        if (!selection.empty())
        {
            PanelUi::Tooltip("Workspace details / Selected: " + selection);
        }
        else
        {
            PanelUi::Tooltip("Workspace details");
        }
        if (m_OpenDetails && state.allowActions)
        {
            m_Page = *m_OpenDetails;
            m_CopyResult = nullptr;
            ImGui::OpenPopup("Workspace details");
        }
        m_OpenDetails.reset();

        // brief 为允许显示的短标题字节数, 零表示直接省略超宽部分. 悬停始终使用未缩短的字符串.
        const auto clip = [](const std::string &text, float width, ImU32 color, std::size_t brief = 0)
        {
            if (width <= 0.f)
            {
                return;
            }
            const auto pos = ImGui::GetCursorScreenPos();
            const float height = ImGui::GetFrameHeight();
            const char *end = text.data() + text.size();
            if (brief && ImGui::CalcTextSize(text.data(), end).x > width)
            {
                end = text.data() + brief;
            }
            // 显式结束地址保留名称内的字面 ##, 悬停始终提供完整正文.
            ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {pos.x, pos.y + ImGui::GetStyle().FramePadding.y},
                {pos.x + width, pos.y + height}, pos.x + width, text.data(), end, nullptr);
            ImGui::PopStyleColor();
            ImGui::Dummy({width, height});
            PanelUi::Tooltip(text);
        };
        const float margin = ImGui::GetStyle().ItemSpacing.x;
        const float remaining = ImGui::GetWindowWidth() - ImGui::GetCursorPosX() - margin;
        // 按固定示例预留状态区, 避免故障和就绪切换时改变名称的悬停范围.
        const float sourceWidth = ImGui::CalcTextSize("[x] Capture").x;
        const float nameWidth = std::min(remaining * 0.38f, remaining - sourceWidth - margin);
        if (!selection.empty() && nameWidth >= 2.f * em)
        {
            clip(selection, nameWidth, ImGui::GetColorU32(ImGuiCol_Text));
        }
        char suffix[96]{};
        if (current && image == Current)
        {
            std::snprintf(suffix, sizeof(suffix), "  |  %s  %u x %u",
                OpaquePathNames[std::size_t(current->opaquePath)], current->outputExtent.width,
                current->outputExtent.height);
        }
        std::string summary = priority == 3 ? "[x] " : priority == 2 ? "[!] " : "";
        // 窄窗先给出可识别的故障来源, 详情入口仍打开实际获选页.
        const std::string_view headline(message);
        const auto firstWord = headline.substr(0, headline.find(' '));
        const auto sourceLength = summary.size() + firstWord.size();
        summary += message;
        const auto headlineLength = summary.size();
        if (notices > 1)
        {
            summary += "  +" + std::to_string(notices - 1);
        }
        if (image == Retained && priority == 3)
        {
            summary += "  |  Old image";
        }
        summary += suffix;
        const auto color = priority == 3 ? IM_COL32(255, 150, 130, 255) :
            priority == 2 ? IM_COL32(255, 212, 122, 255) : ImGui::GetColorU32(ImGuiCol_Text);
        const float width = ImGui::GetWindowWidth() - ImGui::GetCursorPosX() - margin;
        // 故障提示先让出附加计数和尺寸, 再缩为标记及完整来源, 避免留下半个单词.
        const bool fits = ImGui::CalcTextSize(summary.data(), summary.data() + headlineLength).x <= width;
        clip(summary, width, color, m_Narrow && priority == 3 ? (fits ? headlineLength : sourceLength) : 0);

        const auto *vp = ImGui::GetMainViewport();
        const ImVec2 size{std::min(36.f * em, vp->Size.x - em), std::min(23.f * em, vp->Size.y - 4.f * em)};
        ImGui::SetNextWindowSize({std::max(em, size.x), std::max(em, size.y)});
        ImGui::SetNextWindowPos({vp->Pos.x + vp->Size.x - 0.5f * em,
            vp->Pos.y + vp->Size.y - ImGui::GetFrameHeight() - 0.4f * em}, ImGuiCond_Always, {1, 1});
        if (ImGui::BeginPopup("Workspace details", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
        {
            constexpr std::array labels{"Scene", "Frame", "Capture", "Window"};
            const bool twoRows = ImGui::GetContentRegionAvail().x < 18.f * em;
            for (std::size_t i = 0; i < labels.size(); ++i)
            {
                if (i && !(twoRows && i == 2))
                {
                    ImGui::SameLine();
                }
                const auto target = static_cast<Page>(i);
                ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(
                    m_Page == target ? ImGuiCol_ButtonActive : ImGuiCol_Button));
                if (ImGui::Button(labels[i]))
                {
                    m_Page = target;
                    m_CopyResult = nullptr;
                }
                ImGui::PopStyleColor();
            }
            // 固定入口不随成功或失败移动. 记录换代后按下的旧按钮不能定位新问题.
            if (const auto *stats = state.statistics)
            {
                // 用本轮看到的记录号绑定按下和释放. 打开目标页后再次比对, 定位本身不重试业务操作.
                const auto locate = [&](const char *label, int target, const auto &record)
                {
                    const auto id = record ? record->id : 0;
                    PushOperation(id);
                    ImGui::BeginDisabled(!state.allowActions);
                    if (ImGui::SmallButton(label))
                    {
                        m_Diagnostics.Locate(target, id);
                        SetVisible(ActionId::ToggleResources, true, frame);
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::EndDisabled();
                    ImGui::PopID();
                };
                locate("Shader", 2, stats->shaderIssue);
                ImGui::SameLine();
                locate("Uploads", 1, stats->uploadIssue);
                if (!twoRows)
                {
                    ImGui::SameLine();
                }
                locate("Present", 3, stats->presentIssue);
            }
            const auto *hint = twoRows ? "Esc to close" : "Details  /  Esc to close";
            // 固定提示行也显示定位结果, 不让长列表把失败原因完全挤到当前滚动范围外.
            if (m_Page == Page::Capture && shots && shots->located && !m_CopyResult)
            {
                ImGui::TextDisabled("#%llu %s", static_cast<unsigned long long>(shots->located),
                    shots->locationError.empty() ? "Sent to File Explorer" : "Locate failed - see below");
            }
            else
            {
                ImGui::TextDisabled("%s", m_CopyResult ? m_CopyResult : hint);
            }
            ImGui::PushID(static_cast<int>(m_Page));
            if (m_Page == Page::Capture)
            {
                PrepareCaptureScroll(state, "Body");
            }
            if (ImGui::BeginChild("Body", {}, 0, ImGuiWindowFlags_AlwaysVerticalScrollbar))
            {
                ImGui::PushTextWrapPos(0.f);
                switch (m_Page)
                {
                case Page::Scene: DrawSceneFeedback(state, frame); break;
                case Page::Frame: DrawFrameFeedback(state); break;
                case Page::Capture: DrawCaptureFeedback(state, frame, true); break;
                case Page::Window:
                    if (window)
                    {
                        ImGui::TextUnformatted(state.backend == Platform::GraphicsBackend::Vulkan ?
                            "Window > FIFO (read-only)" : "Window > VSync");
                        if (state.backend == Platform::GraphicsBackend::Vulkan)
                        {
                            ImGui::TextUnformatted(window->fifo ? "FIFO confirmed" : "Presentation not confirmed");
                        }
                        else
                        {
                            ImGui::Text("Requested interval %d", window->requestedSwapInterval);
                            if (window->effectiveSwapInterval)
                            {
                                ImGui::Text("Last confirmed interval %d", *window->effectiveSwapInterval);
                            }
                            else
                            {
                                ImGui::TextDisabled("Effective interval not confirmed");
                            }
                        }
                        if (window->swapIntervalFailure)
                        {
                            Explain("Synchronization", window->swapIntervalFailure->View());
                        }
                        if (window->titleFailure)
                        {
                            Explain("Title", window->titleFailure->View());
                        }
                    }
                    break;
                }
                ImGui::PopTextWrapPos();
            }
            ImGui::EndChild();
            ImGui::PopID();
            ImGui::EndPopup();
        }
    }
}
