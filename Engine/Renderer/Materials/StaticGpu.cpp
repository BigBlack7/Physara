#include "StaticGpu.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <new>
#include <set>
#include <utility>
#include <variant>
#include <vector>

#include <Bloom/Bindings.hpp>
#include <DepthOfField/Bindings.hpp>
#include <EditorOverlay/Bindings.hpp>
#include <PickIcons/Bindings.hpp>
#include <PlacementSample/Bindings.hpp>
#include <StaticViewportPick/Data.hpp>
#include <ForwardSky/Bindings.hpp>
#include <GraphicsShaderBindings.hpp>
#include <HeightFog/Bindings.hpp>
#include <Taa/Bindings.hpp>
#include <ScreenSpace/Bindings.hpp>
#include <SelectionCoveragePrograms.hpp>
#include <Shader/Package.hpp>
#include <StaticForward/Bindings.hpp>

/// @file
/// @brief 为静态绘制准备设备驻留和程序表. Draw 按版本取行, 图按实际生产者确认上传.
/// 页持有物理容量, 每代存储独占其区间. 目录控制后续查找, 帧槽独立保活已经使用的代.

namespace Physara::Renderer::Detail
{
    static constexpr std::size_t FrameResidentBytes = 128 * 1024 * 1024;
    static constexpr std::size_t ResidentBytes = 256 * 1024 * 1024;
    static constexpr std::size_t FrameResidentEntries = 2048;
    static constexpr std::size_t ResidentEntries = 4096;

    void Reject(ViewSettingReason reason, std::string_view description)
    {
        throw ForwardFailure{reason, Core::BoundedText(description)};
    }

    /// @brief 保留超限发生位置和预算口径, 供待处理状态及诊断使用.
    static ForwardFailure CapacityFailure(ViewSettingReason reason, const char *resource,
                                          std::size_t requested, std::size_t retained, std::size_t limit) noexcept
    {
        char description[144];
        std::snprintf(description, sizeof(description), "%s: requested=%zu retained=%zu limit=%zu",
                      resource, requested, retained, limit);
        return {reason, Core::BoundedText(description)};
    }

    /// @brief 将本次申请和已占用量一起交给准备入口, 由调用方撤回失败候选的预留.
    [[noreturn]] static void RejectCapacity(ViewSettingReason reason, const char *resource,
                                           std::size_t requested, std::size_t retained, std::size_t limit)
    {
        throw CapacityFailure(reason, resource, requested, retained, limit);
    }

    Allocation::Allocation(std::shared_ptr<ResidencyCapacity> quota, std::size_t size, bool paged) noexcept
        : capacity(std::move(quota)), bytes(size), chargedBytes(paged ? 0 : size)
    {
        // 页内行仍占一个设备条目. bytes 用于各 View 的工作集, 物理字节只在创建整页时收取.
        capacity->bytes += chargedBytes;
        ++capacity->entries;
        capacity->peak.bytes = std::max(capacity->peak.bytes, capacity->bytes);
        capacity->peak.entries = std::max(capacity->peak.entries, capacity->entries);
    }

    Allocation::~Allocation()
    {
        capacity->bytes -= chargedBytes;
        --capacity->entries;
        if (retiring)
        {
            capacity->retiring.bytes -= chargedBytes;
            --capacity->retiring.entries;
        }
    }

    void Allocation::MarkRetiring() noexcept
    {
        assert(!retiring);
        retiring = true;
        capacity->retiring.bytes += chargedBytes;
        ++capacity->retiring.entries;
    }

    ResidentMaterialBinding::ResidentMaterialBinding(std::shared_ptr<ResidencyCapacity> quota,
                                                     RHI::BindingSetHandle handle) noexcept
        : capacity(std::move(quota)), binding(std::move(handle))
    {
        ++capacity->materialBindingEntries;
    }

    ResidentMaterialBinding::~ResidentMaterialBinding()
    {
        --capacity->materialBindingEntries;
    }

    bool Allocation::UsedSince(std::uint64_t preparation) const noexcept
    {
        return std::ranges::any_of(lastUse, [preparation](auto use) { return use >= preparation; });
    }

    bool PreparedModelAssets::Ready() const noexcept
    {
        return std::ranges::all_of(required, [](const Allocation *entry) { return entry->accepted; });
    }

    BufferPage::BufferPage(std::shared_ptr<ResidencyCapacity> quota, RHI::BufferHandle storage, GraphUsage use,
                           std::uint8_t layoutKey, std::uint64_t sequence)
        : capacity(std::move(quota)), buffer(std::move(storage)), usage(use), layout(layoutKey), ordinal(sequence),
          largestGap(static_cast<std::size_t>(buffer->GetDesc().byteSize))
    {
        capacity->bytes += buffer->GetDesc().byteSize;
        capacity->peak.bytes = std::max(capacity->peak.bytes, capacity->bytes);
    }

    BufferPage::~BufferPage()
    {
        assert(occupied.empty());
        capacity->bytes -= buffer->GetDesc().byteSize;
    }

    std::optional<RHI::BufferRange> BufferPage::Claim(const Allocation &owner, std::size_t size,
                                                      std::size_t alignment)
    {
        assert(size != 0 && alignment != 0);
        // 每个已占区间之间只检查一次. 已占和可用区间均受页的实际容量约束.
        if (size > largestGap)
        {
            return std::nullopt;
        }
        std::uint64_t start = 0;
        for (auto it = occupied.begin();;)
        {
            const auto end = it == occupied.end() ? buffer->GetDesc().byteSize : it->range.byteOffset;
            const auto padding = (alignment - start % alignment) % alignment;
            if (padding <= end - start && size <= end - start - padding)
            {
                const RHI::BufferRange range{start + padding, size};
                occupied.insert(it, Occupied{range, &owner});
                usedBytes += size;
                if (end - start == largestGap)
                {
                    // 原最大空洞切开后, 从剩余空洞重新确定上界. 稳态统计可直接读取该事实.
                    largestGap = 0;
                    std::uint64_t previousEnd = 0;
                    for (const auto &entry : occupied)
                    {
                        largestGap = std::max(largestGap, std::size_t(entry.range.byteOffset - previousEnd));
                        previousEnd = entry.range.byteOffset + entry.range.byteSize;
                    }
                    largestGap = std::max(largestGap, std::size_t(buffer->GetDesc().byteSize - previousEnd));
                }
                return range;
            }
            if (it == occupied.end())
            {
                return std::nullopt;
            }
            start = it->range.byteOffset + it->range.byteSize;
            ++it;
        }
    }

    void BufferPage::Release(RHI::BufferRange range) noexcept
    {
        const auto existing = std::ranges::lower_bound(occupied, range.byteOffset, {},
            [](const Occupied &entry) { return entry.range.byteOffset; });
        assert(existing != occupied.end() && existing->range == range);
        // 移除后只有前后两个邻居之间的空洞可能变大, 其余空洞沿用已有上界.
        const auto start = existing == occupied.begin() ? 0 : (existing - 1)->range.byteOffset +
                                                               (existing - 1)->range.byteSize;
        if (existing->retiring)
        {
            retiringBytes -= static_cast<std::size_t>(range.byteSize);
            capacity->retiringPageBytes -= static_cast<std::size_t>(range.byteSize);
        }
        const auto next = occupied.erase(existing);
        const auto end = next == occupied.end() ? buffer->GetDesc().byteSize : next->range.byteOffset;
        largestGap = std::max(largestGap, std::size_t(end - start));
        usedBytes -= static_cast<std::size_t>(range.byteSize);
    }

    void BufferPage::Retire(RHI::BufferRange range) noexcept
    {
        // 这里只改变占用的分类. 保留 occupied 记录, 直到最后一个持有该代的 owner 释放 PageSlice.
        const auto existing = std::ranges::lower_bound(occupied, range.byteOffset, {},
            [](const Occupied &entry) { return entry.range.byteOffset; });
        assert(existing != occupied.end() && existing->range == range && !existing->retiring);
        existing->retiring = true;
        retiringBytes += static_cast<std::size_t>(range.byteSize);
        capacity->retiringPageBytes += static_cast<std::size_t>(range.byteSize);
    }

    PageSlice::~PageSlice()
    {
        if (page)
        {
            page->Release(range);
        }
    }

    void PageSlice::Retire() noexcept
    {
        assert(page);
        page->Retire(range);
    }

    void GeometryRef::Retire() noexcept
    {
        MarkRetiring();
        vertices.Retire();
        indices.Retire();
    }

    ResidentTexture::ResidentTexture(std::shared_ptr<ResidencyCapacity> quota, std::size_t bytes, bool hdr)
        : Allocation(std::move(quota), bytes), environment(hdr)
    {
        (environment ? capacity->environmentBytes : capacity->textureBytes) += bytes;
    }

    ResidentTexture::~ResidentTexture()
    {
        (environment ? capacity->environmentBytes : capacity->textureBytes) -= bytes;
    }

    void UploadBatch::ReserveWrites(std::size_t byteCount, std::size_t count)
    {
        assert(!sealed);
        if (byteCount > ForwardUploadBudget - bytes)
        {
            RejectCapacity(ViewSettingReason::SceneUploadLimit, "Forward upload batch bytes",
                           byteCount, bytes, ForwardUploadBudget);
        }
        if (count > ForwardUploadItems - writes)
        {
            RejectCapacity(ViewSettingReason::SceneUploadLimit, "Forward upload batch writes",
                           count, writes, ForwardUploadItems);
        }
        bytes += byteCount;
        writes += count;
    }

    void UploadBatch::ReleaseWrites(std::size_t byteCount, std::size_t count) noexcept
    {
        assert(!sealed && byteCount <= bytes && count <= writes);
        bytes -= byteCount;
        writes -= count;
    }

    void UploadBatch::DiscardView(std::size_t index, std::uint64_t stamp,
                                  const std::array<std::uint64_t, ForwardViewCount> &retained) noexcept
    {
        assert(!sealed && stamp != 0 && retained[index] == 0);
        const auto used = [&](Allocation &revision)
        {
            if (revision.lastUse[index] == stamp)
            {
                // 撤回未封存的使用证明. 后续 View 可以重新准备失去生产者的未接受存储.
                revision.lastUse[index] = 0;
            }
            for (std::size_t view = 0; view < retained.size(); ++view)
            {
                if (retained[view] != 0 && revision.lastUse[view] == retained[view])
                {
                    return true;
                }
            }
            return false;
        };

        // 以已登记的载荷重算额度, 同时归还中途失败时尚未附着到任何写入的预留.
        bytes = writes = 0;
        std::erase_if(buffers, [&](const auto &upload)
        {
            const bool sharedConsumer = used(*upload.revision);
            if (upload.view ? retained[*upload.view] == 0 : !sharedConsumer)
            {
                return true;
            }
            bytes += upload.payload.size();
            ++writes;
            return false;
        });
        std::erase_if(textures, [&](const auto &upload)
        {
            if (!used(*upload.revision))
            {
                return true;
            }
            bytes += upload.revision->bytes;
            writes += upload.levels.size();
            return false;
        });
        std::erase_if(environmentTextures, [&](const auto &upload)
        {
            if (!used(*upload.revision))
            {
                return true;
            }
            const auto &desc = upload.revision->texture->GetDesc();
            bytes += upload.revision->bytes;
            writes += std::size_t(desc.mipLevels) * desc.arraySize;
            return false;
        });
        std::erase_if(coldTables, [&](const auto &page)
        {
            // 同页还有任一行要写时仍须定义整页. 先删各路无主的写入, 再决定是否归还这笔预留.
            if (std::ranges::find(buffers, page.get(), &BufferUpload::page) == buffers.end())
            {
                return true;
            }
            bytes += page->buffer->GetDesc().byteSize;
            ++writes;
            return false;
        });
    }

    void UploadBatch::Add(const std::shared_ptr<Allocation> &revision, const RHI::BufferHandle &buffer,
                          std::span<const std::byte> payload, GraphUploadSource source,
                          std::optional<std::size_t> view)
    {
        ReserveWrites(payload.size(), 1);
        try
        {
            buffers.push_back({revision, buffer, {payload.begin(), payload.end()}, source, 0, nullptr, view});
        }
        catch (...)
        {
            ReleaseWrites(payload.size(), 1);
            throw;
        }
    }

    void UploadBatch::Add(const std::shared_ptr<Allocation> &revision, const PageSlice &slice,
                          std::span<const std::byte> source)
    {
        assert(slice.range.byteSize == source.size());
        if (slice.page->usage == GraphUsage::ShaderRead && !slice.page->initialized &&
            std::ranges::find(coldTables, slice.page) == coldTables.end())
        {
            // 构图将所有使用的冷行合入一次完整页写入. 即使零填充也计入真实字节需求.
            ReserveWrites(slice.page->buffer->GetDesc().byteSize, 1);
            coldTables.push_back(slice.page);
        }
        ReserveWrites(source.size(), 1);
        buffers.push_back({revision, slice.page->buffer, {source.begin(), source.end()}, GraphUploadSource::ForwardStatic,
                           slice.range.byteOffset, slice.page.get()});
    }

