#include "ShadowInspection.hpp"

/// @file
/// @brief 从同次计划读取每个灯组的逻辑区域. 已接受普通颜色另有按实际查询紧排的物理层.

#include <algorithm>
#include <array>
#include <span>
#include <variant>

#include <imgui.h>

#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    using LightKind = Asset::ModelLightKind;
    using InspectionRow = LightInspection::Row;

    // 画布大小会改变稳定裁剪. 只有相机来源, 内容和请求都仍匹配的准备才可作为当前额度.
    static const LightInspection *CurrentPlan(const Scene::Scene &scene, const Renderer::View &view,
        const FrameStatistics &statistics, const std::optional<Renderer::ViewportRequest> &request,
        const WorkspaceFrame &frame)
    {
        const auto &sample = statistics.light;
        if (!sample || !request || request->view != view.Id() || sample->view != view.Id() ||
            sample->layoutRevision != request->requestRevision || sample->renderExtent != request->renderExtent ||
            sample->outputExtent != request->outputExtent || sample->preview != frame.preview.value_or(view.Preview()) ||
            sample->documentRevision != view.DocumentRevision() || sample->cameraRevision != view.CameraRevision() ||
            sample->plan.scene != scene.Id() || sample->plan.contentRevision != scene.Versions().renderContent ||
            sample->plan.requestRevision != view.ShadowRequestRevision() ||
            sample->sceneCameraRevision != scene.Versions().camera)
        {
            return nullptr;
        }
        const auto &source = view.DocumentRequests().cameraEntityId;
        // 空引用表示导航相机. 有引用却找不到实体时, 两个空句柄不能证明来源一致.
        const auto camera = source ? scene.Find(*source) : std::nullopt;
        return camera == sample->camera && (!source || camera) ? &*sample : nullptr;
    }

    // 缺席行可能只是刚滚入, 下一轮才有机会准备. 它与实际可见集之外的灯含义不同.
    static const InspectionRow *FindRow(const LightInspection *sample, Scene::EntityHandle light)
    {
        if (sample)
        {
            const auto rows = std::span(sample->rows).first(sample->count);
            const auto found = std::ranges::find(rows, light, &InspectionRow::light);
            if (found != rows.end())
            {
                return &*found;
            }
        }
        return nullptr;
    }

    // 总额按跨度计费, 但跨度内部释放的区域仍可用于下一组.
    static void DrawBudget(const Renderer::View &view, const LightInspection *sample)
    {
        if (!sample)
        {
            const auto reason = view.Settings().reason;
            ImGui::TextWrapped("Plan pending / %s", reason == Renderer::ViewSettingReason::None ?
                               "waiting for matching preparation" : ViewStatus(reason));
            return;
        }
        const auto &plan = sample->plan;
        ImGui::TextWrapped("Plan %llu / %s / %u requested, %u planned texels", plan.planRevision,
                           ShadowStatus(plan.reason), plan.requestedEdge, plan.effectiveEdge);
        if (plan.qualityReason != Renderer::ShadowPlanReason::Planned)
        {
            ImGui::TextWrapped("Resolution limited by %s", ShadowStatus(plan.qualityReason));
        }
        if (!std::holds_alternative<std::monostate>(view.RequestedShadowDiagnostic()))
        {
            ImGui::TextWrapped("Diagnostic: %s", ShadowStatus(plan.diagnosticReason));
        }
        ImGui::TextWrapped("%u regions / span %u of %u layers", plan.regions, plan.layerSpan, plan.layerLimit);
        constexpr double MiB = 1024. * 1024.;
        ImGui::TextWrapped("Logical %.4g of %.4g MiB (request %.4g MiB)", plan.logicalBytes / MiB,
                           plan.byteLimit / MiB, view.RequestedShadows().byteBudget / MiB);
        ImGui::TextWrapped("D32 / %llu logical bytes / round %llu", plan.logicalBytes, sample->sequence);
        ImGui::TextWrapped("Device: %u texels, %u layers / engine: %u layers",
                           sample->limits.maxEdge, sample->limits.maxLayers, Renderer::MaxShadowLayers);
        ImGui::TextWrapped("Effective byte limit %llu", plan.byteLimit);
    }

    // 需求由灯型和当前级数决定. 逻辑层号从 0 起, 以规划器给出的子视图辨认级联和点光面.
    static void DrawPlanRow(const Renderer::View &view, const LightInspection *sample, Scene::EntityHandle light,
                            LightKind kind, bool visible)
    {
        using enum Renderer::ShadowPlanReason;
        const auto settings = view.RequestedShadows();
        const auto need = kind == LightKind::Point ? 6u : kind == LightKind::Spot ? 1u : settings.directionalCascades;
        const auto *unit = kind == LightKind::Directional ? "cascades" : kind == LightKind::Spot ? "cone" : "faces";
        const auto *row = FindRow(sample, light);
        if (!visible || !settings.enabled || !row || !row->visible)
        {
            const auto *reason = !visible ? "Hidden" : !row ? "Awaiting matching preparation" :
                                 row->visible ? "In prepared View" : "Outside prepared View";
            ImGui::TextWrapped("%s%s / needs %u %s", reason, settings.enabled ? "" : " / Shadows off", need, unit);
            if (!row && view.Settings().reason != Renderer::ViewSettingReason::None)
            {
                ImGui::TextWrapped("%s", ViewStatus(view.Settings().reason));
            }
            return;
        }
        const auto &plan = sample->plan;
        if (row->reason == Budget)
        {
            const auto &budget = row->budget;
            if (budget.edge)
            {
                const auto device = sample->limits.maxLayers;
                const auto cap = std::min({device, Renderer::MaxShadowLayers, budget.byteLayers});
                ImGui::TextWrapped("Need %u %s, %u layers free at admission", need, unit, cap - budget.occupied);
                // 同一组可同时超过几个上限. 逐项列出实际约束, 不把设备层数归入字节不足.
                const auto required = budget.occupied + need;
                if (required > device)
                {
                    ImGui::TextWrapped("Device layer limit: %u", device);
                }
                if (required > Renderer::MaxShadowLayers)
                {
                    ImGui::TextWrapped("Engine layer limit: %u", Renderer::MaxShadowLayers);
                }
                if (required > budget.byteLayers)
                {
                    ImGui::TextWrapped("Byte budget: %u layers at %u texels", budget.byteLayers, budget.edge);
                }
                ImGui::TextWrapped("Tested %u texels / %u used / %llu byte limit",
                                   budget.edge, budget.occupied, plan.byteLimit);
            }
            else
            {
                ImGui::TextWrapped("Budget / needs %u %s", need, unit);
            }
            // 这是整轮规划完成后的空位数. 已用区域可不连续, 最高层号不能用来推算空位.
            if (plan.effectiveEdge)
            {
                ImGui::TextWrapped("Final: %u layers free at %u texels", plan.layerLimit - plan.regions,
                                   plan.effectiveEdge);
            }
            ImGui::TextWrapped("Whole group refused. Direct light remains eligible.");
        }
        else if (!row->count)
        {
            ImGui::TextWrapped("%s / needs %u %s", ShadowStatus(row->reason), need, unit);
        }
        else
        {
            constexpr std::array names{"C1", "C2", "C3", "C4", "Spot", "+X", "-X", "+Y", "-Y", "+Z", "-Z"};
            ImGui::TextWrapped("Planned %u/%u %s / %u texels", row->count, need, unit, plan.effectiveEdge);
            for (const auto &region : std::span(row->regions).first(row->count))
            {
                ImGui::TextWrapped("%s  logical %u / allocation %llu", names[std::size_t(region.subview)],
                                   region.layer, region.allocationGeneration);
            }
        }
        ImGui::TextWrapped("Plan %llu / round %llu", plan.planRevision, sample->sequence);
    }

    // 普通颜色只能证明查询绑定, 不能证明每个像素都受遮挡. 诊断不更新本记录.
    static void DrawLightReceipt(const Renderer::View &view, const FrameStatistics &statistics,
                                 Scene::EntityHandle light, const Scene::EntityView &entity)
    {
        const auto &last = statistics.acceptedLight;
        if (!last || last->source.scene != light.scene || last->source.view != view.Id())
        {
            ImGui::TextWrapped("Lit shadow use unconfirmed");
            return;
        }
        // 新建或恢复灯时 Scene 将 lightRevision 置为当次内容代. 旧表中没有当前句柄时,
        // 只有该灯在原票据时已存在才能确认无查询. 正向绑定仍可按完整句柄追溯到修改前的帧.
        // 改灯参数也会推进修订. 单凭较新的修订无法区分新灯和改过的灯, 缺少绑定时保留未确认.
        if (entity.lightRevision > last->source.contentRevision &&
            (!last->sampling || std::ranges::none_of(last->sampling->layers,
                [&](const auto &layer) { return layer.light == light; })))
        {
            ImGui::TextWrapped("Lit shadow use unconfirmed for this light");
            return;
        }
        const auto ticket = last->source.submission;
        ImGui::TextWrapped("Last lit / ticket %llu", ticket);
        bool bound = false;
        if (last->sampling)
        {
            const auto &map = *last->sampling;
            // 下标是普通受光查询行的物理层. 只按完整句柄找当时的组, 不以当前计划的逻辑地址反查.
            for (std::size_t i = 0; i < map.layers.size(); ++i)
            {
                if (map.layers[i].light == light)
                {
                    ImGui::TextWrapped("Physical %zu / %s / %u texels", i, ShadowFilterName(map.filter), map.edge);
                    bound = true;
                }
            }
        }
        if (!bound)
        {
            ImGui::TextWrapped("No shadow lookup for this light on that ticket");
        }
        if (entity.record.properties.light->type != LightKind::Directional)
        {
            ImGui::TextWrapped("Contact: main directional light only");
            return;
        }
        // 接触记录由 View 独立持有. 先配对普通颜色票据, 再检查追踪实际使用的主灯.
        const auto contact = view.LastRenderedContactShadows(light.scene);
        if (!contact || contact->submission != ticket)
        {
            ImGui::TextWrapped("Contact: unconfirmed for this ticket");
        }
        else if (const auto &work = contact->receipt.work)
        {
            if (work->selection.light == light)
            {
                ImGui::TextWrapped("Contact %s / up to %u steps / %u x %u / %llu logical B",
                    work->selection.quality == Renderer::ContactShadowQuality::High ? "High" : "Low",
                    work->stepLimit, work->extent.width, work->extent.height, work->LogicalBytes());
            }
            else
            {
                ImGui::TextWrapped("Contact belongs to another directional light");
            }
        }
        else
        {
            ImGui::TextWrapped("Contact neutral: %s", Renderer::DescribeContactShadowReason(contact->receipt.reason));
        }
    }

    // 对象页只登记自己的目标. Runtime 会在封存后核对选择, 并与 Render 页的同灯需求合并.
    void DrawSelectedLight(const Scene::Scene &scene, Scene::EntityHandle light, const Renderer::View &view,
                           const FrameStatistics &statistics, WorkspaceFrame &frame,
                           const std::optional<Renderer::ViewportRequest> &request)
    {
        frame.diagnostics.light = light;
        const auto entity = scene.Get(light);
        const auto &properties = entity->record.properties;
        const auto *sample = CurrentPlan(scene, view, statistics, request, frame);
        DrawPlanRow(view, sample, light, properties.light->type, properties.visible);
        DrawLightReceipt(view, statistics, light, *entity);
    }

    // 总额与灯行可能分别滚出可见区. 只保存本页句柄, 迭代结束后按同一场景快照读取名称和灯型.
    void DrawShadowInspection(const WorkspaceState &state, const std::optional<Renderer::ViewportRequest> &request,
                              WorkspaceFrame &frame, std::size_t &page)
    {
        PanelUi::Section("Shadow budget and lights");
        if (!state.statistics)
        {
            ImGui::TextWrapped("Light preparation unavailable");
            return;
        }
        const auto &scene = *state.scene;
        const auto &view = *state.view;
        const auto *sample = CurrentPlan(scene, view, *state.statistics, request, frame);
        {
            PanelUi::Report report("Plan", 4);
            frame.diagnostics.shadowBudget = report.Visible();
            if (report.Visible())
            {
                DrawBudget(view, sample);
            }
        }

        // 按文档顺序取一页. 删除末页时让出旧行, 下一轮回到仍存在的最后一页.
        constexpr auto pageSize = DiagnosticsDemand::LightsPerPage;
        std::array<Scene::EntityHandle, pageSize> lights{};
        std::size_t total = 0, count = 0;
        scene.VisitEntities([&](Scene::EntityHandle id, const Scene::EntityView &entity)
        {
            if (!entity.record.properties.light)
            {
                return;
            }
            if (total / pageSize == page)
            {
                lights[count++] = id;
            }
            ++total;
        });
        if (!total)
        {
            page = 0;
            ImGui::TextWrapped("No lights in this scene");
            return;
        }
        const auto lastPage = (total - 1) / pageSize;
        if (page > lastPage)
        {
            page = lastPage;
            return;
        }
        if (lastPage)
        {
            ImGui::Text("Page %zu / %zu", page + 1, lastPage + 1);
            ImGui::BeginDisabled(!state.allowActions || !page);
            const bool previous = ImGui::SmallButton("Previous");
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(!state.allowActions || page == lastPage);
            const bool next = ImGui::SmallButton("Next");
            ImGui::EndDisabled();
            if (previous || next)
            {
                page = previous ? page - 1 : page + 1;
            }
        }
        for (const auto id : std::span(lights).first(count))
        {
            const auto entity = scene.Get(id);
            const auto &record = entity->record;
            const auto &properties = record.properties;
            const auto kind = properties.light->type;
            const char *type = kind == LightKind::Directional ? "Directional" :
                               kind == LightKind::Point ? "Point" : "Spot";
            ImGui::PushID(static_cast<int>(id.index));
            ImGui::PushID(static_cast<int>(id.generation));
            ImGui::PushID(static_cast<int>(id.generation >> 32));
            ImGui::TextWrapped("%s / %s / %s", type, PanelUi::Display(properties.name).c_str(),
                               PanelUi::Display(record.id).c_str());
            {
                PanelUi::Report report("Layers", 3);
                // 展开时以弹层自身可见性判断. 部分露出的行也可请求, 全裁剪的预览不复制明细.
                if (report.Visible())
                {
                    auto &demand = frame.diagnostics;
                    demand.rows[demand.rowCount++] = id;
                    DrawPlanRow(view, sample, id, kind, properties.visible);
                    DrawLightReceipt(view, *state.statistics, id, *entity);
                }
            }
            ImGui::PopID();
            ImGui::PopID();
            ImGui::PopID();
        }
    }
}
