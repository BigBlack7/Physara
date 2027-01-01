#include "AssetPanel.hpp"

/// @file
/// @brief 逐项查看模型候选, 不在查看时修改场景选择或持有源版本.

#include <algorithm>
#include <optional>
#include <span>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 复用有界的子窗口槽. 区分操作的候选号不参与跨帧窗口分配.
    static ImGuiID ReviewSlot(const char *name)
    {
        return ImHashStr(name, 0, ImGui::GetCurrentWindow()->ID);
    }

    // SourceAt 在所属版本内沿材质用途解析纹理, 图像和采样器. 缺槽时各指针均空, 借用限本次绘制.
    struct TextureSource
    {
        const Asset::ModelTexture *texture{};
        const Asset::ModelImage *image{};
        const Asset::ModelTextureSlot *slot{};
        const Asset::ModelSampler *sampler{};
    };

    static TextureSource SourceAt(const Asset::ModelRecord &model, const Asset::ModelMaterial *material,
                                  std::size_t index)
    {
        if (!material || !material->slots[index])
        {
            return {};
        }
        const auto &texture = model.textures[material->slots[index]->texture];
        return {&texture, &model.images[texture.image], &*material->slots[index], &model.samplers[texture.sampler]};
    }

    // 纹理编号相同也要逐项比较源采样. none 表示缺少用途, default 表示未指定采样器或过滤方式.
    static void ShowSourceSampling(TextureSource from, TextureSource to)
    {
        const auto field = [&](const char *name, auto read)
        {
            const auto value = [&](TextureSource source)
            {
                if (!source.slot)
                {
                    return std::string("none");
                }
                const std::optional<std::uint32_t> number = read(source);
                return number ? std::to_string(*number) : std::string("default");
            };
            const auto a = value(from);
            const auto b = value(to);
            if (a != b)
            {
                ImGui::Text("  Source %s: %s -> %s", name, a.c_str(), b.c_str());
            }
        };
        field("UV", [](TextureSource s) { return s.slot->texCoord; });
        field("sampler", [](TextureSource s) { return s.sampler->sourceIndex; });
        field("wrapS", [](TextureSource s) { return s.sampler->wrapS; });
        field("wrapT", [](TextureSource s) { return s.sampler->wrapT; });
        field("minFilter", [](TextureSource s) { return s.sampler->minFilter; });
        field("magFilter", [](TextureSource s) { return s.sampler->magFilter; });
        // 按各版解码结果展示实际值, 包括 KHR_texture_transform 覆盖过的 UV.
        if ((from.slot && from.slot->hasTransformExtension) || (to.slot && to.slot->hasTransformExtension))
        {
            const auto transform = [](const char *label, const Asset::ModelTextureSlot *slot)
            {
                if (slot)
                {
                    ImGui::Text("  %s offset %.6g %.6g / scale %.6g %.6g / rotation %.6g rad", label,
                            slot->offset[0], slot->offset[1], slot->scale[0], slot->scale[1], slot->rotationRadians);
                }
            };
            transform("Old", from.slot);
            transform("New", to.slot);
        }
    }

    // 这里只列实例明确写入的分量. 只覆盖 scale 时, UV 编号和环绕方式仍来自相应源槽.
    static void ShowSamplingOverride(const Scene::TextureOverride &over)
    {
        const auto field = [](const char *name, std::optional<std::uint32_t> value)
        {
            if (value)
            {
                ImGui::Text("  Fixed %s: %u", name, *value);
            }
        };
        field("UV", over.texCoord);
        field("wrapS", over.sampler.wrapS);
        field("wrapT", over.sampler.wrapT);
        field("minFilter", over.sampler.minFilter);
        field("magFilter", over.sampler.magFilter);
        if (over.offset)
        {
            ImGui::Text("  Fixed offset: %.6g %.6g", (*over.offset)[0], (*over.offset)[1]);
        }
        if (over.scale)
        {
            ImGui::Text("  Fixed scale: %.6g %.6g", (*over.scale)[0], (*over.scale)[1]);
        }
        if (over.rotationRadians)
        {
            ImGui::Text("  Fixed rotation: %.6g rad", *over.rotationRadians);
        }
    }

    // 两端各查自己的紧凑表. 原始纹理和图像编号只说明引用, 像素变化及实例的图像和采样覆盖另查.
    static void ShowTextures(const Asset::ModelRecord *old, const Asset::ModelMaterial *before,
                             const Asset::ModelRecord &next, const Asset::ModelMaterial *after,
                             const Scene::PrimitiveOverride *value, bool replacing, bool conflict)
    {
        const auto label = [](TextureSource source)
        {
            if (!source.texture)
            {
                return std::string("none");
            }
            return "texture " + std::to_string(source.texture->sourceIndex) +
                   " / image " + std::to_string(source.image->sourceIndex);
        };
        for (std::size_t i = 0; i < Scene::MaterialSlotCount; ++i)
        {
            const auto from = old ? SourceAt(*old, before, i) : TextureSource{};
            const auto to = SourceAt(next, after, i);
            const auto *over = value && value->textures[i] ? &*value->textures[i] : nullptr;
            if (!from.image && !to.image && !over)
            {
                continue;
            }
            const auto name = Scene::TextureName(static_cast<Asset::MaterialSlot>(i));
            ImGui::Text("%.*s: %s -> %s", static_cast<int>(name.size()), name.data(),
                        label(from).c_str(), label(to).c_str());
            if (from.image && to.image)
            {
                const bool changed = from.image->pixelFingerprint != to.image->pixelFingerprint ||
                    from.image->pixels.width != to.image->pixels.width ||
                    from.image->pixels.height != to.image->pixels.height;
                const bool rewired = from.texture->sourceIndex != to.texture->sourceIndex ||
                                     from.image->sourceIndex != to.image->sourceIndex;
                ImGui::Text("  Texture and image: %s / %s", rewired ? "Reference changed" : "Same indices",
                            changed ? "pixels changed" : "same pixels");
            }
            ShowSourceSampling(from, to);
            if (over && over->image)
            {
                const auto path = over->image->source.generic_u8string();
                ImGui::Text("  External image: %s",
                            PanelUi::Display(reinterpret_cast<const char *>(path.c_str())).c_str());
            }
            else
            {
                ImGui::TextUnformatted(from.image ? "  Image inherited" : "  No previous image");
            }
            if (over)
            {
                const bool sampling = over->texCoord || over->offset || over->scale || over->rotationRadians ||
                                      over->sampler != Scene::SamplerOverride{};
                ImGui::Text("  %s override: %s", sampling ? (over->image ? "Image and sampling" : "Sampling") :
                            "Image", replacing ? "removed on rebuild" : conflict ? "transfer unconfirmed" : "kept");
                ShowSamplingOverride(*over);
            }
        }
    }

    // 按两版网格的连续源槽并集分页. 传入旧网格时须同时提供所属模型, 稀疏覆盖只按旧槽号查询.
    // 候选独有节点传空旧模型, 空旧网格和空覆盖. 冲突时同号位置只作对照, 不能证明覆盖可转移.
    static void ShowSlots(std::span<const Scene::PrimitiveOverride> overrides, const Asset::ModelRecord *old,
                          const Asset::ModelMesh *mesh, const Asset::ModelRecord &next,
                          const Asset::ModelMesh *candidate, bool replacing, bool conflict, int &page, bool reset)
    {
        const auto *effect = !old ? "No previous overrides" : replacing ? "Remove overrides" :
                             conflict ? "Transfer unconfirmed" : "Keep overrides";
        const auto oldCount = mesh ? mesh->primitives.size() : 0;
        const auto newCount = candidate ? candidate->primitives.size() : 0;
        const auto count = std::max(oldCount, newCount);
        const auto meshId = [](const auto *m) { return m ? std::to_string(m->sourceIndex) : "none"; };
        ImGui::TextWrapped("Mesh %s -> %s / %zu -> %zu source slots. %s",
                           meshId(mesh).c_str(), meshId(candidate).c_str(), oldCount, newCount, effect);
        // 各 Primitive 的纹理用途数量不同, 不再按固定行高裁剪. 分页限制单帧访问量, 页内可逐行滚动.
        constexpr std::size_t PageSize = 8;
        const auto pages = static_cast<int>((count + PageSize - 1) / PageSize);
        if (reset)
        {
            page = 1;
        }
        if (pages > 1)
        {
            reset |= ImGui::SliderInt("Primitive page", &page, 1, pages, "%d", ImGuiSliderFlags_AlwaysClamp);
        }
        if (reset)
        {
            ImGui::SetNextWindowScroll({0, 0});
        }
        if (ImGui::BeginChild(ReviewSlot("Slots"), {0, ImGui::GetTextLineHeightWithSpacing() * 11},
                              ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
        {
            const auto start = std::size_t(page - 1) * PageSize;
            const auto end = std::min(count, start + PageSize);
            for (auto i = start; i < end; ++i)
            {
                if (i != start)
                {
                    ImGui::Separator();
                }
                const auto *slot = i < oldCount ? &mesh->primitives[i] : nullptr;
                const auto *other = i < newCount ? &candidate->primitives[i] : nullptr;
                const auto it = std::ranges::lower_bound(overrides, i, {}, &Scene::PrimitiveOverride::primitiveSlot);
                const auto *value = slot && it != overrides.end() && it->primitiveSlot == i ? &*it : nullptr;
                const auto *material = slot ? &old->materials[slot->material] : nullptr;
                const auto *after = other ? &next.materials[other->material] : nullptr;
                const auto id = [](const Asset::ModelMaterial *m)
                {
                    return !m ? std::string("missing") : m->sourceIndex ? std::to_string(*m->sourceIndex) : "default";
                };
                const auto *presence = !slot ? "candidate only" : !other ? "current only" :
                                       value ? "overridden" : "inherited";
                ImGui::Text("Primitive %zu / material %s -> %s / %s", i, id(material).c_str(), id(after).c_str(),
                            presence);
                if (value && value->material.baseColor)
                {
                    const auto &v = *value->material.baseColor;
                    ImGui::Text("Fixed base factor  %.6g %.6g %.6g %.6g", v[0], v[1], v[2], v[3]);
                }
                else if (slot)
                {
                    ImGui::TextUnformatted("Base color factor inherited");
                }
                if (material)
                {
                    const auto &color = material->baseColor;
                    ImGui::Text("Old base    %.6g %.6g %.6g %.6g", color[0], color[1], color[2], color[3]);
                }
                if (after)
                {
                    const auto &rgb = after->baseColor;
                    ImGui::Text("New base    %.6g %.6g %.6g %.6g", rgb[0], rgb[1], rgb[2], rgb[3]);
                }
                else
                {
                    ImGui::TextUnformatted("No candidate slot");
                }
                // 包围盒相同的网格仍可能移动了内部顶点, 几何提示以已解码的顶点和索引为准.
                ImGui::Text("Geometry %s", !slot ? "added" : !other ? "missing" :
                    slot->geometryFingerprint == other->geometryFingerprint ? "same" : "changed");
                const auto bounds = [](const char *label, const Asset::ModelPrimitive *p)
                {
                    if (p && p->bounds)
                    {
                        const auto &min = p->bounds->minimum;
                        const auto &max = p->bounds->maximum;
                        ImGui::Text("%s  (%.5g %.5g %.5g) to (%.5g %.5g %.5g)",
                            label, min[0], min[1], min[2], max[0], max[1], max[2]);
                    }
                    else
                    {
                        ImGui::Text("%s  unavailable", label);
                    }
                };
                bounds("Old bounds", slot);
                bounds("New bounds", other);
                ShowTextures(old, material, next, after, value, replacing, conflict);
            }
        }
        ImGui::EndChild();
    }

    // 外部输入表按路径排序. 主文件另有版本摘要. 列表显示实际增删和变化, 不加载磁盘数据.
    static void ShowFiles(const Asset::ModelRecord &old, const Asset::ModelRecord &next)
    {
        const auto &a = old.inputFiles;
        const auto &b = next.inputFiles;
        std::size_t i = 1;
        std::size_t j = 1;
        while (i < a.size() || j < b.size())
        {
            const auto *source = i < a.size() ? &a[i] : nullptr;
            const auto *target = j < b.size() ? &b[j] : nullptr;
            const char *change = "Changed";
            if (!target || (source && source->source < target->source))
            {
                ++i;
                change = "Removed";
            }
            else if (!source || target->source < source->source)
            {
                source = target;
                ++j;
                change = "Added";
            }
            else
            {
                ++i;
                ++j;
                if (source->fingerprint == target->fingerprint)
                {
                    continue;
                }
            }
            const auto path = source->source.generic_u8string();
            const std::string_view bytes(reinterpret_cast<const char *>(path.data()), path.size());
            ImGui::TextWrapped("%s: %s", change, PanelUi::Display(bytes).c_str());
        }
    }

    // 新节点按源编号定位, 网格和材质用候选的紧凑下标. 无网格的层级节点也有独立行.
    static void ShowNewNode(const Asset::ModelRecord &model, const Asset::ModelNode &node, int &page, bool reset)
    {
        ImGui::TextWrapped("Candidate only / node %u / %s", node.sourceIndex, PanelUi::Display(node.name).c_str());
        if (node.mesh)
        {
            ShowSlots({}, nullptr, nullptr, model, &model.meshes[*node.mesh], false, false, page, reset);
        }
        else
        {
            ImGui::TextUnformatted("No mesh on this node.");
        }
    }

    // 按当前组或删除闭包的旧句柄导航. 候选独有节点另列, 不增加退役数. 查看行不改变工作区选择.
    void AssetPanel::DrawImpact(const WorkspaceState &state, const ModelReview &review, bool replacing)
    {
        if (review.members.empty())
        {
            return;
        }
        // 窄栏也能并列核对来源值. 弹层沿用固定 ID, 计划换代后不能把旧弹层当作新计划的说明.
        const auto popup = ReviewSlot("##model-impact");
        const auto &context = *ImGui::GetCurrentContext();
        const int level = context.BeginPopupStack.Size;
        if (ImGui::IsPopupOpen(popup, ImGuiPopupFlags_None) &&
            context.OpenPopupStack[level].OpenParentId != ImGui::GetCurrentWindow()->IDStack.back())
        {
            ImGui::ClosePopupToLevel(level, true);
        }
        if (ImGui::Button("Review impact"))
        {
            ImGui::OpenPopup(popup);
            ImGui::SetNextWindowScroll({0, 0});
        }
        const float em = ImGui::GetFontSize();
        const auto extent = ImGui::GetMainViewport()->Size;
        ImGui::SetNextWindowSize({std::min(41.f * em, extent.x * .92f), std::min(34.f * em, extent.y * .88f)});
        if (!ImGui::BeginPopupEx(popup, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar |
                                      ImGuiWindowFlags_NoSavedSettings))
        {
            return;
        }
        if (ImGui::SmallButton("Close") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            ImGui::CloseCurrentPopup();
        }
        const auto &status = state.assetBrowser->Status();
        const auto conflict = status.phase == ModelChangePhase::Conflict;
        const bool changed = m_Reviewed != status.candidate;
        if (changed)
        {
            m_Reviewed = status.candidate;
            m_ShowNewNodes = false;
        }
        const auto &diff = *status.comparison;
        ImGui::SameLine();
        ImGui::Text("Scene %u / %zu instances / %zu members / %zu overrides",
                    diff.scene, diff.instances, review.members.size(), diff.overrides);
        const auto path = review.candidate.source.generic_u8string();
        ImGui::TextWrapped("%s", PanelUi::Display(reinterpret_cast<const char *>(path.c_str())).c_str());
        if (!diff.reason.View().empty())
        {
            ImGui::TextWrapped("%s", diff.reason.View().data());
        }
        if (replacing)
        {
            ImGui::TextWrapped("All current members retire. Member edits and %zu overrides will be lost.",
                               diff.overrides);
        }
        if (conflict || replacing)
        {
            ImGui::TextWrapped("Same-number slots below are only for inspection. No transfer is assumed.");
        }
        bool reset = changed;
        if (!review.candidateOnly.empty())
        {
            if (ImGui::SmallButton(m_ShowNewNodes ? "Show members" : "Show new nodes"))
            {
                m_ShowNewNodes = !m_ShowNewNodes;
                reset = true;
            }
            ImGui::SameLine();
            ImGui::Text("Candidate nodes without current members: %zu", review.candidateOnly.size());
        }
        const auto &next = review.candidate;
        const auto count = m_ShowNewNodes ? review.candidateOnly.size() : review.members.size();
        if (reset || m_Member >= count)
        {
            // 旧列表优先显示首个网格, 新列表从首个源节点开始. 行号只在当前列表和候选号内有效.
            m_Member = 0;
            if (!m_ShowNewNodes)
            {
                for (std::size_t i = 0; i < count; ++i)
                {
                    const auto entry = state.scene->Get(review.members[i]);
                    if (entry && entry->sourceNode && entry->sourceNode->mesh)
                    {
                        m_Member = i;
                        break;
                    }
                }
            }
            reset = true;
            ImGui::SetNextWindowScroll({0, 0});
        }
        const auto previousMember = m_Member;
        const auto list = ReviewSlot(m_ShowNewNodes ? "Candidate nodes" : "Members");
        if (ImGui::BeginChild(list, {0, ImGui::GetTextLineHeightWithSpacing() * 5},
                              ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
        {
            ImGuiListClipper members;
            members.Begin(static_cast<int>(count));
            while (members.Step())
            {
                for (int i = members.DisplayStart; i < members.DisplayEnd; ++i)
                {
                    const auto index = std::size_t(i);
                    ImGui::PushID(i);
                    if (ImGui::Selectable("View", index == m_Member, 0, {ImGui::CalcTextSize("View").x, 0}))
                    {
                        m_Member = index;
                    }
                    ImGui::PopID();
                    ImGui::SameLine();
                    if (m_ShowNewNodes)
                    {
                        const auto &node = next.nodes[review.candidateOnly[index]];
                        ImGui::Text("Node %u / %s", node.sourceIndex, PanelUi::Display(node.name).c_str());
                        continue;
                    }
                    const auto handle = review.members[index];
                    const auto entry = state.scene->Get(handle);
                    const auto &record = entry->record;
                    const auto active = state.view && state.view->DocumentRequests().cameraEntityId == record.id;
                    ImGui::Text("%s [%s] / %zu overrides%s%s", PanelUi::Display(record.properties.name).c_str(),
                        PanelUi::Display(record.id).c_str(), record.overrides.size(),
                        handle == state.selection ? " / selected" : "", active ? " / active camera" : "");
                }
            }
        }
        ImGui::EndChild();
        reset |= previousMember != m_Member;
        if (m_ShowNewNodes)
        {
            ShowNewNode(next, next.nodes[review.candidateOnly[m_Member]], m_SlotPage, reset);
        }
        else if (const auto entry = state.scene->Get(review.members[m_Member]))
        {
            const auto &record = entry->record;
            ImGui::TextWrapped("ID %s / parent %s", PanelUi::Display(record.id).c_str(),
                               record.parent ? PanelUi::Display(*record.parent).c_str() : "(root)");
            if (!entry->model || !Asset::SameModelSource(**entry->model, next))
            {
                // 额外后代会随重建一起退役, 其源编号不能用于查询本次候选的节点表.
                ImGui::TextWrapped("Attached descendant removed with the group.");
            }
            else
            {
                const auto &old = **entry->model;
                if (entry->sourceNode)
                {
                    const auto &node = *entry->sourceNode;
                    const auto it = std::ranges::find(next.nodes, node.sourceIndex, &Asset::ModelNode::sourceIndex);
                    const auto instance = PanelUi::Display(record.source->instanceEntityId);
                    ImGui::TextWrapped("Instance %s / node %u", instance.c_str(), node.sourceIndex);
                    if (it == next.nodes.end() || node.mesh.has_value() != it->mesh.has_value() ||
                        node.children != it->children || node.name != it->name)
                    {
                        ImGui::TextUnformatted("Node or hierarchy differs.");
                    }
                    // 以当前成员的源节点号查找候选. 同号节点可单独新增或移除网格, 两端各用自己的索引.
                    const auto *before = node.mesh ? &old.meshes[*node.mesh] : nullptr;
                    const auto *after = it != next.nodes.end() && it->mesh ? &next.meshes[*it->mesh] : nullptr;
                    if (before || after)
                    {
                        ShowSlots(record.overrides, &old, before, next, after, replacing, conflict, m_SlotPage, reset);
                    }
                }
                else
                {
                    ImGui::TextUnformatted("Instance root / preserve placement");
                }
                if (diff.dependencies)
                {
                    ShowFiles(old, next);
                }
            }
        }
        ImGui::EndPopup();
    }
}