    void UploadBatch::Clear() noexcept
    {
        buffers.clear();
        textures.clear();
        environmentTextures.clear();
        merged.clear();
        coldTables.clear();
        bytes = writes = 0;
        sealed = false;
    }

    /// @brief 包读取失败保留包角色及首个编译/反射诊断, 不交付半套 Shader.
    static Shader::RhiProgram LoadProgram(RHI::Device &device, Shader::ProductShader role,
        const std::filesystem::path &file, const Shader::ProductPackages &packages, std::string_view abi)
    {
        auto program = LoadProductProgram(device, role, file, packages, abi);
        if (const auto *error = std::get_if<ProductProgramFailure>(&program))
        {
            RejectProductProgram(Shader::FindProductProgram(role)->name, *error);
        }
        return std::get<Shader::RhiProgram>(std::move(program));
    }

    static constexpr std::array<std::string_view, 3> CoverageNames{
        "materialRows", "baseColorImage", "baseColorSampler"};
    static constexpr Shader::ExpectedActiveResources CoverageResources{Shader::Stage::Fragment, 2, CoverageNames};

    using Shader::ProductShader;

    static constexpr std::array<std::string_view, 3> ShadowQueryNames{"shadowView", "shadowImage", "shadowLayers"};

    /// @brief 按诊断或普通着色角色列出阴影查询的活动资源. 无对应配方时返回空组.
    /// 三种诊断都保留级联分支, 需主相机眼点及覆盖材质. 普通着色另需灯表和按灯行寻址的引用.
    static std::span<const Shader::ExpectedActiveResources> ShadowProgramResources(ProductShader role) noexcept
    {
        static constexpr std::array<std::string_view, 1> PreviewView{"perView"};
        static constexpr std::array preview{
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 0, PreviewView},
            CoverageResources,
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, ShadowQueryNames}};
        static constexpr std::array<std::string_view, 5> Direct{
            "lightRows", "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
        static constexpr std::array<std::string_view, 7> Physical{
            "lightRows", "dfgImage", "environmentSampler", "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
        static constexpr std::array<std::string_view, 9> Ibl{
            "lightRows", "dfgImage", "environmentSampler", "environment", "reflectionImage",
            "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
        static constexpr std::array lighting{
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Direct},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Physical},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Ibl}};
        switch (role)
        {
        case ProductShader::StaticCascadePreview:
        case ProductShader::StaticSpotShadowPreview:
        case ProductShader::StaticPointShadowPreview: return preview;
        case ProductShader::StaticForwardShadows: return std::span(&lighting[0], 1);
        case ProductShader::StaticForwardPhysicalShadows: return std::span(&lighting[1], 1);
        case ProductShader::StaticForwardIblShadows: return std::span(&lighting[2], 1);
        default: return {};
        }
    }

    static constexpr std::array<ProductShader, BaseForwardColorPrograms> LightingRoles{
        ProductShader::StaticForward, ProductShader::StaticForwardPhysical, ProductShader::StaticForwardIbl,
        ProductShader::StaticCascadePreview, ProductShader::StaticSpotShadowPreview, ProductShader::StaticPointShadowPreview,
        ProductShader::StaticForwardShadows, ProductShader::StaticForwardPhysicalShadows, ProductShader::StaticForwardIblShadows,
        ProductShader::StaticForwardPlus, ProductShader::StaticForwardPlusPhysical, ProductShader::StaticForwardPlusIbl,
        ProductShader::StaticForwardPlusShadows, ProductShader::StaticForwardPlusPhysicalShadows,
        ProductShader::StaticForwardPlusIblShadows};
    static_assert(std::size_t(LightingProgram::Froxel) == ForwardPerPassLayouts);
    static_assert(std::size_t(LightingProgram::FroxelIblShadows) + 1 == LightingRoles.size());

    /// @brief 共用 StaticForward ABI 的颜色角色. 每个活动资源名指向 schema 中的唯一绑定.
    static std::span<const Shader::ExpectedActiveResources> LightingResources(LightingProgram kind,
                                                                             bool sheen = false) noexcept
    {
        static constexpr std::array<std::string_view, 1> Legacy{"lightRows"};
        static constexpr std::array<std::string_view, 3> Physical{"lightRows", "dfgImage", "environmentSampler"};
        static constexpr std::array<std::string_view, 5> Ibl{
            "lightRows", "dfgImage", "environmentSampler", "environment", "reflectionImage"};
        static constexpr std::array groups{
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Legacy},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Physical},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Ibl}};
        if (sheen)
        {
            static constexpr std::array<std::string_view, 6> SheenIbl{
                "lightRows", "dfgImage", "environmentSampler", "environment", "reflectionImage",
                "sheenReflectionImage"};
            static constexpr std::array<std::string_view, 10> SheenIblShadows{
                "lightRows", "dfgImage", "environmentSampler", "environment", "reflectionImage",
                "sheenReflectionImage", "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
            static constexpr Shader::ExpectedActiveResources ibl{Shader::Stage::Fragment, 3, SheenIbl};
            static constexpr Shader::ExpectedActiveResources shadows{Shader::Stage::Fragment, 3, SheenIblShadows};
            switch (kind)
            {
            case LightingProgram::Legacy: return std::span(&groups[1], 1);
            case LightingProgram::LegacyShadows: return ShadowProgramResources(ProductShader::StaticForwardPhysicalShadows);
            case LightingProgram::Ibl: return std::span(&ibl, 1);
            case LightingProgram::IblShadows: return std::span(&shadows, 1);
            default: break;
            }
        }
        const auto index = std::size_t(kind);
        const auto shadows = ShadowProgramResources(LightingRoles[index]);
        return shadows.empty() ? std::span(&groups[index], 1) : shadows;
    }

    /// @brief 从 PerPass 生成布局筛选此次角色实际使用的资源. 诊断只消费查询表与深度.
    static bool UsesLightingBinding(LightingProgram kind, bool sheen, bool refraction, bool volume,
                                    const RHI::BindingLayoutItem &item) noexcept
    {
        using Type = RHI::ResourceType;
        const auto slot = item.slot;
        if (slot == VolumeOpaqueDepthSlot && item.type == Type::Texture_SRV)
        {
            return volume;
        }
        if (slot == RefractionBackgroundSlot && (item.type == Type::Texture_SRV || item.type == Type::Sampler))
        {
            return refraction;
        }
        const bool shadow = (item.type == Type::ConstantBuffer && slot == ShadowConstantsSlot) ||
            (item.type == Type::Texture_SRV && slot == ShadowImageSlot) ||
            (item.type == Type::StructuredBuffer_SRV && slot == ShadowLayersSlot);
        if (IsShadowPreview(kind))
        {
            return shadow;
        }
        if (kind >= LightingProgram::LegacyShadows)
        {
            if (shadow || (item.type == Type::StructuredBuffer_SRV && slot == ShadowReferencesSlot))
            {
                return true;
            }
            kind = static_cast<LightingProgram>(std::size_t(kind) - std::size_t(LightingProgram::LegacyShadows));
        }
        const bool lights = item.type == Type::StructuredBuffer_SRV && slot == 0;
        const bool dfg = item.type == Type::Texture_SRV && slot == DfgSlot;
        switch (kind)
        {
        case LightingProgram::Legacy: return lights || (sheen && (item.type == Type::Sampler || dfg));
        case LightingProgram::Physical: return lights || item.type == Type::Sampler || dfg;
        case LightingProgram::Ibl:
            return lights || item.type == Type::Sampler || dfg || (item.type == Type::ConstantBuffer && slot == 0) ||
                (item.type == Type::Texture_SRV && (slot == ReflectionSlot || (sheen && slot == SheenReflectionSlot)));
        default: return false;
        }
    }

    bool IsDepthRole(ProductShader role) noexcept
    {
        return role == ProductShader::StaticDepth || role == ProductShader::StaticShadowDepth;
    }

    /// @brief 将颜色角色映射到独立的程序槽. 即使两个扩展角色共用照明布局, 其程序仍各自换代.
    static std::size_t LightingIndex(ProductShader role) noexcept
    {
        constexpr auto endIridescence = UnmarkedColorPrograms - Shader::RefractionProgramCount;
        if (Shader::IsTaaMarker(role))
        {
            return UnmarkedColorPrograms + std::size_t(role) - std::size_t(Shader::FirstTaaMarker);
        }
        if (Shader::IsRefractionProgram(role))
        {
            return endIridescence + Shader::RefractionProgramIndex(role);
        }
        if (Shader::IsIridescenceProgram(role))
        {
            return endIridescence - Shader::IridescenceProgramCount + Shader::IridescenceProgramIndex(role);
        }
        if (Shader::IsAnisotropyProgram(role))
        {
            return endIridescence - Shader::IridescenceProgramCount - Shader::AnisotropyProgramCount +
                Shader::AnisotropyProgramIndex(role);
        }
        if (Shader::IsSheenProgram(role))
        {
            return BaseForwardColorPrograms + Shader::IorSpecularProgramCount + Shader::ClearcoatProgramCount +
                Shader::SheenProgramIndex(role);
        }
        if (Shader::IsClearcoatProgram(role))
        {
            return BaseForwardColorPrograms + Shader::IorSpecularProgramCount + Shader::ClearcoatProgramIndex(role);
        }
        if (Shader::IsIorSpecularProgram(role))
        {
            return BaseForwardColorPrograms + Shader::IorSpecularProgramIndex(role);
        }
        const auto found = std::ranges::find(LightingRoles, role);
        assert(found != LightingRoles.end());
        return static_cast<std::size_t>(found - LightingRoles.begin());
    }

    /// @brief 扩展颜色按同一受光顺序排列, 跳过仅用于诊断的三项.
    static LightingProgram LightingKind(ProductShader role) noexcept
    {
        if (Shader::IsRefractionProgram(role))
        {
            constexpr std::array order{LightingProgram::Physical, LightingProgram::Ibl,
                LightingProgram::PhysicalShadows, LightingProgram::IblShadows};
            return order[Shader::RefractionProgramIndex(role) % order.size()];
        }
        if (Shader::IsIridescenceProgram(role))
        {
            const auto index = Shader::IridescenceProgramIndex(role) % Shader::ClearcoatProgramCount;
            return static_cast<LightingProgram>(index < 3 ? index : index + 3);
        }
        if (Shader::IsAnisotropyProgram(role))
        {
            const auto index = Shader::AnisotropyProgramIndex(role);
            return static_cast<LightingProgram>(index < 3 ? index : index + 3);
        }
        if (Shader::IsSheenProgram(role))
        {
            const auto index = Shader::SheenProgramIndex(role) % Shader::ClearcoatProgramCount;
            return static_cast<LightingProgram>(index < 3 ? index : index + 3);
        }
        if (Shader::IsIorSpecularProgram(role) || Shader::IsClearcoatProgram(role))
        {
            const auto index = Shader::IsClearcoatProgram(role) ?
                Shader::ClearcoatProgramIndex(role) : Shader::IorSpecularProgramIndex(role);
            return static_cast<LightingProgram>(index < 3 ? index : index + 3);
        }
        return static_cast<LightingProgram>(LightingIndex(role));
    }

    bool IsFroxelProgram(ProductShader role) noexcept
    {
        if (Shader::IsIorSpecularProgram(role) || Shader::IsClearcoatProgram(role) ||
            Shader::IsSheenProgram(role) || Shader::IsAnisotropyProgram(role) || Shader::IsIridescenceProgram(role))
        {
            return UsesFroxels(LightingKind(role));
        }
        const auto froxelRoles = std::span(LightingRoles).subspan(ForwardPerPassLayouts);
        return std::ranges::find(froxelRoles, role) != froxelRoles.end();
    }

    /// @brief 每种折射配方在基础灯输入外读取同一背景及 sampler. 反射同时用于环境入射退路.
    static std::span<const Shader::ExpectedActiveResources> RefractionProgramResources(ProductShader role) noexcept
    {
        static constexpr std::array<std::string_view, 5> Physical{
            "lightRows", "dfgImage", "environmentSampler", "refractionBackground", "refractionSampler"};
        static constexpr std::array<std::string_view, 7> Ibl{
            "lightRows", "dfgImage", "environmentSampler", "refractionBackground", "refractionSampler",
            "environment", "reflectionImage"};
        static constexpr std::array<std::string_view, 9> PhysicalShadows{
            "lightRows", "dfgImage", "environmentSampler", "refractionBackground", "refractionSampler",
            "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
        static constexpr std::array<std::string_view, 11> IblShadows{
            "lightRows", "dfgImage", "environmentSampler", "refractionBackground", "refractionSampler",
            "environment", "reflectionImage", "shadowView", "shadowImage", "shadowLayers", "shadowReferences"};
        constexpr auto withDepth = []<std::size_t N>(const std::array<std::string_view, N> &names)
        {
            std::array<std::string_view, N + 1> result{};
            std::ranges::copy(names, result.begin());
            result.back() = "volumeOpaqueDepth";
            return result;
        };
        static constexpr auto VolumePhysical = withDepth(Physical);
        static constexpr auto VolumeIbl = withDepth(Ibl);
        static constexpr auto VolumePhysicalShadows = withDepth(PhysicalShadows);
        static constexpr auto VolumeIblShadows = withDepth(IblShadows);
        static constexpr std::array resources{
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Physical},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, Ibl},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, PhysicalShadows},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, IblShadows},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, VolumePhysical},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, VolumeIbl},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, VolumePhysicalShadows},
            Shader::ExpectedActiveResources{Shader::Stage::Fragment, 3, VolumeIblShadows}};
        return std::span(&resources[Shader::RefractionProgramIndex(role)], 1);
    }

    std::span<const Shader::ExpectedActiveResources> OpaqueProgramResources(ProductShader role) noexcept
    {
        if (IsDeferredLighting(role))
        {
            return LightingResources(FullListProgram(DeferredLightingKind(role)));
        }
        if (role == ProductShader::StaticSurfaceAux || IsScreenGeometry(role))
        {
            static constexpr std::array<std::string_view, 7> names{
                "materialRows", "baseColorImage", "baseColorSampler", "metallicRoughnessImage",
                "metallicRoughnessSampler", "normalImage", "normalSampler"};
            static constexpr std::array<std::string_view, 9> anisotropic{
                "materialRows", "baseColorImage", "baseColorSampler", "metallicRoughnessImage",
                "metallicRoughnessSampler", "normalImage", "normalSampler", "anisotropyImage", "anisotropySampler"};
            static constexpr Shader::ExpectedActiveResources resources{Shader::Stage::Fragment, 2, names};
            static constexpr Shader::ExpectedActiveResources withDirection{Shader::Stage::Fragment, 2, anisotropic};
            return std::span(UsesSurfaceAnisotropy(role) ? &withDirection : &resources, 1);
        }
        if (role == ProductShader::StaticCoreGBuffer)
        {
            return {}; // 与基本颜色共用完整 PerMaterial, 核心写入没有 PerPass 灯表.
        }
        if (IsDepthRole(role) || role == ProductShader::StaticSelectionMask || role == ProductShader::StaticViewportPick)
        {
            return std::span(&CoverageResources, 1);
        }
        if (Shader::IsRefractionProgram(role))
        {
            return RefractionProgramResources(role);
        }
        return LightingResources(FullListProgram(LightingKind(role)), Shader::IsSheenProgram(role));
    }

    ForwardPrograms::ForwardPrograms(RHI::Device &device)
    {
        auto sceneLayout = StaticAbi::MakeBindingLayouts();
        // 全灯颜色及所有深度角色共用只含 perView (b0) 的布局. Froxel 颜色布局按需求另行准备.
        std::erase_if(sceneLayout.front().bindings, [](const auto &item)
        {
            return item.type != RHI::ResourceType::ConstantBuffer || item.slot != 0;
        });
        // 几何的 set 1 仍只有对象和实例行, 屏幕重建所用的片元资源另取布局.
        std::erase_if(sceneLayout[1].bindings, [](const auto &item)
        {
            return item.type != RHI::ResourceType::StructuredBuffer_SRV;
        });
        sceneLayout[1].visibility = RHI::ShaderType::Vertex;
        for (std::size_t i = 0; i < layouts.size(); ++i)
        {
            layouts[i] = device.CreateBindingLayout(sceneLayout[i]);
            if (!layouts[i])
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create Forward scene binding layout");
            }
        }
    }

    /// @brief 按实际 PerPass 灯, 环境与阴影组合取得同设备可共享的布局.
    static RHI::BindingLayout *PrepareLightLayout(ForwardDevice &owner, LightingProgram kind, bool sheen = false,
                                                  bool refraction = false, bool volume = false, bool ao = false,
                                                  bool contact = false, bool reflection = false)
    {
        const auto fullList = FullListProgram(kind);
        auto &layouts = reflection ? owner.reflectionLightLayouts[std::size_t(contact) * 2 + std::size_t(ao)] :
            contact ? owner.contactLightLayouts[std::size_t(ao)] :
            ao ? owner.aoLightLayouts : owner.lightLayouts;
        auto &layout = refraction ? owner.refractionLightLayouts[RefractionLayoutIndex(fullList, volume)] :
                                   layouts[LightLayoutIndex(fullList, sheen)];
        if (!layout)
        {
            // 同一 schema 给出 set 3 的所有槽. 每个角色保留自己预期的活动绑定和布局.
            auto layoutsForProgram = StaticAbi::MakeBindingLayouts();
            auto &desc = layoutsForProgram.back();
            std::erase_if(desc.bindings, [fullList, sheen, refraction, volume, ao, contact, reflection](const auto &item)
            {
                if (item.type == RHI::ResourceType::Texture_SRV && item.slot == StaticAbi::ScreenReflectionSlot)
                {
                    return !reflection;
                }
                if (item.type == RHI::ResourceType::Texture_SRV && item.slot == ScreenAoSlot)
                {
                    return !ao;
                }
                if (item.type == RHI::ResourceType::Texture_SRV && item.slot == ScreenContactSlot)
                {
                    return !contact;
                }
                return !UsesLightingBinding(fullList, sheen, refraction, volume, item);
            });
            layout = owner.device.CreateBindingLayout(desc);
            if (!layout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create Forward lighting layout");
            }
        }
        return layout.Get();
    }

    /// @brief 几何和屏幕光照使用相同的 PerView 灯数, 曝光和四块网格数据.
    static RHI::BindingLayout *PrepareFroxelViewLayout(ForwardDevice &owner)
    {
        if (!owner.froxelViewLayout)
        {
            owner.froxelViewLayout = owner.device.CreateBindingLayout(StaticAbi::MakeBindingLayouts().front());
            if (!owner.froxelViewLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot prepare Froxel PerView layout");
            }
        }
        return owner.froxelViewLayout.Get();
    }

    RHI::BindingLayoutVector ForwardPrograms::GeometryBindings(ForwardDevice &owner, ProductShader role) const
    {
        const bool ao = Shader::IsAmbientOcclusionColor(role);
        const bool contact = Shader::IsContactShadowColor(role);
        const bool reflection = Shader::IsReflectionColor(role);
        role = Shader::BaseOpaqueColor(role);
        RHI::BindingLayoutVector bindings;
        const bool color = !IsDepthRole(role) && role != ProductShader::StaticSelectionMask &&
                           role != ProductShader::StaticViewportPick &&
                           SurfaceAttachments(role).empty() && !IsScreenGeometry(role);
        const auto lighting = color ? LightingKind(role) : LightingProgram::Legacy;
        bindings.push_back(UsesFroxels(lighting) ? PrepareFroxelViewLayout(owner) : layouts.front().Get());
        for (const auto &layout : std::span(layouts).subspan(1))
        {
            bindings.push_back(layout);
        }
        if (color)
        {
            bindings.push_back(PrepareLightLayout(owner, lighting, Shader::IsSheenProgram(role),
                                                  Shader::IsRefractionProgram(role), Shader::IsVolumeProgram(role), ao, contact, reflection));
        }
        return bindings;
    }

    void ForwardPrograms::CheckLightingBindings(ForwardDevice &owner, ProductShader role,
                                                const Shader::RhiProgram &program) const
    {
        const auto bindings = role == ProductShader::EditorOverlay ? OverlayBindings(owner.device) :
            role == ProductShader::PickIcons ? PickIconsBindings(owner.device) :
            role == ProductShader::PlacementSample ? PlacementBindings(owner.device) :
            IsDeferredLighting(role) ? DeferredBindings(owner, role) : GeometryBindings(owner, role);
        if (const auto failure = RHI::CheckGraphicsShaderBindings(owner.device, *program.vertex, *program.fragment,
                                                                  bindings))
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, *failure);
        }
    }

    RHI::BindingLayoutVector ForwardPrograms::OverlayBindings(RHI::Device &device) const
    {
        if (!editorOverlayLayout)
        {
            editorOverlayLayout = device.CreateBindingLayout(Shader::Generated::EditorOverlay::MakeBindingLayouts().front());
            if (!editorOverlayLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create editor overlay binding layout");
            }
        }
        RHI::BindingLayoutVector bindings;
        bindings.push_back(editorOverlayLayout);
        return bindings;
    }

    /// @brief 借用当前配置的几何颜色包路径, 供装载和诊断重画的覆盖配对共用.
    static const std::filesystem::path &LightingPackage(const ForwardPackagePaths &paths, ProductShader role)
        noexcept
    {
        const auto kind = LightingKind(role);
        const auto lightIndex = std::size_t(kind);
        const std::array<const std::filesystem::path *, ForwardPerPassLayouts> inputs{
            &paths.color, &paths.physical, &paths.ibl, &paths.cascadePreview, &paths.spotShadowPreview,
            &paths.pointShadowPreview, &paths.colorShadows, &paths.physicalShadows, &paths.iblShadows};
        const auto *path = UsesFroxels(kind) ? &paths.froxelColors[lightIndex - ForwardPerPassLayouts] : inputs[lightIndex];
        if (Shader::IsIorSpecularProgram(role))
        {
            path = &paths.iorSpecularColors[Shader::IorSpecularProgramIndex(role)];
        }
        else if (Shader::IsClearcoatProgram(role))
        {
            path = &paths.clearcoatColors[Shader::ClearcoatProgramIndex(role)];
        }
        else if (Shader::IsSheenProgram(role))
        {
            path = &paths.sheenColors[Shader::SheenProgramIndex(role)];
        }
        else if (Shader::IsAnisotropyProgram(role))
        {
            path = &paths.anisotropyColors[Shader::AnisotropyProgramIndex(role)];
        }
        else if (Shader::IsIridescenceProgram(role))
        {
            path = &paths.iridescenceColors[Shader::IridescenceProgramIndex(role)];
        }
        else if (Shader::IsRefractionProgram(role))
        {
            path = &paths.refractionColors[Shader::RefractionProgramIndex(role)];
        }
        return *path;
    }

    /// @brief 从主深度包所在配置目录定位屏幕 Pass, 派生颜色及 TAA 标记包.
    static std::filesystem::path ScreenPackage(const ForwardPackagePaths &paths, ProductShader role)
    {
        return paths.depth.parent_path() / (std::string(Shader::FindProductProgram(role)->name) + ".pshader");
    }

    void ForwardPrograms::PrepareLighting(ForwardDevice &owner, ProductShader role,
                                          const Shader::ProductPackages &packages)
    {
        const bool screenColor = Shader::IsScreenColor(role);
        auto &shaders = screenColor ? screenColors[Shader::ScreenColorIndex(role)] : colors[LightingIndex(role)];
        if (!shaders.vertex)
        {
            const auto &paths = owner.packagePaths;
            const auto path = screenColor || Shader::IsTaaMarker(role)
                ? ScreenPackage(paths, role) : LightingPackage(paths, role);
            shaders = LoadProgram(owner.device, role, path, packages, StaticAbi::AbiHash);
        }
    }

    void ForwardPrograms::PrepareSky(RHI::Device &device, const ForwardPackagePaths &paths,
                                     const Shader::ProductPackages &packages)
    {
        if (skyPipeline)
        {
            return;
        }
        namespace SkyAbi = Shader::Generated::ForwardSky;
        auto program = LoadProgram(device, ProductShader::ForwardSky, paths.sky, packages, SkyAbi::AbiHash);
        auto layout = skyLayout ? skyLayout : device.CreateBindingLayout(SkyAbi::MakeBindingLayouts().front());
        if (!layout)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create Forward sky layout");
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(program.vertex.Get()).SetFragmentShader(program.fragment.Get())
            .AddBindingLayout(layout.Get());
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        // 工作色的目的 alpha 保存几何覆盖. 背景取天空, 已覆盖处取原工作色, RGB 写掩码保留覆盖位.
        desc.renderState.blendState.targets[0].SetBlendEnable(true)
            .SetSrcBlend(RHI::BlendFactor::InvDstAlpha).SetDestBlend(RHI::BlendFactor::DstAlpha)
            .SetColorWriteMask(RHI::ColorMask::Red | RHI::ColorMask::Green | RHI::ColorMask::Blue);
        auto pipeline = device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(WorkingFormat));
        if (!pipeline)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot link Forward sky pipeline");
        }
        skyLayout = std::move(layout);
        skyPipeline = std::move(pipeline);
        skyContent = std::move(program.contentHash);
    }

    VertexLayout StaticVertexLayout(std::uint8_t attributes) noexcept
    {
        // position/normal/color 固定, 未使用 UV 和 tangent 共享已有字段的输入地址, 不增加存储.
        VertexLayout layout{{0, 12, 24, 0, 0, 24, 24}, 40};
        for (std::uint32_t i = 0; i < 3; ++i)
        {
            if ((attributes & (1u << i)) != 0)
            {
                layout.offsets[3 + i] = layout.stride;
                layout.stride += i == 2 ? 16 : 8;
            }
        }
        // 同 UV 的两层各自做仿射取向, 顶点输入可借用同一未变换切线.
        layout.offsets[6] = layout.offsets[5];
        if ((attributes & VertexCoatTangent) != 0)
        {
            layout.offsets[6] = layout.stride;
            layout.stride += 16;
        }
        return layout;
    }

    ShaderPipelineRequest GeometryRequest(std::uint8_t layout, bool mirrored, bool doubleSided, SurfacePhase phase,
                                          LightingProgram kind, MaterialColorProfile color) noexcept
    {
        assert(layout < GeometryLayoutCount);
        auto role = LightingRoles[std::size_t(kind)];
        if (phase == SurfacePhase::Depth)
        {
            role = ProductShader::StaticDepth;
        }
        else if (phase == SurfacePhase::ShadowDepth)
        {
            role = ProductShader::StaticShadowDepth;
        }
        else if (color == MaterialColorProfile::Refractive || color == MaterialColorProfile::Volume)
        {
            const auto index = RefractionLayoutIndex(kind, color == MaterialColorProfile::Volume);
            assert(phase == SurfacePhase::Combined && index < Shader::RefractionProgramCount);
            role = static_cast<ProductShader>(std::size_t(ProductShader::StaticForwardRefractivePhysical) + index);
        }
        else if (color != MaterialColorProfile::Core)
        {
            assert(!IsShadowPreview(kind));
            const auto index = std::size_t(kind);
            auto first = ProductShader::StaticForwardIorSpecular;
            switch (color)
            {
            case MaterialColorProfile::Clearcoat: first = ProductShader::StaticForwardClearcoat; break;
            case MaterialColorProfile::Sheen: first = ProductShader::StaticForwardSheen; break;
            case MaterialColorProfile::SheenClearcoat: first = ProductShader::StaticForwardSheenClearcoat; break;
            case MaterialColorProfile::Anisotropy: first = ProductShader::StaticForwardAnisotropy; break;
            case MaterialColorProfile::Iridescence: first = ProductShader::StaticForwardIridescence; break;
            case MaterialColorProfile::IridescenceClearcoat:
                first = ProductShader::StaticForwardIridescenceClearcoat;
                break;
            default: break;
            }
            role = static_cast<ProductShader>(std::size_t(first) + (index < 3 ? index : index - 3));
        }
        const auto raster = ((doubleSided ? 2u : 0u) + (mirrored ? 1u : 0u)) * GeometryLayoutCount;
        return {role, std::size_t(phase) * GeometryPhaseSlots + raster + layout};
    }

    /// @brief 将程序角色和固定状态映射到本代 Pipeline 表. 深度与首个颜色角色使用不同阶段的槽.
    /// @pre key 已按角色选定合法变体. 天空单独持有 Pipeline, 不参与此处寻址.
    static std::size_t PipelineSlot(ShaderPipelineRequest key) noexcept
    {
        if (Shader::IsScreenColor(key.role))
        {
            assert(IsDeferredLighting(key.role) ? key.variant == 0 :
                key.variant >= ReadOnlyCompactVariant && key.variant < ReadOnlyCompactVariant + GeometryPhaseSlots);
            return ScreenColorPipelineBase +
                Shader::ScreenColorIndex(key.role) * GeometryPhaseSlots + key.variant % GeometryPhaseSlots;
        }
        if (IsDeferredLighting(key.role))
        {
            assert(key.variant == 0);
            return DeferredPipelineBase + DeferredLightingIndex(key.role);
        }
        if (IsSurfacePreview(key.role))
        {
            assert(key.variant == 0);
            return SurfacePreviewPipelineBase + SurfacePreviewIndex(key.role);
        }
        if (IsScreenImage(key.role))
        {
            assert(key.variant == 0);
            return ScreenImagePipelineBase + ScreenImageIndex(key.role);
        }
        if (IsScreenGeometry(key.role))
        {
            if (key.role == ProductShader::StaticForwardSurface && key.variant >= ReadOnlyCompactVariant)
            {
                return ReadOnlyCompactPipelineBase + (key.variant - ReadOnlyCompactVariant);
            }
            return ScreenGeometryPipelineBase + ScreenGeometryIndex(key.role) * GeometryPhaseSlots + key.variant;
        }
        if (key.role == ProductShader::StaticCoreGBuffer)
        {
            return CorePipelineBase + key.variant;
        }
        if (key.role == ProductShader::StaticSurfaceAux)
        {
            return SurfaceAuxPipelineBase + key.variant;
        }
        if (key.role == ProductShader::StaticSelectionMask)
        {
            return SelectionPipelineBase + key.variant;
        }
        if (key.role == ProductShader::EditorOverlay)
        {
            return OverlayPipelineSlot;
        }
        if (key.role == ProductShader::StaticViewportPick)
        {
            return PickPipelineBase + key.variant;
        }
        if (key.role == ProductShader::PlacementSample)
        {
            return PlacementPipelineSlot;
        }
        if (key.role == ProductShader::PickIcons)
        {
            return PickIconsPipelineSlot;
        }
        return (IsDepthRole(key.role) ? 0 : LightingIndex(key.role)) * GeometryPipelineSlots + key.variant;
    }

    RHI::BindingLayoutVector ForwardPrograms::DeferredBindings(ForwardDevice &owner, ProductShader role) const
    {
        if (!owner.deferredSurfaceLayout)
        {
            auto layoutsForProgram = StaticAbi::MakeBindingLayouts();
            auto &layout = layoutsForProgram[1];
            std::erase_if(layout.bindings, [](const auto &item)
            {
                return item.type == RHI::ResourceType::StructuredBuffer_SRV;
            });
            layout.visibility = RHI::ShaderType::Pixel;
            owner.deferredSurfaceLayout = owner.device.CreateBindingLayout(layout);
            if (!owner.deferredSurfaceLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot prepare DeferredLighting surface layout");
            }
        }
        return {PrepareFroxelViewLayout(owner), owner.deferredSurfaceLayout.Get(),
                PrepareLightLayout(owner, DeferredLightingKind(role), false, false, false,
                                   Shader::IsAmbientOcclusionColor(role), Shader::IsContactShadowColor(role), Shader::IsReflectionColor(role))};
    }

    void ForwardPrograms::PrepareDeferredLighting(ForwardDevice &owner, ShaderPipelineRequest key,
                                                   const Shader::ProductPackages &packages)
    {
        auto &pipeline = pipelines[PipelineSlot(key)];
        if (pipeline)
        {
            return;
        }
        const auto index = DeferredLightingIndex(key.role);
        const bool screenColor = Shader::IsScreenColor(key.role);
        const auto path = screenColor ? ScreenPackage(owner.packagePaths, key.role) : owner.packagePaths.deferredColors[index];
        auto shaders = LoadProgram(owner.device, key.role, path, packages, StaticAbi::AbiHash);
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(shaders.vertex.Get()).SetFragmentShader(shaders.fragment.Get());
        desc.bindingLayouts = DeferredBindings(owner, key.role);
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        auto ready = owner.device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(WorkingFormat));
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot link DeferredLighting pipeline");
        }
        auto &product = screenColor ? screenColors[Shader::ScreenColorIndex(key.role)] : deferredColors[index];
        product = std::move(shaders);
        pipeline = std::move(ready);
    }

    bool ForwardDevice::MatchesInstalledPreviewGeometry(ProductShader role, std::string_view content) noexcept
    try
    {
        const auto index = std::size_t(role);
        assert(content.size() == 64);
        auto &reference = installedPreviewGeometry[index];
        if (reference.digest)
        {
            return std::ranges::equal(content, *reference.digest);
        }
        // 冷态程序已经从正式包加载, 可直接复用已校验的摘要.
        if (!activePackages[index])
        {
            std::ranges::copy(content, reference.digest.emplace().begin());
            return true;
        }

        // 源码代先发布时按角色补读参照. 限制重复读包, 让临时失败在后续预览准备中恢复.
        constexpr auto retryInterval = std::chrono::milliseconds{250};
        const auto now = std::chrono::steady_clock::now();
        if (now < reference.retryAt)
        {
            return false;
        }
        reference.retryAt = now + retryInterval;
        const auto read = [](const std::filesystem::path &path)
        {
            return Shader::ReadPackage(path, StaticAbi::AbiHash);
        };
        const auto package = role == ProductShader::StaticForwardSurface ? read(ScreenPackage(packagePaths, role)) :
            read(role == ProductShader::StaticDepth ? packagePaths.depth : LightingPackage(packagePaths, role));
        const auto *verified = std::get_if<Shader::ShaderPackage>(&package);
        if (!verified || verified->productName != Shader::FindProductProgram(role)->name)
        {
            return false;
        }
        assert(verified->contentHash.size() == 64);
        std::ranges::copy(verified->contentHash, reference.digest.emplace().begin());
        return content == verified->contentHash;
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }

    void ForwardPrograms::PrepareScreenImage(ForwardDevice &owner, ShaderPipelineRequest key,
                                             const Shader::ProductPackages &packages)
    {
        auto &pipeline = pipelines[PipelineSlot(key)];
        if (pipeline)
        {
            return;
        }
        namespace Abi = Shader::Generated::ScreenSpace;
        namespace FogAbi = Shader::Generated::HeightFog;
        namespace TaaAbi = Shader::Generated::Taa;
        namespace DofAbi = Shader::Generated::DepthOfField;
        namespace BloomAbi = Shader::Generated::Bloom;
        const bool fog = key.role == ProductShader::HeightFog;
        const bool taa = Shader::IsTaaResolve(key.role);
        const bool bloom = Shader::IsBloom(key.role);
        const auto *dof = Shader::IsDepthOfField(key.role) ? &PostProcess::DepthOfFieldPhaseFor(key.role) : nullptr;
        auto shaders = LoadProgram(owner.device, key.role, ScreenPackage(owner.packagePaths, key.role), packages,
            bloom ? BloomAbi::AbiHash : dof ? DofAbi::AbiHash :
            taa ? TaaAbi::AbiHash : fog ? FogAbi::AbiHash : Abi::AbiHash);
        // 各效果从自己的生成接口取布局. 景深按阶段选择附件, Bloom 的粗层绑定只用于重建和合成.
        auto declarations = bloom ? BloomAbi::MakeBindingLayouts() : dof ? DofAbi::MakeBindingLayouts() :
            taa ? TaaAbi::MakeBindingLayouts() : fog ? FogAbi::MakeBindingLayouts() : Abi::MakeBindingLayouts();
        auto &bindings = declarations.front();
        const auto inputs = ScreenImageInputs(key.role);
        std::erase_if(bindings.bindings, [inputs, dof, taa, bloom, role = key.role](const auto &item)
        {
            if (bloom)
            {
                return item.type == RHI::ResourceType::Texture_SRV && item.slot == 1 &&
                    !Shader::BloomUsesCoarseColor(role);
            }
            if (dof)
            {
                return item.type == RHI::ResourceType::Texture_SRV && !dof->Reads(item.slot);
            }
            if (taa)
            {
                return item.type == RHI::ResourceType::Texture_SRV && !TaaTextureActive(role, item.slot);
            }
            if (item.type == RHI::ResourceType::ConstantBuffer)
            {
                switch (item.slot)
                {
                case 0: return !inputs.controls;
                case ScreenAoControlSlot: return !inputs.aoControls;
                case ScreenContactControlSlot: return !inputs.contactControls;
                case ScreenReflectionControlSlot: return !inputs.reflectionHistory;
                // 常量 b4 与反射历史 t4 属于不同资源类型. 这里只为三个预览角色保留 b4.
                case ScreenPreviewControlSlot: return !inputs.previewControls;
                default: return true;
                }
            }
            switch (item.slot)
            {
            case 0: return !inputs.depth;
            case 1: return !inputs.surface;
            case 2: return !inputs.flags;
            case 3: return !inputs.visibility;
            default: return !inputs.reflectionHistory;
            }
        });
        const auto layout = owner.device.CreateBindingLayout(bindings);
        if (!layout)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot prepare screen surface input bindings");
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(shaders.vertex.Get()).SetFragmentShader(shaders.fragment.Get());
        desc.bindingLayouts.push_back(layout);
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        const bool preview = key.role == ProductShader::ScreenDepthMipPreview ||
            key.role == ProductShader::ScreenSurfacePreview || key.role == ProductShader::ScreenAmbientOcclusionPreview;
        const bool ao = key.role == ProductShader::ScreenAmbientOcclusion ||
            key.role == ProductShader::ScreenAmbientOcclusionFilter;
        RHI::FramebufferInfo target;
        const bool contact = key.role == ProductShader::ScreenContactShadow;
        if (dof)
        {
            for (const auto attachment : dof->targets)
            {
                if (attachment.format != RHI::Format::UNKNOWN)
                {
                    target.AddColorFormat(attachment.format);
                }
            }
        }
        else if (bloom)
        {
            target.AddColorFormat(PostProcess::BloomFormat);
        }
        else
        {
            target.AddColorFormat(preview ? RHI::Format::SRGBA8_UNORM : ao ? RHI::Format::R16_FLOAT :
                contact ? RHI::Format::R8_UNORM : key.role >= ProductShader::ScreenReflectionTrace ?
                    RHI::Format::RGBA16_FLOAT : RHI::Format::R32_FLOAT);
            if (taa)
            {
                target.AddColorFormat(PostProcess::TaaValidityFormat);
            }
        }
        auto ready = owner.device.CreateGraphicsPipeline(desc, target);
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot link screen surface input pipeline");
        }
        screenImages[ScreenImageIndex(key.role)] = std::move(shaders);
        pipeline = std::move(ready);
    }

    RHI::GraphicsPipelineHandle ForwardPrograms::FindPipeline(ShaderPipelineRequest key) const noexcept
    {
        return key.role == ProductShader::ForwardSky ? skyPipeline : pipelines[PipelineSlot(key)];
    }

    const Shader::RhiProgram &ForwardPrograms::PackageProgram(ProductShader role) const noexcept
    {
        if (Shader::IsScreenColor(role))
        {
            return screenColors[Shader::ScreenColorIndex(role)];
        }
        if (IsDeferredLighting(role))
        {
            return deferredColors[DeferredLightingIndex(role)];
        }
        if (IsSurfacePreview(role))
        {
            return surfacePreviews[SurfacePreviewIndex(role)];
        }
        if (IsScreenImage(role))
        {
            return screenImages[ScreenImageIndex(role)];
        }
        if (IsScreenGeometry(role))
        {
            return screenGeometry[ScreenGeometryIndex(role)];
        }
        switch (role)
        {
        case ProductShader::StaticCoreGBuffer: return coreGBuffer;
        case ProductShader::StaticSurfaceAux: return surfaceAux;
        case ProductShader::StaticDepth: return depth;
        case ProductShader::StaticShadowDepth: return shadowDepth;
        case ProductShader::StaticSelectionMask: return selectionMask;
        case ProductShader::EditorOverlay: return editorOverlay;
        case ProductShader::StaticViewportPick: return staticViewportPick;
        case ProductShader::PlacementSample: return placementSample;
        case ProductShader::PickIcons: return pickIcons;
        default: return colors[LightingIndex(role)];
        }
    }

    std::string_view ForwardPrograms::ProgramContent(ProductShader role) const noexcept
    {
        return role == ProductShader::ForwardSky ? skyContent : PackageProgram(role).contentHash;
    }

    bool ForwardPrograms::MatchesSelectionCoverage(ProductShader role) const noexcept
    {
        const auto &references = Shader::Generated::SelectionCoveragePrograms;
        const auto name = Shader::ProductPrograms()[std::size_t(role)].name;
        const auto found = std::ranges::lower_bound(references, name, {}, [](const auto &entry) { return entry.first; });
        return found != references.end() && found->first == name && found->second == PackageProgram(role).codeHash;
    }

    bool ForwardPrograms::ReusePipeline(const ForwardPrograms &source, ShaderPipelineRequest key,
                                        std::string_view content)
    {
        auto existing = source.FindPipeline(key);
        if (!existing || source.ProgramContent(key.role) != content)
        {
            return false;
        }
        if (key.role == ProductShader::ForwardSky)
        {
            skyContent = source.skyContent;
            skyLayout = source.skyLayout;
            skyPipeline = std::move(existing);
            return true;
        }
        if (key.role == ProductShader::EditorOverlay)
        {
            editorOverlay = source.editorOverlay;
        }
        else if (key.role == ProductShader::StaticSelectionMask)
        {
            selectionMask = source.selectionMask;
        }
        else if (key.role == ProductShader::StaticViewportPick)
        {
            staticViewportPick = source.staticViewportPick;
        }
        else if (key.role == ProductShader::PlacementSample)
        {
            placementSample = source.placementSample;
        }
        else if (key.role == ProductShader::PickIcons)
        {
            pickIcons = source.pickIcons;
        }
        else if (Shader::IsScreenColor(key.role))
        {
            const auto index = Shader::ScreenColorIndex(key.role);
            screenColors[index] = source.screenColors[index];
        }
        else if (IsDeferredLighting(key.role))
        {
            const auto mode = DeferredLightingIndex(key.role);
            auto shaders = source.deferredColors[mode];
            deferredColors[mode] = std::move(shaders);
        }
        else if (IsSurfacePreview(key.role))
        {
            const auto index = SurfacePreviewIndex(key.role);
            surfacePreviews[index] = source.surfacePreviews[index];
        }
        else if (IsScreenImage(key.role))
        {
            const auto index = ScreenImageIndex(key.role);
            screenImages[index] = source.screenImages[index];
        }
        else if (IsScreenGeometry(key.role))
        {
            const auto index = ScreenGeometryIndex(key.role);
            if (!screenGeometry[index].vertex)
            {
                screenGeometry[index] = source.screenGeometry[index];
            }
        }
        else if (!SurfaceAttachments(key.role).empty())
        {
            const bool core = key.role == ProductShader::StaticCoreGBuffer;
            auto &program = core ? coreGBuffer : surfaceAux;
            if (!program.vertex)
            {
                auto shaders = core ? source.coreGBuffer : source.surfaceAux;
                program = std::move(shaders);
            }
        }
        else if (IsDepthRole(key.role))
        {
            const bool shadow = key.role == ProductShader::StaticShadowDepth;
            auto &program = shadow ? shadowDepth : depth;
            if (!program.vertex)
            {
                // 包摘要的复制可能失败. 整个程序集构造成功后才提交目标槽.
                auto shaders = shadow ? source.shadowDepth : source.depth;
                program = std::move(shaders);
            }
        }
        else
        {
            const auto mode = LightingIndex(key.role);
            if (!colors[mode].vertex)
            {
                auto shaders = source.colors[mode];
                colors[mode] = std::move(shaders);
            }
        }
        pipelines[PipelineSlot(key)] = std::move(existing);
        return true;
    }

    void ForwardPrograms::ReplaceProgram(ProductShader role) noexcept
    {
        // 只撤下本角色占用的变体. 深度与颜色共用表时按阶段清理, 旧代仍由其在途帧槽持有.
        if (role == ProductShader::ForwardSky)
        {
            skyPipeline = nullptr;
            skyContent.clear();
        }
        else if (role == ProductShader::EditorOverlay)
        {
            editorOverlay = {};
            pipelines[OverlayPipelineSlot] = nullptr;
        }
        else if (role == ProductShader::StaticSelectionMask)
        {
            selectionMask = {};
            std::fill_n(pipelines.begin() + SelectionPipelineBase, GeometryPhaseSlots, RHI::GraphicsPipelineHandle{});
        }
        else if (role == ProductShader::StaticViewportPick)
        {
            staticViewportPick = {};
            std::fill_n(pipelines.begin() + PickPipelineBase, GeometryPhaseSlots, RHI::GraphicsPipelineHandle{});
        }
        else if (role == ProductShader::PlacementSample)
        {
            placementSample = {};
            pipelines[PlacementPipelineSlot] = nullptr;
        }
        else if (role == ProductShader::PickIcons)
        {
            pickIcons = {};
            pipelines[PickIconsPipelineSlot] = nullptr;
        }
        else if (Shader::IsScreenColor(role))
        {
            const auto index = Shader::ScreenColorIndex(role);
            screenColors[index] = {};
            std::fill_n(pipelines.begin() + ScreenColorPipelineBase + index * GeometryPhaseSlots,
                        GeometryPhaseSlots, RHI::GraphicsPipelineHandle{});
        }
        else if (IsDeferredLighting(role))
        {
            deferredColors[DeferredLightingIndex(role)] = {};
            pipelines[PipelineSlot({role, 0})] = nullptr;
        }
        else if (IsSurfacePreview(role))
        {
            surfacePreviews[SurfacePreviewIndex(role)] = {};
            pipelines[PipelineSlot({role, 0})] = nullptr;
        }
        else if (IsScreenImage(role))
        {
            screenImages[ScreenImageIndex(role)] = {};
            pipelines[PipelineSlot({role, 0})] = nullptr;
        }
        else if (IsScreenGeometry(role))
        {
            screenGeometry[ScreenGeometryIndex(role)] = {};
            std::fill_n(pipelines.begin() + PipelineSlot({role, 0}), GeometryPhaseSlots, RHI::GraphicsPipelineHandle{});
            if (role == ProductShader::StaticForwardSurface)
            {
                std::fill_n(pipelines.begin() + ReadOnlyCompactPipelineBase, GeometryPhaseSlots,
                            RHI::GraphicsPipelineHandle{});
            }
        }
        else if (!SurfaceAttachments(role).empty())
        {
            auto &program = role == ProductShader::StaticCoreGBuffer ? coreGBuffer : surfaceAux;
            program = {};
            std::fill_n(pipelines.begin() + PipelineSlot({role, 0}), GeometryPhaseSlots, RHI::GraphicsPipelineHandle{});
        }
        else if (IsDepthRole(role))
        {
            const bool shadow = role == ProductShader::StaticShadowDepth;
            auto &program = shadow ? shadowDepth : depth;
            program = {};
            const auto phase = shadow ? SurfacePhase::ShadowDepth : SurfacePhase::Depth;
            std::fill_n(pipelines.begin() + std::size_t(phase) * GeometryPhaseSlots, GeometryPhaseSlots,
                        RHI::GraphicsPipelineHandle{});
        }
        else
        {
            const auto mode = LightingIndex(role);
            colors[mode] = {};
            const auto begin = pipelines.begin() + mode * GeometryPipelineSlots;
            for (const auto phase : {SurfacePhase::Combined, SurfacePhase::ReadOnlyDepth, SurfacePhase::AlphaBlend})
            {
                std::fill_n(begin + std::size_t(phase) * GeometryPhaseSlots, GeometryPhaseSlots,
                            RHI::GraphicsPipelineHandle{});
            }
        }
    }

    std::span<const Shader::ExpectedActiveResources> EditorOverlayResources() noexcept
    {
        using Shader::Stage;
        static constexpr std::array<std::string_view, 1> vertex{"controls"};
        static constexpr std::array<std::string_view, 4> fragment{"controls", "sceneColor", "sceneDepth", "selectedCoverage"};
        static constexpr std::array expected{Shader::ExpectedActiveResources{Stage::Vertex, 0, vertex},
            Shader::ExpectedActiveResources{Stage::Fragment, 0, fragment}};
        return expected;
    }

    std::span<const Shader::ExpectedActiveResources> PickIconResources() noexcept
    {
        static constexpr std::array<std::string_view, 2> fragment{"controls", "sceneDepth"};
        static constexpr std::array expected{Shader::ExpectedActiveResources{Shader::Stage::Fragment, 0, fragment}};
        return expected;
    }

    void ForwardPrograms::PrepareEditorOverlay(ForwardDevice &owner, const Shader::ProductPackages &packages)
    {
        auto &pipeline = pipelines[OverlayPipelineSlot];
        assert(!pipeline);
        auto result = LoadProductProgram(owner.device, ProductShader::EditorOverlay, owner.packagePaths.editorOverlay,
            packages, Shader::Generated::EditorOverlay::AbiHash, EditorOverlayResources());
        if (const auto *error = std::get_if<ProductProgramFailure>(&result))
        {
            RejectProductProgram("Editor overlay", *error);
        }
        auto program = std::get<Shader::RhiProgram>(std::move(result));
        const RHI::VertexAttributeDesc anchor{.name = "aAnchor", .format = RHI::Format::RGBA32_FLOAT,
            .elementStride = sizeof(Shader::Generated::EditorOverlay::OverlayIcon), .isInstanced = true};
        const auto input = owner.device.CreateInputLayout(&anchor, 1, program.vertex);
        if (!input)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create editor overlay input layout");
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(program.vertex).SetFragmentShader(program.fragment).SetInputLayout(input);
        desc.bindingLayouts = OverlayBindings(owner.device);
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        desc.renderState.depthStencilState.SetDepthTestEnable(false).SetDepthWriteEnable(false).DisableStencil();
        desc.renderState.blendState.targets[0].SetBlendEnable(true)
            .SetSrcBlend(RHI::BlendFactor::SrcAlpha).SetDestBlend(RHI::BlendFactor::OneMinusSrcAlpha)
            .SetSrcBlendAlpha(RHI::BlendFactor::One).SetDestBlendAlpha(RHI::BlendFactor::OneMinusSrcAlpha);
        auto ready = owner.device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(RHI::Format::SRGBA8_UNORM));
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create editor overlay pipeline");
        }
        editorOverlay = std::move(program);
        pipeline = std::move(ready);
    }

    // 冷装载和候选预检都要检查实际参与片元取样的三个输入. 单独的 D32 无法区分远面和天空.
    std::span<const Shader::ExpectedActiveResources> PlacementResources() noexcept
    {
        static constexpr std::array<std::string_view, 3> fragment{"controls", "sceneColor", "sceneDepth"};
        static constexpr std::array expected{Shader::ExpectedActiveResources{Shader::Stage::Fragment, 0, fragment}};
        return expected;
    }

    RHI::BindingLayoutVector ForwardPrograms::PlacementBindings(RHI::Device &device) const
    {
        if (!placementLayout)
        {
            const auto layoutsForPoint = Shader::Generated::PlacementSample::MakeBindingLayouts();
            placementLayout = device.CreateBindingLayout(layoutsForPoint.front());
            if (!placementLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create placement layout");
            }
        }
        return {placementLayout};
    }

    void ForwardPrograms::PreparePlacement(ForwardDevice &owner, const Shader::ProductPackages &packages)
    {
        auto &pipeline = pipelines[PlacementPipelineSlot];
        if (pipeline)
        {
            return;
        }
        auto result = LoadProductProgram(owner.device, ProductShader::PlacementSample, owner.packagePaths.placementSample,
            packages, Shader::Generated::PlacementSample::AbiHash, PlacementResources());
        if (const auto *error = std::get_if<ProductProgramFailure>(&result))
        {
            RejectProductProgram("Placement sample", *error);
        }
        auto program = std::get<Shader::RhiProgram>(std::move(result));
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(program.vertex).SetFragmentShader(program.fragment);
        desc.bindingLayouts = PlacementBindings(owner.device);
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        auto ready = owner.device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(RHI::Format::R32_UINT));
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create placement pipeline");
        }
        placementSample = std::move(program);
        pipeline = std::move(ready);
    }

    RHI::BindingLayoutVector ForwardPrograms::PickIconsBindings(RHI::Device &device) const
    {
        if (!pickIconsLayout)
        {
            pickIconsLayout = device.CreateBindingLayout(Shader::Generated::PickIcons::MakeBindingLayouts().front());
            if (!pickIconsLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create viewport pick icon layout");
            }
        }
        return {pickIconsLayout};
    }

    void ForwardPrograms::PreparePickIcons(ForwardDevice &owner, const Shader::ProductPackages &packages)
    {
        namespace Abi = Shader::Generated::PickIcons;
        auto &pipeline = pipelines[PickIconsPipelineSlot];
        if (pipeline)
        {
            return;
        }
        auto result = LoadProductProgram(owner.device, ProductShader::PickIcons, owner.packagePaths.pickIcons,
            packages, Abi::AbiHash, PickIconResources());
        if (const auto *error = std::get_if<ProductProgramFailure>(&result))
        {
            RejectProductProgram("Viewport pick icons", *error);
        }
        auto program = std::get<Shader::RhiProgram>(std::move(result));
        const std::array attributes{
            RHI::VertexAttributeDesc{.name = "aAnchor", .format = RHI::Format::RGBA32_FLOAT,
                .offset = offsetof(Abi::PickIconInstance, anchor), .elementStride = sizeof(Abi::PickIconInstance),
                .isInstanced = true},
            RHI::VertexAttributeDesc{.name = "aIndex", .format = RHI::Format::R32_UINT,
                .offset = offsetof(Abi::PickIconInstance, identity), .elementStride = sizeof(Abi::PickIconInstance),
                .isInstanced = true}};
        const auto input = owner.device.CreateInputLayout(attributes.data(),
            static_cast<std::uint32_t>(attributes.size()), program.vertex);
        if (!input)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create viewport pick icon input layout");
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(program.vertex).SetFragmentShader(program.fragment).SetInputLayout(input);
        desc.bindingLayouts = PickIconsBindings(owner.device);
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        auto ready = owner.device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(RHI::Format::R32_UINT));
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create viewport pick icon pipeline");
        }
        pickIcons = std::move(program);
        pipeline = std::move(ready);
    }

    void ForwardPrograms::PreparePipeline(ForwardDevice &owner, ShaderPipelineRequest key,
                                          const Shader::ProductPackages &packages)
    {
        // 独立全屏和编辑器角色有自己的输入与附件. 仅对后续几何角色解码阶段, 绕序和顶点布局.
        auto &device = owner.device;
        const auto &paths = owner.packagePaths;
        if (key.role == ProductShader::ForwardSky)
        {
            PrepareSky(device, paths, packages);
            return;
        }
        if (IsDeferredLighting(key.role))
        {
            PrepareDeferredLighting(owner, key, packages);
            return;
        }
        if (IsSurfacePreview(key.role))
        {
            PrepareSurfacePreview(owner, key, packages);
            return;
        }
        if (IsScreenImage(key.role))
        {
            PrepareScreenImage(owner, key, packages);
            return;
        }
        if (key.role == ProductShader::EditorOverlay)
        {
            PrepareEditorOverlay(owner, packages);
            return;
        }
        if (key.role == ProductShader::PlacementSample)
        {
            PreparePlacement(owner, packages);
            return;
        }
        if (key.role == ProductShader::PickIcons)
        {
            PreparePickIcons(owner, packages);
            return;
        }
        auto &pipeline = pipelines[PipelineSlot(key)];
        if (pipeline)
        {
            return;
        }
        const auto phase = static_cast<SurfacePhase>(key.variant / GeometryPhaseSlots);
        const auto layout = static_cast<std::uint8_t>(key.variant % GeometryLayoutCount);
        const auto raster = key.variant / GeometryLayoutCount;
        const bool mirrored = (raster & 1) != 0;
        const bool doubleSided = (raster & 2) != 0;
        const bool depthOnly = IsDepthRole(key.role);
        const bool selection = key.role == ProductShader::StaticSelectionMask;
        const bool pick = key.role == ProductShader::StaticViewportPick;
        const bool shadow = phase == SurfacePhase::ShadowDepth;
        const auto attachments = SurfaceAttachments(key.role);
        const bool screen = IsScreenGeometry(key.role);
        const bool surface = !attachments.empty() || screen;
        const bool core = key.role == ProductShader::StaticCoreGBuffer;
        const bool screenColor = Shader::IsScreenColor(key.role);
        const auto mode = depthOnly || surface || selection || screenColor || pick ? 0 : LightingIndex(key.role);
        auto &shaders = pick ? staticViewportPick : selection ? selectionMask :
            screenColor ? screenColors[Shader::ScreenColorIndex(key.role)] :
            screen ? screenGeometry[ScreenGeometryIndex(key.role)] :
            surface ? (core ? coreGBuffer : surfaceAux) : (depthOnly ? (shadow ? shadowDepth : depth) : colors[mode]);
        if (selection || pick)
        {
            if (!shaders.vertex)
            {
                shaders = LoadProgram(device, key.role, pick ? paths.staticViewportPick : paths.selectionMask, packages,
                    pick ? Shader::Generated::StaticViewportPick::AbiHash : StaticAbi::AbiHash);
            }
        }
        else if (surface)
        {
            if (!shaders.vertex)
            {
                shaders = LoadProgram(device, key.role, screen ? ScreenPackage(paths, key.role) :
                                      core ? paths.coreGBuffer : paths.surfaceAux,
                                      packages, StaticAbi::AbiHash);
            }
        }
        else if (depthOnly)
        {
            if (!shaders.vertex)
            {
                // 深度图只为覆盖配方授权基色槽. 同 ABI 的包也须匹配片元实际使用的材质资源.
                shaders = LoadProgram(device, key.role, shadow ? paths.shadowDepth : paths.depth, packages,
                    StaticAbi::AbiHash);
            }
        }
        else
        {
            PrepareLighting(owner, key.role, packages);
        }
        // 深度和颜色共用几何页布局. 拾取另有逐实例整数流, 单独缓存带第二路输入的布局.
        auto &inputLayout = pick ? pickInputLayouts[layout] : inputLayouts[layout];
        if (!inputLayout)
        {
            const auto storage = StaticVertexLayout(layout);
            constexpr std::array names{"Position", "Normal", "Color", "UV0", "UV1", "Tangent", "CoatTangent"};
            constexpr std::array formats{RHI::Format::RGB32_FLOAT, RHI::Format::RGB32_FLOAT,
                RHI::Format::RGBA32_FLOAT, RHI::Format::RG32_FLOAT, RHI::Format::RG32_FLOAT, RHI::Format::RGBA32_FLOAT,
                RHI::Format::RGBA32_FLOAT};
            std::array<RHI::VertexAttributeDesc, names.size() + 1> attributes;
            for (std::size_t i = 0; i < names.size(); ++i)
            {
                attributes[i].SetName(names[i]).SetFormat(formats[i]).SetOffset(storage.offsets[i])
                    .SetElementStride(storage.stride);
            }
            if (pick)
            {
                attributes.back().SetName("aPickEntry").SetFormat(RHI::Format::RG32_UINT).SetBufferIndex(1)
                    .SetElementStride(sizeof(std::array<std::uint32_t, 2>)).SetIsInstanced(true);
            }
            inputLayout = device.CreateInputLayout(attributes.data(),
                static_cast<std::uint32_t>(names.size() + (pick ? 1 : 0)), shaders.vertex.Get());
            if (!inputLayout)
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot prepare Forward vertex input layout");
            }
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(shaders.vertex.Get()).SetFragmentShader(shaders.fragment.Get())
            .SetInputLayout(inputLayout.Get());
        desc.bindingLayouts = GeometryBindings(owner, key.role);
        // glTF 的正面是 NDC 中的 CCW. 映射到公共左上目标坐标后为顺时针, 负 determinant 再翻转一次.
        desc.renderState.rasterState.SetFrontCounterClockwise(mirrored).EnableScissor()
            .SetCullMode(doubleSided ? RHI::RasterCullMode::None : RHI::RasterCullMode::Back);
        // 核心和辅助表面写入均为 GreaterOrEqual. 重画辅助颜色时用独立的 ReadOnlyDepth 槽读取最终 D32.
        const bool equal = phase == SurfacePhase::ReadOnlyDepth;
        const bool blend = phase == SurfacePhase::AlphaBlend;
        const auto compare = shadow ? ShadowDepthConvention::Compare :
            (equal ? RHI::ComparisonFunc::Equal : RHI::ComparisonFunc::GreaterOrEqual);
        desc.renderState.depthStencilState.SetDepthTestEnable(true).SetDepthWriteEnable(!equal && !blend && !selection)
            .SetDepthFunc(compare).DisableStencil();
        if (blend)
        {
            // 片元输出预乘覆盖率. 目的 alpha 继续存放天空之前的不透明覆盖标记.
            desc.renderState.blendState.targets[0].SetBlendEnable(true)
                .SetSrcBlend(RHI::BlendFactor::One).SetDestBlend(RHI::BlendFactor::InvSrcAlpha)
                .SetColorWriteMask(RHI::ColorMask::Red | RHI::ColorMask::Green | RHI::ColorMask::Blue);
        }
        if (shadow)
        {
            // 常量项已写入该层的顶点投影. 这里的斜率因子作用于光栅深度, 两项都沿常规深度正向偏移.
            desc.renderState.rasterState.SetSlopeScaleDepthBias(1.0f);
        }
        RHI::FramebufferInfo target;
        target.SetDepthFormat(shadow ? ShadowDepthFormat : DepthFormat);
        if (pick)
        {
            target.AddColorFormat(RHI::Format::R32_UINT);
        }
        else if (selection)
        {
            target.AddColorFormat(RHI::Format::R8_UNORM);
        }
        else if (IsCompactSurface(key.role))
        {
            target.AddColorFormat(RHI::Format::RGBA16_FLOAT);
        }
        else if (surface)
        {
            for (auto index : attachments)
            {
                target.AddColorFormat(CoreGBufferOutput::Formats[index]);
            }
        }
        else if (!depthOnly)
        {
            target.AddColorFormat(WorkingFormat);
        }
        if (Shader::IsTaaMarker(key.role))
        {
            // 有效透明片元都写 1. 目的色的预乘混合只作用于首个附件.
            target.AddColorFormat(PostProcess::TaaValidityFormat);
        }
        // 程序和布局可以先行缓存. 只有此槽取得非空句柄, 该固定状态才可供 Draw 使用.
        pipeline = device.CreateGraphicsPipeline(desc, target);
        if (!pipeline)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot link Forward geometry pipeline");
        }
    }

    ForwardDevice::ForwardDevice(RHI::Device &source, const ForwardPackagePaths &paths, std::uint32_t textureLimit,
                                 std::uint32_t alignment, Core::BoundedText nativeIdentity,
                                 ShaderPreparationLimits limits)
        : device(source), maxTextureSize(textureLimit), uniformAlignment(alignment), packagePaths(paths),
          shaderDevice(nativeIdentity), shaderLimits(limits),
          activeShaders(std::make_shared<ForwardShaderGeneration>(source, nativeIdentity)),
          display(source, {paths.display, paths.grading, paths.fxaa, paths.scale})
    {
        shaderStatistics.budget = limits.perStep;
        const auto tableSlots = ForwardPipelineLimit * (limits.frames + 2);
        shaderStatistics.cacheLimit = limits.entryLimit ? limits.entryLimit : tableSlots;
        // Active, 候选和在途旧表最多同时占 frames + 2 张. 提交阶段按此空间记账, 以及时归还已释放的槽.
        retiredShaders.reserve(limits.frames + 1);
        countedPipelines.reserve(tableSlots);
        // 每个有效键最多一条原生失败. 捕获创建异常后可直接保留原因.
        activeFailures.reserve(ForwardPipelineLimit);
        if (uniformAlignment == 0)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Forward requires known constant-buffer alignment");
        }
        const auto requiredColor = RHI::FormatSupport::RenderTarget | RHI::FormatSupport::ShaderSample;
        if ((device.QueryFormatSupport(WorkingFormat) & requiredColor) != requiredColor ||
            (device.QueryFormatSupport(DisplayFormat) & requiredColor) != requiredColor ||
            (device.QueryFormatSupport(DepthFormat) & RHI::FormatSupport::DepthStencil) == 0)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Forward needs RGBA16F, SRGBA8 and D32 attachments");
        }
    }

    void ForwardDevice::Begin(std::uint64_t &residencyBegin)
    {
        if (!Core::AdvanceGeneration(stamp))
        {
            Reject(ViewSettingReason::SceneResidencyLimit, "Forward preparation identity exhausted");
        }
        frameBegin = stamp;
        if (residencyBegin == 0)
        {
            residencyBegin = frameBegin;
            residencyPressure.reset();
        }
        std::erase_if(materialBindings, [](const auto &entry) { return entry.second.expired(); });
    }

    /// @brief 结束模型专属的命中资格. 帧槽持有的旧 Draw 或上传仍沿对应提交退休.
    template<typename Removed>
    static void EraseModelStorage(ForwardDevice &device, const Removed &removed) noexcept
    {
        std::erase_if(device.geometry, [&](const auto &entry)
        {
            if (!removed(std::get<0>(entry.first)))
            {
                return false;
            }
            entry.second->Retire();
            return true;
        });
        std::erase_if(device.materials, [&](const auto &entry)
        {
            if (!removed(std::get<0>(entry.first)))
            {
                return false;
            }
            entry.second.resident->MarkRetiring();
            entry.second.resident->storage.Retire();
            return true;
        });
        std::erase_if(device.textures, [&](const auto &entry)
        {
            // 外置图像的版本属于图像登记, 不能把它的槽和代当成模型身份来匹配.
            if (std::get<0>(entry.first) || !removed(std::get<1>(entry.first)))
            {
                return false;
            }
            entry.second->MarkRetiring();
            return true;
        });
    }

    /// @brief 外置图像独立于模型登记. 同版图可由多个实例, 用途和不可见对象共同固定.
    /// @return 是否撤销了纹理目录项. 调用方还须移除引用这些旧代的材质行.
    static bool RetireExternalImages(ForwardDevice &device, const SceneFrame &scene)
    {
        // TextureKey 首字段为外置标志. 全为内嵌图像时无需遍历覆盖.
        if (device.textures.empty() || !std::get<0>(device.textures.rbegin()->first))
        {
            return false;
        }
        // 覆盖表中已清除的槽位已被置空. 按固定图像版本去重, 同版的颜色域和 mip 变体共用这份持有依据.
        std::set<AssetVersionKey> images;
        for (const auto &material : scene.materialOverrides)
        {
            for (const auto &slot : material.textures)
            {
                if (!slot)
                {
                    continue;
                }
                if (const auto *image = std::get_if<Asset::ImageVersion>(&slot->image))
                {
                    images.insert(Version((*image)->asset, (*image)->revision));
                }
            }
        }
        // 候选还可能需要当前快照之外的图像, 按具体存储核对. 失去目录引用后, 在途槽仍可持有旧代.
        return std::erase_if(device.textures, [&](const auto &entry)
        {
            if (!std::get<0>(entry.first) || images.contains(std::get<1>(entry.first)) ||
                (device.modelCandidate && device.modelCandidate->required.contains(entry.second.get())))
            {
                return false;
            }
            entry.second->MarkRetiring();
            return true;
        }) != 0;
    }

    /// @brief 兼容换绑可保留实体而改变图元的局部范围. 只收集旧目录仍能命中的完整行键.
    /// 同实体多个图元可共用一行. 可见性和世界范围不参与判断, 空源表面没有基点.
    static std::set<ObjectRowKey> ReferencedObjectRows(const ForwardDevice &device, const SceneFrame &scene)
    {
        std::set<ObjectRowKey> retained;
        for (const auto &ref : scene.primitives)
        {
            if (retained.size() == device.objects.size())
            {
                break;
            }
            const auto &source = scene.models[ref.model]->meshes[ref.mesh].primitives[ref.sourceSlot];
            if (!source.bounds)
            {
                continue;
            }
            const auto entity = ObjectIdentity(scene.objects[ref.object].entity);
            const ObjectRowKey key{entity, PrimitiveCenter(*source.bounds).anchor};
            if (device.objects.contains(key))
            {
                retained.insert(key);
            }
        }
        return retained;
    }

    void ForwardDevice::ObserveGeometry(const SceneFrame &scene)
    {
        if (geometryScene == scene.scene && geometryStructure == scene.structureRevision &&
            geometryContent == scene.contentRevision && !modelOwnershipChanged)
        {
            return;
        }
        // 先建立完整的有序版本表再撤销目录项. 分配失败时保留上次观察, 下一次成功提取仍可重试.
        // 模型表来自共享快照, 不受单路剔除或本次有无 Draw 影响.
        std::vector<AssetVersionKey> active(0);
        active.reserve(scene.models.size());
        for (const auto &model : scene.models)
        {
            active.push_back(Version(model->asset, model->revision));
        }
        std::ranges::sort(active);
        const bool structureChanged = geometryScene != scene.scene || geometryStructure != scene.structureRevision;
        std::vector<ObjectKey> entities;
        if (structureChanged && !materials.empty())
        {
            // 结构代覆盖删除, 撤销和重新实例化. 完整对象表包含隐藏和被剔除的网格.
            entities.reserve(scene.objects.size());
            for (const auto &object : scene.objects)
            {
                entities.push_back(ObjectIdentity(object.entity));
            }
            std::ranges::sort(entities);
        }
        // 对象行只由上次成功观察后的 Draw 建立. 换文档时没有跨 Scene 命中, 同文档结构变化才核对基点.
        const auto retained = structureChanged && geometryScene == scene.scene ?
            ReferencedObjectRows(*this, scene) : std::set<ObjectRowKey>{};
        // 所有可能分配的观察表均在首次撤销前建完. 后续只移除目录引用, 在途区间随最后一个安全槽释放.
        const bool imagesRemoved = RetireExternalImages(*this, scene);
        if (structureChanged)
        {
            std::erase_if(objects, [&](const auto &entry)
            {
                if (retained.contains(entry.first))
                {
                    return false;
                }
                entry.second.resident->MarkRetiring();
                entry.second.resident->storage.Retire();
                return true;
            });
        }
        if (structureChanged || imagesRemoved)
        {
            // 即使实体仍在, 退出的外置图像也可能被旧覆盖行的绑定持有, 须检查每个源槽及用途.
            // 先移除这些实例行, 下方按模型清理时不会重复登记. 无覆盖的共享行继续按模型版本判断.
            std::erase_if(materials, [&](const auto &entry)
            {
                const auto &key = std::get<2>(entry.first);
                const auto &row = entry.second.resident;
                if (key == ObjectKey{})
                {
                    return false;
                }
                const bool removed = structureChanged && !std::ranges::binary_search(entities, key);
                const bool lostImage = imagesRemoved && std::ranges::any_of(row->textures, &Allocation::retiring);
                if (!removed && !lostImage)
                {
                    return false;
                }
                row->MarkRetiring();
                row->storage.Retire();
                return true;
            });
        }
        if (active != geometryVersions || modelOwnershipChanged)
        {
            // 尚未采用的候选不在活动表内. 采用后若立即被撤回, 即使表值未变也需重新判断其归属.
            EraseModelStorage(*this, [&](const AssetVersionKey &version)
            {
                return (!modelCandidate || modelCandidate->version != version) &&
                    !std::ranges::binary_search(active, version);
            });
            geometryVersions = std::move(active);
            modelOwnershipChanged = false;
        }
        geometryScene = scene.scene;
        geometryStructure = scene.structureRevision;
        geometryContent = scene.contentRevision;
    }

    void ForwardDevice::RetireModel(const AssetVersionKey &version) noexcept
    {
        // 撤回或准备失败也可能留下单独取键的外置纹理. 下一份成功快照按图像的实际消费者核对.
        modelOwnershipChanged = true;
        if ((modelCandidate && modelCandidate->version == version) ||
            std::ranges::binary_search(geometryVersions, version))
        {
            return;
        }
        EraseModelStorage(*this, [&](const AssetVersionKey &key) { return key == version; });
    }

    void ForwardDevice::BeginView(std::size_t index, ResidencyDemand peerResidency, ViewId view)
    {
        // frameBegin 对两路相同. 每路另取一个 stamp, 让共享资源在各自的工作集预算中各计一次.
        if (!Core::AdvanceGeneration(stamp))
        {
            Reject(ViewSettingReason::SceneResidencyLimit, "Forward view preparation identity exhausted");
        }
        viewBudgets[index] = {.stamp = stamp, .view = view};
        ResumeView(index, peerResidency);
    }

    void ForwardDevice::ResumeView(std::size_t index, ResidencyDemand peerResidency) noexcept
    {
        assert(viewBudgets[index].stamp >= frameBegin);
        preparingView = index;
        protectedResidency = peerResidency;
    }

    bool ForwardDevice::Current(const Allocation &entry) const noexcept
    {
        return entry.accepted || entry.UsedSince(frameBegin);
    }

    void ForwardDevice::CheckViewCapacity(std::size_t bytes)
    {
        const auto &used = viewBudgets[preparingView];
        if (used.entries == FrameResidentEntries)
        {
            RejectResidency(ViewSettingReason::SceneResidencyLimit, "Forward view residency entries",
                            1, used.entries, FrameResidentEntries);
        }
        if (bytes > FrameResidentBytes - used.bytes)
        {
            RejectResidency(ViewSettingReason::SceneResidencyLimit, "Forward view residency bytes",
                            bytes, used.bytes, FrameResidentBytes);
        }
    }

    void ForwardDevice::Use(Allocation &entry)
    {
        auto &budget = viewBudgets[preparingView];
        auto &lastUse = entry.lastUse[preparingView];
        if (lastUse != budget.stamp)
        {
            CheckViewCapacity(entry.bytes);
            lastUse = budget.stamp;
            budget.bytes += entry.bytes;
            ++budget.entries;
        }
    }

    /// @brief 候选准备期间保住活动模型目录, 包括本轮没被任何 View 请求的版本.
    static bool KeepsModelStorage(const ForwardDevice &device, const AssetVersionKey &version) noexcept
    {
        return device.preparingView == ModelPreparation &&
            std::ranges::binary_search(device.geometryVersions, version);
    }

    void ForwardDevice::EvictUnused() noexcept
    {
        const auto idle = [this](const auto &entry)
        {
            return entry.use_count() == 1 && !entry->UsedSince(frameBegin);
        };
        // 材质拥有纹理依赖, 先释放它才能识别真正空闲的图像. 留在槽中的代始终占用额度.
        std::erase_if(materials, [&](const auto &pair)
        {
            return !KeepsModelStorage(*this, std::get<0>(pair.first)) && idle(pair.second.resident);
        });
        std::erase_if(materialBindings, [](const auto &entry) { return entry.second.expired(); });
        std::erase_if(objects, [&](const auto &pair) { return idle(pair.second.resident); });
        std::erase_if(geometry, [&](const auto &pair)
        {
            return !KeepsModelStorage(*this, std::get<0>(pair.first)) && idle(pair.second);
        });
        std::erase_if(textures, [&](const auto &pair) { return idle(pair.second); });
        std::erase_if(environmentTextures, [&](const auto &pair) { return idle(pair.second.texture); });
        std::erase_if(samplers, [](const auto &pair) { return pair.second->GetRefCount() == 1; });
        std::erase_if(pages, [](const auto &page) { return page->occupied.empty(); });
    }

    void ForwardDevice::Reserve(std::size_t bytes, ResidentStorage storage)
    {
        // 单 View 超限无法靠等待消除. 仅全缓存被其它引用占用时报告 Pending.
        CheckViewCapacity(bytes);
        if (storage == ResidentStorage::CoverageWhite)
        {
            assert(bytes == CoverageWhiteBytes);
            CheckDeviceResidency({.coverageWhite = true});
        }
        else
        {
            CheckDeviceResidency({storage == ResidentStorage::PageSlice ? 0 : bytes, 1});
        }
    }

    /// @brief 白图预留在共享物理对象就绪或可重写时已经结算.
    static bool NeedsCoverageWhiteStorage(const ForwardDevice &device) noexcept
    {
        return !device.white || (!device.white->accepted && device.white->uploadRecorded);
    }

    std::pair<std::size_t, std::size_t> ForwardDevice::AvailableResidency(ResidencyDemand reserved) const noexcept
    {
        const bool whitePending = reserved.coverageWhite && NeedsCoverageWhiteStorage(*this);
        const auto bytes = ResidentBytes - capacity->bytes;
        const auto entries = ResidentEntries - capacity->entries;
        return {bytes - std::min(bytes, reserved.bytes + (whitePending ? CoverageWhiteBytes : 0)),
                entries - std::min(entries, reserved.entries + std::size_t(whitePending))};
    }

    ForwardResidencyBudget ForwardDevice::ResidencyBudget(std::uint64_t residencyBegin) const noexcept
    {
        ForwardResidencyBudget result{.charged = {capacity->bytes, capacity->entries},
            .limit = {ResidentBytes, ResidentEntries}, .peak = capacity->peak, .retiring = capacity->retiring,
            .retiringPageBytes = capacity->retiringPageBytes, .viewLimit = {FrameResidentBytes, FrameResidentEntries}};
        if (residencyBegin == 0)
        {
            return result;
        }
        // 单路撤销会清空帧内 Draw, 但已发生的驻留申请仍属于本轮. 用起始代排除本轮未参与准备的 View.
        result.pressure = residencyPressure;
        for (std::size_t index = 0; index < result.views.size(); ++index)
        {
            const auto &budget = viewBudgets[index];
            if (budget.stamp > residencyBegin)
            {
                result.views[index] = {budget.view, {budget.bytes, budget.entries}};
            }
        }
        return result;
    }

    void ForwardDevice::RejectResidency(ViewSettingReason reason, const char *resource,
                                       std::size_t requested, std::size_t retained, std::size_t limit)
    {
        const auto failure = CapacityFailure(reason, resource, requested, retained, limit);
        residencyPressure = ForwardResidencyBudget::Pressure{viewBudgets[preparingView].view, reason, failure.description};
        throw failure;
    }

    /// @brief 给本次实际消耗的维度补齐对端预留. 同一可用白图由所有消费者共享, 仅计一个物理对象.
    static ResidencyDemand WithProtectedResidency(const ForwardDevice &device, ResidencyDemand demand) noexcept
    {
        const auto &reserved = device.protectedResidency;
        const bool reservedWhite = reserved.coverageWhite && !demand.coverageWhite && NeedsCoverageWhiteStorage(device);
        if (demand.coverageWhite)
        {
            demand.bytes += CoverageWhiteBytes;
            ++demand.entries;
        }
        if (demand.bytes != 0)
        {
            demand.bytes += reserved.bytes + (reservedWhite ? CoverageWhiteBytes : 0);
        }
        if (demand.entries != 0)
        {
            demand.entries += reserved.entries + std::size_t(reservedWhite);
        }
        return demand;
    }

    /// @brief 冷分配受阻时回收当前安全槽尚未绑定的绘制缓存. 其它槽的 GPU 引用不在本次回收范围内.
    static void ReclaimIdleDrawBuffers(ForwardDevice &device) noexcept
    {
        if (auto *frame = std::exchange(device.reclaimableDrawBuffers, nullptr))
        {
            frame->ReleaseDrawBuffers();
            frame->deferredView.reset();
            frame->blend.ReleaseDrawBuffers();
            frame->refraction.ReleaseDrawBuffers();
        }
    }

    /// @brief 从当前不会因槽完成而消失的模型资源计算硬下界. 只在候选实际遇到容量压力时遍历.
    struct ModelResidencyFloor
    {
        explicit ModelResidencyFloor(const ForwardDevice &device, const Allocation *newSlice = nullptr)
        {
            if (newSlice)
            {
                allocations.insert(newSlice);
            }
            for (const auto &[key, geometry] : device.geometry)
            {
                if (KeepsModelStorage(device, std::get<0>(key)) || geometry->UsedSince(device.frameBegin))
                {
                    allocations.insert(geometry.get());
                }
            }
            for (const auto &[key, material] : device.materials)
            {
                const auto &row = material.resident;
                if (KeepsModelStorage(device, std::get<0>(key)) || row->UsedSince(device.frameBegin))
                {
                    allocations.insert(row.get());
                    for (const auto &texture : row->textures)
                    {
                        allocations.insert(texture.get());
                    }
                }
            }
            for (const auto &[key, texture] : device.textures)
            {
                if (texture->UsedSince(device.frameBegin))
                {
                    allocations.insert(texture.get());
                }
            }
            for (const auto *entry : allocations)
            {
                bytes += entry->chargedBytes;
            }
            for (const auto &page : device.pages)
            {
                if (std::ranges::any_of(page->occupied, [this](const auto &slice)
                    { return allocations.contains(slice.owner); }))
                {
                    bytes += page->buffer->GetDesc().byteSize;
                }
            }
        }

        /// @brief 从保留区间间的空洞估算退休后可能放下的对齐范围.
        [[nodiscard]] bool CanClaim(const BufferPage &page, std::size_t size, std::size_t alignment) const noexcept
        {
            if (page.initializationRecorded && !page.initialized)
            {
                return false;
            }
            const auto fits = [&](std::uint64_t start, std::uint64_t end)
            {
                const auto padding = (alignment - start % alignment) % alignment;
                return padding <= end - start && size <= end - start - padding;
            };
            std::uint64_t start = 0;
            for (const auto &slice : page.occupied)
            {
                if (allocations.contains(slice.owner))
                {
                    if (fits(start, slice.range.byteOffset))
                    {
                        return true;
                    }
                    start = slice.range.byteOffset + slice.range.byteSize;
                }
            }
            return fits(start, page.buffer->GetDesc().byteSize);
        }

        std::set<const Allocation *> allocations;
        std::size_t bytes{};
    };

    void ForwardDevice::CheckDeviceResidency(ResidencyDemand demand)
    {
        demand = WithProtectedResidency(*this, demand);
        const auto full = [&]
        {
            return demand.bytes > ResidentBytes - capacity->bytes || demand.entries > ResidentEntries - capacity->entries;
        };
        if (full())
        {
            // 先回收目录独占的空闲代, 再尝试放开当前安全槽内可重建的 Draw 缓冲.
            EvictUnused();
            if (full())
            {
                ReclaimIdleDrawBuffers(*this);
            }
            if (full())
            {
                if (preparingView == ModelPreparation)
                {
                    // 只有活动模型和候选同时必须保留的部分已经超限, 才能确定等待旧槽也无济于事.
                    const ModelResidencyFloor floor(*this);
                    if (demand.entries > ResidentEntries - floor.allocations.size())
                    {
                        RejectResidency(ViewSettingReason::SceneResidencyLimit, "Active and candidate model entries",
                                       demand.entries, floor.allocations.size(), ResidentEntries);
                    }
                    if (demand.bytes > ResidentBytes - floor.bytes)
                    {
                        RejectResidency(ViewSettingReason::SceneResidencyLimit, "Active and candidate model bytes",
                                       demand.bytes, floor.bytes, ResidentBytes);
                    }
                }
                if (demand.entries > ResidentEntries - capacity->entries)
                {
                    RejectResidency(ViewSettingReason::SceneResidencyPending, "Forward residency entries pending",
                                   demand.entries, capacity->entries, ResidentEntries);
                }
                RejectResidency(ViewSettingReason::SceneResidencyPending, "Forward residency bytes pending",
                               demand.bytes, capacity->bytes, ResidentBytes);
            }
        }
    }

    void ForwardDevice::AllocateSlice(PageSlice &slice, const Allocation &owner, GraphUsage usage,
                                      std::uint8_t layout, std::size_t bytes, std::size_t alignment,
                                      std::size_t tableRows)
    {
        assert(!slice.page && bytes != 0 && alignment != 0);
        const auto tryPages = [&]
        {
            for (const auto &page : pages)
            {
                // 已尝试整页写入却未获确认时, 旧前缀可能仍在使用这张表. 新代从其它页申请.
                if (page->usage != usage || page->layout != layout ||
                    (page->initializationRecorded && !page->initialized))
                {
                    continue;
                }
                if (const auto available = page->Claim(owner, bytes, alignment))
                {
                    slice.range = *available;
                    slice.page = page;
                    return true;
                }
            }
            return false;
        };
        if (tryPages())
        {
            return;
        }
        // 区间或定长表的最低申请可以回收空闲存储, 也必须保护对端已获准的需求.
        assert(tableRows == 0 || (usage == GraphUsage::ShaderRead && tableRows <= ForwardBufferLimit / bytes));
        const auto required = tableRows ? bytes * tableRows : bytes;
        const auto totalRequired = WithProtectedResidency(*this, {.bytes = required}).bytes;
        if (totalRequired > ResidentBytes - capacity->bytes)
        {
            EvictUnused();
            if (tryPages())
            {
                return;
            }
            if (totalRequired > ResidentBytes - capacity->bytes)
            {
                ReclaimIdleDrawBuffers(*this);
            }
            if (totalRequired > ResidentBytes - capacity->bytes)
            {
                if (preparingView == ModelPreparation)
                {
                    const ModelResidencyFloor floor(*this, &owner);
                    if (totalRequired > ResidentBytes - floor.bytes &&
                        std::ranges::none_of(pages, [&](const auto &page)
                        {
                            return page->usage == usage && page->layout == layout &&
                                floor.CanClaim(*page, bytes, alignment);
                        }))
                    {
                        RejectResidency(ViewSettingReason::SceneResidencyLimit, "Active and candidate model pages",
                                       totalRequired, floor.bytes, ResidentBytes);
                    }
                }
                RejectResidency(ViewSettingReason::SceneResidencyPending, "Forward page bytes pending",
                               totalRequired, capacity->bytes, ResidentBytes);
            }
        }
        auto storage = required;
        if (tableRows == 0)
        {
            const std::size_t granularity = usage == GraphUsage::VertexBuffer ? 4 * 1024 * 1024 :
                                            usage == GraphUsage::IndexBuffer ? 1024 * 1024 : 64 * 1024;
            // 几何页额外空间只从本路及对端需求之外取得. 本路剩余工作集包含当前区间.
            // 表行按逻辑字节计量, 对象和材质再各留一页, 覆盖最后一个未填满的新表页.
            constexpr auto tableTails = sizeof(StaticAbi::ObjectRowsData) + sizeof(StaticAbi::MaterialRowsData);
            const auto remainingView = FrameResidentBytes - viewBudgets[preparingView].bytes + tableTails;
            const auto available = ResidentBytes - capacity->bytes - (totalRequired - required);
            // 区间已通过最低容量检查. 此处只计算可选的额外页空间, growthBudget 为零时仍分配 required 字节.
            const auto reserved = std::max(required, remainingView);
            const auto growthBudget = available - std::min(available, reserved);
            storage += std::min(std::max(required, granularity) - required, growthBudget);
        }
        if (!Core::AdvanceGeneration(pageOrdinal))
        {
            Reject(ViewSettingReason::SceneResidencyLimit, "Forward page identity exhausted");
        }
        const auto stride = tableRows ? static_cast<std::uint32_t>(bytes) : 0u;
        auto page = std::make_shared<BufferPage>(capacity, AllocateBuffer(device, usage, storage, stride),
                                                 usage, layout, pageOrdinal);
        pages.push_back(page);
        slice.range = page->Claim(owner, bytes, alignment).value();
        slice.page = std::move(page);
    }

    RHI::BufferHandle AllocateBuffer(RHI::Device &device, GraphUsage usage, std::size_t size, std::uint32_t stride,
                                     const char *name)
    {
        const RHI::BufferDesc desc{.byteSize = size, .structStride = stride, .debugName = name,
            .isVertexBuffer = usage == GraphUsage::VertexBuffer, .isIndexBuffer = usage == GraphUsage::IndexBuffer,
            .isConstantBuffer = usage == GraphUsage::ConstantBuffer,
            .isDrawIndirectArgs = usage == GraphUsage::IndirectArgument,
            .initialState = BufferBoundary, .keepInitialState = true};
        auto buffer = device.CreateBuffer(desc);
        if (!buffer)
        {
            Reject(ViewSettingReason::ScenePreparationFailed, "Cannot allocate Forward buffer");
        }
        return buffer;
    }

    std::shared_ptr<ConstantRow> CreateConstantRow(ForwardDevice &device, std::size_t bytes,
                                                   std::optional<std::size_t> set)
    {
        // 先取得逻辑容量再创建物理对象, 构造中途失败由局部 shared_ptr 归还已记账容量.
        device.Reserve(bytes);
        auto row = std::make_shared<ConstantRow>(device.capacity, bytes);
        row->buffer = AllocateBuffer(device.device, GraphUsage::ConstantBuffer, bytes);
        if (set)
        {
            const auto desc = RHI::BindingSetDesc().AddItem(RHI::BindingSetItem::ConstantBuffer(0, row->buffer.Get()));
            row->binding = device.device.CreateBindingSet(desc, device.activeShaders->programs.layouts[*set].Get());
            if (!row->binding)
            {
                Reject(ViewSettingReason::ScenePreparationFailed, "Cannot prepare Forward constant binding");
            }
        }
        device.Use(*row);
        return row;
    }
}
