#include "AssetUse.hpp"

/// @file
/// @brief 项目内的使用动作. 目录所有者管理结果集, 这里绑定来源和接收位置, 会话在封存后复验.

#include <algorithm>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>

#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 交给路径入口的是完整 UTF-8. 控件的缺字替代和截短只用于显示.
    static std::string SourceText(const std::filesystem::path &path)
    {
        const auto bytes = path.generic_u8string();
        return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    static bool Editable(const WorkspaceState &state)
    {
        return state.allowActions && state.scene && state.assets && state.assetBrowser &&
               !state.frozen && !state.navigating && !state.gizmoActive;
    }

    // 拖放期间同一登记也可能刷新. 观察原始请求号, 不把保留的旧 CPU 版本解释为新请求.
    static Asset::AssetRequest RegisteredSource(const Asset::AssetManager &assets, const BrowserAsset &source)
    {
        const auto id = AssetBrowser::Registered(assets, source);
        using enum Asset::CatalogKind;
        return {id, source.kind == Model ? assets.StatusModel(id).request :
            source.kind == Image ? assets.Status(id).request : assets.StatusEnvironment(id).request};
    }

    void AssetUse::StopQuery() noexcept
    {
        if (m_Jobs && m_Job.IsValid())
        {
            m_Jobs->Cancel(std::exchange(m_Job, {}));
        }
        m_List = {};
    }

    void AssetUse::Cancel() noexcept
    {
        StopQuery();
        m_Mode = Mode::Idle;
        m_Open = false;
        m_Inspect = m_AimNext = m_ListChoice = m_FromBrowser = false;
        m_Source.reset();
        m_Target.reset();
        m_Model.reset();
        m_Locked.reset();
        m_Message.clear();
    }

    void AssetUse::Start(Mode mode, Scene::SceneId scene)
    {
        m_Mode = mode;
        m_Document = scene;
        m_Open = mode == Mode::Choose || mode == Mode::Scenes || mode == Mode::Origin;
    }

    // 保留布局开始时的占用, 结束手势的这一批也不能再触发视口拾取.
    // 旧查询可能已完成但尚未取走, 只有当前仍持有的查询号可以填入列表.
    void AssetUse::Begin(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        frame.use = this;
        frame.usingAsset = Busy();
        m_Seen = false;
        m_Drop.reset();
        m_Released = state.release;
        if (!Busy() && (state.press || !ImGui::IsMouseDown(0)))
        {
            m_Source.reset();
        }
        if (state.press)
        {
            m_CancelledDrag = false;
        }
        if (state.escape || !state.allowActions)
        {
            m_CancelledDrag = true;
        }
        if (!Editable(state) || (Busy() && state.scene->Id() != m_Document) || (state.escape && !m_HasPopup))
        {
            Cancel();
        }
        if (m_Jobs)
        {
            while (auto result = m_Jobs->TakeCompleted())
            {
                if (m_Job.IsValid() && result->number == m_Query)
                {
                    m_List = std::move(result->list);
                    m_Job = {};
                }
            }
        }
    }

    void AssetUse::ChooseModel(const WorkspaceState &state, const std::filesystem::path &folder)
    {
        if (Editable(state) && !state.model.Pending())
        {
            Cancel();
            Start(Mode::Choose, state.scene->Id());
            m_Chooser.StartAssetChooser(Asset::CatalogKind::Model, folder);
        }
    }

    // 显式查询与正式加载的结果分开. 限一条运行中的旧查询和一条后继, 取消不等待文件读取.
    void AssetUse::ReadScenes(const WorkspaceState &state, BrowserAsset source, bool inspect)
    {
        StopQuery();
        Start(Mode::Scenes, state.scene->Id());
        m_Source = std::move(source);
        m_Inspect = inspect;
        try
        {
            if (!m_Jobs)
            {
                m_Jobs = std::make_unique<Jobs>(2, 1, +[](const Query &query, std::stop_token stop) noexcept
                {
                    return Result{query.number, query.reader.Scenes(query.path, stop)};
                });
            }
            if (Core::AdvanceGeneration(m_Query))
            {
                auto input = std::make_unique<Query>(m_Query, state.assets->PreviewSource(), m_Source->path);
                const auto job = m_Jobs->TrySubmit(std::move(input));
                if (const auto *id = std::get_if<Jobs::Id>(&job))
                {
                    m_Job = *id;
                    return;
                }
            }
            m_Message = "Scene query is busy. Try again.";
        }
        catch (const std::exception &)
        {
            m_Message = "Cannot start the source scene query";
        }
    }

    void AssetUse::Inspect(const WorkspaceState &state, const BrowserAsset &source)
    {
        if (!Busy() && Editable(state))
        {
            ReadScenes(state, source, true);
        }
    }

    void AssetUse::Place(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserAsset &source)
    {
        if (!Busy() && Editable(state) && !state.model.Pending())
        {
            m_FromBrowser = true;
            ConfirmModel(state, frame, PlaceModel{source});
        }
    }

    // 明确编号或就绪的默认登记可直接交给导入入口. 其它默认请求先读声明,
    // 多 scene 无默认时保留本次落点. 此处不决定已发布版本能否使用列表中的编号.
    void AssetUse::ConfirmModel(const WorkspaceState &state, WorkspaceFrame &frame, PlaceModel model)
    {
        const auto registered = AssetBrowser::Registered(*state.assets, model.source);
        const auto loaded = state.assets->StatusModel(registered);
        if (model.source.scene || loaded.state == Asset::AssetState::CpuReady)
        {
            frame.place = std::move(model);
            Cancel();
            return;
        }
        // 交给异步列表前由会话在当前帧复验点位. 之后只保留世界坐标.
        frame.lockPoint = model.sample;
        model.sample = 0;
        m_Model = std::move(model);
        ReadScenes(state, m_Model->source, false);
    }

    // 操作号和主文件摘要一起限定所选编号. 同名与无名项均用编号区分.
    void AssetUse::DrawScenes(WorkspaceFrame &frame)
    {
        ImGui::TextUnformatted("Source scenes");
        ImGui::TextWrapped("%s", PanelUi::Display(SourceText(m_Source->path)).c_str());
        const auto *list = std::get_if<Asset::ModelScenes>(&m_List);
        if (!list)
        {
            const auto *failure = std::get_if<Asset::AssetFailure>(&m_List);
            const auto message = failure ? failure->description.View() : std::string_view(m_Message);
            ImGui::TextWrapped("%s", m_Job.IsValid() ? "Reading scene names..." : PanelUi::Display(message).c_str());
            return;
        }
        if (!m_Inspect && !m_ListChoice && (list->defaultScene || list->names.size() == 1))
        {
            // 新列表到达时不能让按住的取消变成确认.
            if (ImGui::IsAnyItemActive() || ImGui::IsMouseDown(0))
            {
                return;
            }
            m_Model->source.inspected = list->fingerprint;
            frame.place = std::move(m_Model);
            Cancel();
            return;
        }
        if (m_ListChoice)
        {
            ImGui::Checkbox("Pick in viewport after choosing (otherwise use origin)", &m_AimNext);
        }
        ImGui::TextWrapped("Choose a source scene by index. This does not validate its dependencies.");
        if (ImGui::BeginChild("##scenes", {0, 0}, ImGuiChildFlags_Borders))
        {
            ImGuiListClipper rows;
            rows.Begin(static_cast<int>(list->names.size()));
            while (rows.Step())
            {
                for (int i = rows.DisplayStart; i < rows.DisplayEnd; ++i)
                {
                    const auto index = static_cast<std::uint32_t>(i);
                    const auto &name = list->names[index];
                    const auto label = std::to_string(index) + (list->defaultScene == index ? " (default)  " : "  ") +
                        (name.empty() ? "(unnamed)" : PanelUi::Display(name));
                    ImGui::PushID(i);
                    const auto position = ImGui::GetCursorScreenPos();
                    const bool chosen = ImGui::Selectable("##scene", m_Source->scene == index,
                        ImGuiSelectableFlags_NoAutoClosePopups, {0, ImGui::GetTextLineHeight()});
                    ImGui::GetWindowDrawList()->AddText(position, ImGui::GetColorU32(ImGuiCol_Text), label.c_str());
                    PanelUi::Tooltip(label);
                    ImGui::PopID();
                    if (chosen)
                    {
                        m_Source->scene = index;
                        m_Source->inspected = list->fingerprint;
                        if (m_Inspect)
                        {
                            frame.asset = AssetBrowserIntent{AssetBrowserAction::Select, m_Document, *m_Source};
                        }
                        else if (m_AimNext)
                        {
                            StopQuery();
                            Start(Mode::Aim, m_Document);
                            ImGui::EndChild();
                            return;
                        }
                        else
                        {
                            if (m_FromBrowser)
                            {
                                frame.asset = AssetBrowserIntent{AssetBrowserAction::Select, m_Document, *m_Source};
                            }
                            m_Model->source = *m_Source;
                            frame.place = std::move(m_Model);
                        }
                        Cancel();
                        ImGui::EndChild();
                        return;
                    }
                }
            }
        }
        ImGui::EndChild();
    }

    // 选择器, 拖放和环境菜单在这里交出值副本. 退出面板交互不影响会话持有的共享请求.
    void AssetUse::Deliver(WorkspaceFrame &frame, const BrowserAsset &source, const PhysicalResourceIntent &target)
    {
        auto intent = target;
        intent.path = SourceText(source.path);
        intent.catalog = true;
        frame.physicalSource = std::move(intent);
        Cancel();
    }

    void AssetUse::Environment(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserAsset &source)
    {
        if (!Busy() && Editable(state))
        {
            Deliver(frame, source, PhysicalResourceIntent{state.scene->Id(), {}});
        }
    }

    // 目录返回的激活与下方确认按钮使用同一行. 文件选择器从默认 scene 起步,
    // 只有本窗口的显式列表选择才带入编号和主文件指纹.
    void AssetUse::DrawChooser(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const bool model = !m_Target;
        const bool image = !model && std::holds_alternative<TextureTarget>(m_Target->target);
        const float em = ImGui::GetFontSize();
        ImGui::TextUnformatted(model ? "Import Model" : image ? "Choose a texture" : "Choose a World environment");
        ImGui::PushID(static_cast<int>(m_Chooser.Epoch()));
        if (model && ImGui::Button("Enter path"))
        {
            frame.manualImport = true;
            Cancel();
            ImGui::PopID();
            return;
        }
        ImGui::PopID();
        const float height = std::max(6.f * em, ImGui::GetContentRegionAvail().y - 5.f * em);
        auto opened = m_Chooser.Draw(state, frame, height, true);
        const auto *row = m_Chooser.Chosen();
        ImGui::PushID(static_cast<int>(m_Chooser.Epoch()));
        ImGui::BeginDisabled(!row);
        const bool accept = ImGui::Button(model ? "Place at origin" : "Assign") || opened.has_value();
        bool aim = false;
        bool scenes = false;
        if (model)
        {
            ImGui::SameLine();
            aim = ImGui::Button("Pick in viewport");
            ImGui::SameLine();
            scenes = ImGui::Button("Scenes...");
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        if (row)
        {
            ImGui::TextWrapped("%s", PanelUi::Display(row->text).c_str());
            BrowserAsset source{row->path, *row->kind, {}};
            if (aim)
            {
                m_Source = source;
                Start(Mode::Aim, m_Document);
            }
            else if (scenes)
            {
                m_Model = PlaceModel{source};
                ReadScenes(state, source, false);
                m_ListChoice = true;
            }
            else if (accept && model)
            {
                ConfirmModel(state, frame, PlaceModel{source});
            }
            else if (accept)
            {
                Deliver(frame, source, *m_Target);
            }
        }
    }

    bool AssetUse::Drag(const WorkspaceState &state, const BrowserEntry &entry, bool selected, unsigned epoch)
    {
        if (Busy() && !Dragging())
        {
            return false;
        }
        // 按下和越过阈值可以相隔多帧. 在按下时固定选项与登记, 不能等加载结束才给旧按下补发资格.
        if (ImGui::IsItemClicked())
        {
            m_CancelledDrag |= !Editable(state) ||
                (entry.kind == Asset::CatalogKind::Model && state.model.Pending());
            if (!m_CancelledDrag)
            {
                m_Document = state.scene->Id();
                m_DragSelection = state.selection;
                m_Source = selected ? *state.assetBrowser->Selection() : BrowserAsset{entry.path, *entry.kind, {}};
                m_Source->path = entry.path;
                m_Epoch = epoch;
                const auto registration = RegisteredSource(*state.assets, *m_Source);
                m_Registration = registration.asset;
                m_Request = registration.request;
            }
        }
        if (!m_Source || m_CancelledDrag || !Editable(state) || state.scene->Id() != m_Document ||
            !ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoHoldToOpenOthers))
        {
            return false;
        }
        if (!Dragging())
        {
            Start(Mode::Drag, m_Document);
            m_FromBrowser = true;
        }
        // ImGui 只持有类别标识. 路径, 目标和项目寿命都归本次手势.
        ImGui::SetDragDropPayload("Physara.Project", nullptr, 0);
        ImGui::TextUnformatted(PanelUi::Display(SourceText(m_Source->path)).c_str());
        ImGui::TextUnformatted(m_Source->kind == Asset::CatalogKind::Model ? "Place in viewport" :
            m_Source->kind == Asset::CatalogKind::Image ? "Drop on a texture slot" : "Drop on World environment");
        ImGui::EndDragDropSource();
        return true;
    }

    // 松开位置和裁剪矩形均使用逻辑坐标. 指针批末可能已在另一个控件上.
    static bool Inside(const ImRect &rect, Platform::LogicalPoint point)
    {
        const ImVec2 pos{static_cast<float>(point.x), static_cast<float>(point.y)};
        ImGuiWindow *window = nullptr;
        ImGui::FindHoveredWindowEx(pos, true, &window, nullptr);
        return window && window == ImGui::GetCurrentWindow() && rect.Contains(pos) && window->ClipRect.Contains(pos);
    }

    void AssetUse::Field(WorkspaceFrame &frame, PhysicalResourceTarget target, std::optional<std::uint32_t> initialUv,
                         const char *label, const char *rejection, bool expanded, const std::filesystem::path *source,
                         Asset::AssetId asset, Asset::ContentRevision revision)
    {
        const bool allowed = rejection == nullptr;
        const auto *slot = std::get_if<TextureTarget>(&target);
        const auto kind = slot ? Asset::CatalogKind::Image : Asset::CatalogKind::Environment;
        const auto scene = slot ? slot->surface.entity.scene : std::get<Scene::SceneId>(target);
        auto rect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        rect.Max.x = std::max(rect.Max.x, ImGui::GetCurrentWindow()->WorkRect.Max.x);
        // 比较释放点所指的槽和它自己上一帧的身份. 光标可以在一次输入批里从相邻槽移入并释放,
        // 但滚动重排, 固定模型或槽绑定换代后, 不能把原位置的按下交给替补字段.
        const auto site = slot ? static_cast<std::size_t>(slot->slot) : Scene::MaterialSlotCount;
        const FieldSite current{target, asset, revision, {rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y},
                                ImGui::GetFrameCount(), allowed};
        const auto previous = std::exchange(m_Sites[site], current);
        // 目标和已绑定的图像版本分别比较. 世界属于文档, 纹理目标还含实体代, 固定模型和源槽.
        if (m_Target && m_Target->target == target && allowed && expanded &&
            asset == m_FieldAsset && revision == m_FieldRevision)
        {
            m_Seen = true;
        }
        const auto mouse = ImGui::GetMousePos();
        const auto cursor = m_Released.value_or(Platform::LogicalPoint{mouse.x, mouse.y});
        if (Dragging() && m_Source->kind != Asset::CatalogKind::Model)
        {
            const bool valid = allowed && m_Source->kind == kind;
            const bool hovered = Inside(rect, cursor);
            const auto tint = valid ? IM_COL32(46, 205, 174, 255) : IM_COL32(223, 133, 87, 255);
            ImGui::GetWindowDrawList()->AddRect(rect.Min, rect.Max, tint, 3.f, 0, hovered ? 2.f : 1.f);
            if (hovered)
            {
                m_Message = rejection ? rejection :
                    !valid ? "This resource type does not match the target" : label;
                if (valid && (!previous.allowed || previous.frame != current.frame - 1 ||
                    previous.target != target || previous.asset != asset || previous.revision != revision ||
                    previous.rect != current.rect))
                {
                    ImGui::SetTooltip("Target changed. Drag again.");
                    m_CancelledDrag = true;
                }
                else if (valid)
                {
                    m_Drop = PhysicalResourceIntent{target, {}, initialUv};
                }
            }
        }
        if (!expanded)
        {
            return;
        }
        ImGui::PushID(slot ? static_cast<int>(slot->slot) : -1);
        ImGui::BeginDisabled(!allowed || Busy());
        if (ImGui::SmallButton(slot ? "Choose texture..." : "Choose EXR..."))
        {
            Start(Mode::Choose, scene);
            m_FieldAsset = asset;
            m_FieldRevision = revision;
            m_Target = PhysicalResourceIntent{target, {}, initialUv};
            m_Seen = true;
            m_Chooser.StartAssetChooser(kind, source ? source->parent_path() : std::filesystem::path{});
        }
        ImGui::EndDisabled();
        if (rejection)
        {
            ImGui::TextWrapped("%s", rejection);
        }
        if (source && ImGui::SmallButton("Show source"))
        {
            frame.locate = BrowserAsset{*source, kind, {}};
        }
        ImGui::PopID();
    }

    // 锁定松开或点选的实际位置. 主机晚一轮交付时, 不以这时的鼠标位置替代.
    void AssetUse::Aim(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const bool drag = Dragging();
        auto &layout = frame.viewport;
        const auto &image = layout.image;
        const auto mouse = ImGui::GetMousePos();
        const auto trigger = drag ? m_Released : state.press;
        const auto cursor = m_Locked.value_or(trigger.value_or(Platform::LogicalPoint{mouse.x, mouse.y}));
        const auto &clip = image.clip;
        const bool inside = image.list && cursor.x >= image.origin.x && cursor.y >= image.origin.y &&
            cursor.x < image.origin.x + image.size.x && cursor.y < image.origin.y + image.size.y &&
            cursor.x >= clip.x && cursor.x < clip.z && cursor.y >= clip.y && cursor.y < clip.w &&
            layout.OwnsPointer(cursor);
        if (!inside)
        {
            if (trigger || m_Locked || !image.list)
            {
                Cancel();
            }
            else if (!drag)
            {
                ImGui::SetTooltip("Click in the viewport to place the model. Esc cancels.");
            }
            return;
        }
        if (trigger && !m_Locked)
        {
            m_Locked = cursor;
            Start(Mode::Waiting, m_Document);
        }
        frame.sample = cursor;
        const auto *probe = state.probe && state.probe->cursor == cursor ? state.probe : nullptr;
        const auto *point = probe && probe->point ? &*probe->point : nullptr;
        const auto *error = probe && probe->error ? &*probe->error : nullptr;
        auto *draw = ImGui::GetForegroundDrawList();
        ImVec2 at{static_cast<float>(cursor.x), static_cast<float>(cursor.y)};
        // 成功时标记实际样点的稳定投影. 先还原显示留边, 再从输出像素换到本轮逻辑画布.
        if (point && probe->request)
        {
            const auto &display = probe->request->layouts.display;
            const auto &rect = display.rect;
            at.x = image.origin.x + image.size.x * static_cast<float>(
                (rect.x + probe->marker[0] * rect.extent.width) / display.outputExtent.width);
            at.y = image.origin.y + image.size.y * static_cast<float>(
                (rect.y + probe->marker[1] * rect.extent.height) / display.outputExtent.height);
        }
        const auto color = point ? IM_COL32(58, 233, 190, 255) : IM_COL32(255, 196, 81, 255);
        draw->PushClipRect({std::max(clip.x, image.origin.x), std::max(clip.y, image.origin.y)},
            {std::min(clip.z, image.origin.x + image.size.x), std::min(clip.w, image.origin.y + image.size.y)});
        draw->AddCircle(at, 8.f, color, 16, 2.f);
        draw->AddCircleFilled(at, 2.f, color);
        const char *text = error ? error->View().data() : !point ? "Checking point..." :
                           probe->ground ? "Ground" : "Surface";
        const ImVec2 start{std::max(clip.x, image.origin.x) + 6, std::max(clip.y, image.origin.y) + 6};
        const auto size = ImGui::CalcTextSize(text);
        draw->AddRectFilled(start, {start.x + size.x + 12, start.y + size.y + 8}, IM_COL32(13, 19, 27, 238), 4);
        draw->AddText({start.x + 6, start.y + 4}, color, text);
        draw->PopClipRect();
        if (!m_Locked)
        {
            return;
        }
        if (point && probe->request)
        {
            ConfirmModel(state, frame, PlaceModel{*m_Source, *point, probe->request->id});
        }
        else if (error)
        {
            m_Message = error->View();
            Start(Mode::Origin, m_Document);
        }
    }

    void AssetUse::Finish(const WorkspaceState &state, WorkspaceFrame &frame, const DirectoryView &assets)
    {
        frame.usingAsset |= Busy();
        // 手输且未指定编号时也可补选. 显式路径的读取资格独立于目录是否列出该文件.
        if (frame.import && frame.import->sourceScene.empty() && Editable(state))
        {
            const auto path = std::filesystem::path(std::u8string_view(
                reinterpret_cast<const char8_t *>(frame.import->path.data()), frame.import->path.size()));
            frame.import.reset();
            ConfirmModel(state, frame, PlaceModel{{path, Asset::CatalogKind::Model, {}}, {}, 0, false});
        }
        if (!Editable(state) || (m_Target && !m_Seen) || frame.file || frame.project || frame.windowClose ||
            frame.pickProject || frame.recentProject ||
            (m_Inspect && (!assets.Current() || !assets.Visible(*m_Source))) ||
            (m_Source && (!m_Model || m_Model->catalog) && state.assetBrowser->Missing(*m_Source)))
        {
            Cancel();
        }
        if (Dragging())
        {
            const auto current = RegisteredSource(*state.assets, *m_Source);
            if (!assets.Current() || !assets.Visible(*m_Source) || m_Epoch != assets.Epoch() ||
                state.escape || m_CancelledDrag || frame.selection ||
                m_DragSelection != state.selection || current.asset != m_Registration || current.request != m_Request ||
                (!ImGui::IsMouseDown(0) && !m_Released))
            {
                Cancel();
            }
            else if (m_Source->kind != Asset::CatalogKind::Model)
            {
                if (!m_Message.empty())
                {
                    ImGui::SetTooltip("%s", m_Message.c_str());
                    m_Message.clear();
                }
                if (m_Released)
                {
                    if (m_Drop)
                    {
                        Deliver(frame, *m_Source, *m_Drop);
                    }
                    else
                    {
                        Cancel();
                    }
                }
            }
        }
        if (m_Mode == Mode::Aim || m_Mode == Mode::Waiting ||
            (Dragging() && m_Source->kind == Asset::CatalogKind::Model))
        {
            Aim(state, frame);
        }

        // 使用同一弹层, 取消始终占第一行. 等待状态和列表只更新下面的区域.
        constexpr auto popup = "Project asset###Physara.AssetUse";
        if (m_Open)
        {
            ImGui::OpenPopup(popup);
            m_Open = false;
        }
        const auto area = ImGui::GetMainViewport()->WorkSize;
        const auto em = ImGui::GetFontSize();
        const auto height = m_Mode == Mode::Origin ? 13.f : 32.f;
        ImGui::SetNextWindowSize({std::min(area.x * .9f, em * 44), std::min(area.y * .85f, em * height)});
        const auto popupMode = [&] { return m_Mode == Mode::Choose || m_Mode == Mode::Scenes ||
                                            m_Mode == Mode::Origin; };
        if (ImGui::BeginPopupModal(popup, nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize))
        {
            if (!popupMode() || ImGui::Button("Cancel"))
            {
                Cancel();
            }
            else if (m_Mode == Mode::Choose)
            {
                DrawChooser(state, frame);
            }
            else if (m_Mode == Mode::Scenes)
            {
                DrawScenes(frame);
            }
            else
            {
                ImGui::TextWrapped("%s", m_Message.c_str());
                ImGui::TextWrapped("%s", PanelUi::Display(SourceText(m_Source->path)).c_str());
                if (ImGui::Button("Place at world origin"))
                {
                    ConfirmModel(state, frame, PlaceModel{*m_Source});
                }
            }
            m_Open = false;
            m_HasPopup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
            if (!popupMode())
            {
                ImGui::CloseCurrentPopup();
                m_HasPopup = false;
            }
            ImGui::EndPopup();
        }
    }
}
