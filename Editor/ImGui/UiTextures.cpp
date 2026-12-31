#include "UiTextures.hpp"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

#include <Core/FrameArena.hpp>
#include <EditorUi/Data.hpp>

/// @file
/// @brief 将固定 ImGui 的纹理请求转换为有界 RHI 驻留与本槽持有的像素数据.
/// 准备期核对逻辑身份并复制像素, 构图期关联当前写版本, 成功提交后才发布物理句柄和请求状态.

namespace Physara::Editor::Detail
{
    static constexpr std::size_t UploadBudget = 16 * 1024 * 1024;
    static constexpr std::size_t ResidentBudget = 32 * 1024 * 1024;
    static constexpr std::size_t PixelBytes = 4;
    static constexpr std::array<std::uint8_t, PixelBytes> PlaceholderPixel{255, 0, 255, 255};
    static_assert(std::numeric_limits<ImTextureID>::digits == 64 && ImTextureID_Invalid == 0);

    // 宿主只允许一个活动会话, 在同一 owner 线程为当前及后续接入分配不同的 token 代.
    static std::uint32_t LastTextureGeneration = 0;

    // 高 32 位为进程内不复用的代, 低 32 位为本会话的槽位, 与固定 ImGui 整数协议一致.
    ImTextureID EncodeUiTexture(UiTextureId id) noexcept
    {
        assert(id.generation <= std::numeric_limits<std::uint32_t>::max());
        return (static_cast<ImTextureID>(id.generation) << 32) | id.index;
    }

    // 从 ImGui 纹理值恢复逻辑槽位和代, 由 Find 核对是否仍有效.
    static UiTextureId DecodeUiTexture(ImTextureID token) noexcept
    {
        return {.index = static_cast<std::uint32_t>(token), .generation = token >> 32};
    }

    // 管理纹理和区域暂存保持同格式, 复制保留 sRGB 编码后的 texel.
    static RHI::TextureDesc UploadDescription(std::uint32_t width, std::uint32_t height, bool sampled)
    {
        // 直接构造名称, 让 MSVC Debug 的 string 代理分配走可抛构造.
        const RHI::TextureDesc desc{
            .width = width,
            .height = height,
            .format = RHI::Format::SRGBA8_UNORM,
            .debugName = sampled ? "Editor UI texture" : "Editor UI update region",
            .isShaderResource = sampled,
            .initialState = RHI::ResourceStates::Common,
            .keepInitialState = true};
        return desc;
    }

    // 共享采样接口先就绪, 各纹理的 BindingSet 留给所属图 Pass 的 prepare.
    std::optional<Core::BoundedText> UiTextures::Initialize(const RHI::BindingLayoutDesc &layout)
    {
        // 投影采用 ABI 的完整范围, 避免把 16 字节数据绑定成未定义的 256 字节子区间.
        // 占位纹理直到图中首次被实际采样才物化.
        m_Layout = m_Device.CreateBindingLayout(layout);
        m_Projection = m_Device.CreateBuffer(
            RHI::BufferDesc().SetByteSize(sizeof(Shader::Generated::EditorUi::UiProjection))
                .SetIsConstantBuffer(true).SetKeepInitialState(true).SetDebugName("Editor UI projection"));
        m_Sampler = m_Device.CreateSampler(RHI::SamplerDesc().SetMipFilter(false));
        if (!m_Layout || !m_Projection || !m_Sampler)
        {
            return Core::BoundedText("Editor UI initialization failed to create binding resources");
        }
        return std::nullopt;
    }

    // 先核对代再返回槽内借用, 防止旧 token 命中新近复用的条目.
    UiTextures::Entry *UiTextures::Find(UiTextureId id) noexcept
    {
        if (!id.IsValid() || id.index >= m_Entries.size() || m_Entries[id.index].id != id)
        {
            return nullptr;
        }
        return &m_Entries[id.index];
    }

    // 槽位和代有余量后发布逻辑条目, 创建请求的物理纹理留到接受回执.
    UiTextureResult UiTextures::Register(Entry entry)
    {
        const auto slot = std::ranges::find_if(m_Entries, [](const Entry &entry) { return !entry.id.IsValid(); });
        if (slot == m_Entries.end() || LastTextureGeneration == std::numeric_limits<std::uint32_t>::max())
        {
            return Core::BoundedText("Editor UI texture identity capacity exhausted");
        }
        entry.id = {static_cast<std::uint32_t>(slot - m_Entries.begin()), ++LastTextureGeneration};
        m_ManagedBytes += entry.managedBytes;
        *slot = std::move(entry);
        return slot->id;
    }

    // 外部 owner 提供内容和状态事实. 此处校验采样形状, 物理绑定的设备归属由执行准备核对.
    UiTextureResult UiTextures::RegisterResident(RHI::Texture &texture, UiTextureImport imported)
    {
        const auto &desc = texture.GetDesc();
        if (desc.dimension != RHI::TextureDimension::Texture2D || desc.sampleCount != 1 || !desc.isShaderResource ||
            (desc.format != RHI::Format::RGBA8_UNORM && desc.format != RHI::Format::SRGBA8_UNORM))
        {
            return Core::BoundedText("Editor UI resident texture requires a single-sample RGBA8 or SRGBA8 2D SRV");
        }
        if (!imported.states.contentDefined || imported.states.entry == RHI::ResourceStates::Unknown ||
            imported.states.final == RHI::ResourceStates::Unknown ||
            !Renderer::Detail::HasKnownResourceStateBits(imported.states.entry) ||
            !Renderer::Detail::HasKnownResourceStateBits(imported.states.final) ||
            imported.range.firstMip >= desc.mipLevels || imported.range.mipCount != 1 ||
            imported.range.firstLayer != 0 || imported.range.layerCount != 1 ||
            imported.range.aspect != Renderer::TextureAspect::Color ||
            (desc.keepInitialState && imported.states.final != desc.initialState))
        {
            return Core::BoundedText(
                "Editor UI resident texture requires defined content and explicit valid import facts");
        }
        // 已登记的池租用维持同一来源. 托管 token 注销后, 活动别名仍可提供等价的只读登记.
        for (const auto &entry : m_Entries)
        {
            if (entry.retained && entry.Texture() == &texture)
            {
                if (entry.imported.range != imported.range || entry.imported.states != imported.states)
                {
                    return Core::BoundedText("Editor UI alias conflicts with the existing pooled texture import");
                }
                return Register(Entry{.imported = imported, .retained = entry.retained.AsReadOnly()});
            }
        }
        return Register(Entry{.texture = RHI::TextureHandle(&texture), .imported = imported});
    }

    // 登记逻辑身份. 具体 View 颜色的句柄和采样绑定留在解析它的批次中.
    UiTextureResult UiTextures::RegisterView(Renderer::ViewId view, Renderer::ViewOutputRole role)
    {
        assert(view.IsValid());
        return Register(Entry{.view = view, .role = role});
    }

    // 解除注册表持有并归还逻辑驻留预算, 已准备的驻留快照及 GPU 在途引用由各自 owner 释放.
    void UiTextures::Erase(Entry &entry) noexcept
    {
        m_ManagedBytes -= entry.managedBytes;
        entry = {};
    }

    bool UiTextures::UnregisterResident(UiTextureId id) noexcept
    {
        auto *entry = Find(id);
        if (entry == nullptr || entry->managed != nullptr || entry->view.IsValid())
        {
            return false;
        }
        Erase(*entry);
        return true;
    }

    // 只有身份与源元数据都匹配时才回收槽位. 向 ImGui 回报时先清 token 再改状态.
    void UiTextures::Destroy(ImTextureData &source) noexcept
    {
        if (auto *entry = Find(DecodeUiTexture(source.TexID)); entry && entry->managed == &source)
        {
            Erase(*entry);
        }
        source.SetTexID(ImTextureID_Invalid);
        // 固定 ImGui 的 SetStatus 会按当前像素寿命决定是否重新请求创建.
        source.SetStatus(ImTextureStatus_Destroyed);
    }

    // 回收时也须避开已借给本帧的旧图. 布局持有稳定的元数据地址, 首次上传前还没有可比较的 token.
    static bool VisiblePreview(std::span<UiPreviewTexture *const> previews, const ImTextureData *source) noexcept
    {
        return std::ranges::any_of(previews, [&](const auto *item) { return &item->image == source; });
    }

    // 先消费逻辑删除, 再按驻留字节, 上传字节及身份余量规划创建和更新. 尚不分配原生纹理.
    std::optional<Core::BoundedText> UiTextures::PlanUploads(const ImDrawData &drawData,
        UiTextureUploads &uploads, ImTextureData *icons, bool usesIcons,
        std::span<UiPreviewTexture *const> previews)
    {
        if (drawData.Textures == nullptr)
        {
            return std::nullopt;
        }
        // 先释放逻辑槽位, 让同帧增长的 atlas 能占用新代. GPU 引用仍由提交包持有.
        for (auto *source : *drawData.Textures)
        {
            if (source->Status == ImTextureStatus_WantDestroy)
            {
                Destroy(*source);
            }
        }
        // 只按当前布局交付的图像地址识别可选请求. 旧登记的 preview 标志用于区分可回收的存量.
        // 必需创建可以先借用预览的驻留额度. 规划成功后才按缺口撤销旧预览, 优先撤去不可见项.
        auto remainingResident = ResidentBudget - m_ManagedBytes;
        std::size_t reclaimable = 0;
        for (const auto &entry : m_Entries)
        {
            if (entry.preview)
            {
                reclaimable += entry.managedBytes;
            }
        }
        remainingResident += reclaimable;
        std::size_t required = 0;
        for (auto *source : *drawData.Textures)
        {
            if ((source->Status == ImTextureStatus_WantCreate || source->Status == ImTextureStatus_WantUpdates) &&
                !VisiblePreview(previews, source))
            {
                if (auto error = PlanUpload(*source, uploads, remainingResident))
                {
                    return error;
                }
                required += source->Status == ImTextureStatus_WantCreate;
            }
        }
        auto available = std::size_t(std::ranges::count_if(m_Entries,
            [](const auto &entry) { return !entry.id.IsValid(); }));
        for (const bool visible : {false, true})
        {
            for (auto &entry : m_Entries)
            {
                if (remainingResident >= reclaimable && available >= required)
                {
                    break;
                }
                if (entry.preview && VisiblePreview(previews, entry.managed) == visible)
                {
                    reclaimable -= entry.managedBytes;
                    Destroy(*entry.managed);
                    ++available;
                }
            }
        }
        // 仍在表中的预览继续占用逻辑驻留. 已解除身份的可见图像只能按新请求重新竞争额度.
        remainingResident -= reclaimable;
        for (auto *preview : previews)
        {
            // 重算本批给布局的原因. 保留整图顺延标记, 已接受且无更新的图像仍按已有身份采样.
            preview->deferred = nullptr;
            auto &image = preview->image;
            if (image.Status == ImTextureStatus_WantCreate || image.Status == ImTextureStatus_WantUpdates)
            {
                if (auto error = PlanUpload(image, uploads, remainingResident, preview, previews))
                {
                    return error;
                }
            }
        }
        // 模型命令只引用卡片. 确定哪些请求顺延后才能补查图集读者, 以免漏掉唯一一次图标采样.
        // 备用 M 借用的是先前已规划的字体, 不能据此申请装饰图集.
        if (icons && !usesIcons && icons->Status == ImTextureStatus_WantCreate)
        {
            usesIcons = std::ranges::any_of(uploads.deferredPreviews, [&](const auto *preview)
            {
                return std::ranges::any_of(preview->modelFallbacks, [icons](const ModelIconFallback &row)
                {
                    return row.list && row.icon.atlas == icons;
                });
            });
        }
        // 固定图集只需首次整图创建. 普通请求扣完上传和驻留字节后, 再判断能否容纳装饰.
        // 无读者时不参与本批. 字节, 注册槽或代号不足时只略过图标命令, 保持 WantCreate 供后续重试.
        if (icons && usesIcons && icons->Status == ImTextureStatus_WantCreate)
        {
            // 普通创建要到 PrepareUploads 才取得槽和代. 先为它们留出身份, 更新沿用已有身份.
            // 这里只让装饰延后, 普通请求自身超限仍由 Register 报告.
            const auto creates = std::ranges::count_if(uploads.items,
                [](const UiTextureUpload &upload) { return !upload.Updates(); });
            const auto freeSlots = std::ranges::count_if(m_Entries,
                [](const Entry &entry) { return !entry.id.IsValid(); });
            const auto generations = std::numeric_limits<std::uint32_t>::max() - LastTextureGeneration;
            const auto bytes = static_cast<std::size_t>(icons->GetSizeInBytes());
            if (bytes > UploadBudget - uploads.bytes || bytes > remainingResident ||
                creates >= freeSlots || static_cast<std::size_t>(creates) >= generations)
            {
                uploads.deferredIcons = icons;
                return std::nullopt;
            }
            return PlanUpload(*icons, uploads, remainingResident);
        }
        return std::nullopt;
    }

    // 逐行填满紧密的输出区域. RGBA32 直接复制, Alpha8 扩展为白色及原覆盖率.
    static void CopyTexturePixels(const ImTextureData &source, const RHI::TextureSlice &region,
                                  std::uint8_t *pixels)
    {
        const auto pitch = static_cast<std::size_t>(source.GetPitch());
        const auto rowBytes = region.width * PixelBytes;
        const auto pixelStride = static_cast<std::size_t>(source.BytesPerPixel);
        for (std::size_t y = 0; y < region.height; ++y)
        {
            const auto *row = source.Pixels + (region.y + y) * pitch + region.x * pixelStride;
            auto *target = pixels + y * rowBytes;
            if (source.Format == ImTextureFormat_RGBA32)
            {
                std::memcpy(target, row, rowBytes);
                continue;
            }
            for (std::size_t x = 0; x < region.width; ++x)
            {
                target[0] = target[1] = target[2] = 255;
                target[3] = row[x];
                target += PixelBytes;
            }
        }
    }

    // 先试算缺口. 仅当闲置预览能同时补齐槽和字节时, 才解除这部分逻辑身份.
    std::size_t UiTextures::ReclaimIdlePreviews(std::span<UiPreviewTexture *const> previews,
        std::size_t missingSlots, std::size_t bytes, std::size_t &remainingResident) noexcept
    {
        std::array<ImTextureData *, std::tuple_size_v<decltype(m_Entries)>> idle;
        std::size_t count = 0;
        auto available = remainingResident;
        for (const auto &entry : m_Entries)
        {
            if (!entry.preview || VisiblePreview(previews, entry.managed))
            {
                continue;
            }
            idle[count++] = entry.managed;
            available += entry.managedBytes;
            if (count >= missingSlots && available >= bytes)
            {
                // 到此才修改注册表. Destroy 解除旧代并让仍有像素的缓存可重建, 不等待在途提交.
                for (std::size_t i = 0; i < count; ++i)
                {
                    Destroy(*idle[i]);
                }
                remainingResident = available;
                return count;
            }
        }
        return 0;
    }

    // 创建计完整图像, 更新计包围矩形. 规划只借用源元数据, 后续统一预留后才复制像素.
    std::optional<Core::BoundedText> UiTextures::PlanUpload(ImTextureData &source, UiTextureUploads &uploads,
        std::size_t &remainingResident, UiPreviewTexture *preview, std::span<UiPreviewTexture *const> previews)
    {
        // 核对格式, 行距的来源和纹理尺寸. 边长上限也约束下面的行距和字节乘法.
        const bool create = source.Status == ImTextureStatus_WantCreate;
        const int pixelStride = source.Format == ImTextureFormat_RGBA32 ? 4 : 1;
        if ((source.Format != ImTextureFormat_RGBA32 && source.Format != ImTextureFormat_Alpha8) ||
            source.BytesPerPixel != pixelStride || source.Pixels == nullptr ||
            source.Width <= 0 || source.Width > MaxTextureSize || source.Height <= 0 || source.Height > MaxTextureSize)
        {
            return Core::BoundedText("Editor UI prepare rejected texture pixels, format or dimensions");
        }
        const auto width = static_cast<std::uint32_t>(source.Width);
        const auto height = static_cast<std::uint32_t>(source.Height);
        RHI::TextureSlice region;
        region.SetSize(width, height, 1);
        Entry *entry = nullptr;
        if (create)
        {
            if (source.TexID != ImTextureID_Invalid || source.BackendUserData != nullptr)
            {
                return Core::BoundedText("Editor UI texture create already has a backend identity");
            }
        }
        else
        {
            // 更新保持当前代. 在原像素空间校验包围矩形, 准备结果只保存该区域的紧密行.
            entry = Find(DecodeUiTexture(source.TexID));
            const auto *texture = entry ? entry->Texture() : nullptr;
            if (texture == nullptr || entry->managed != &source ||
                texture->GetDesc().width != width || texture->GetDesc().height != height)
            {
                return Core::BoundedText("Editor UI update has no matching managed texture");
            }
            const auto rect = source.UpdateRect;
            if (rect.w == 0 || rect.h == 0 || rect.x + rect.w > source.Width || rect.y + rect.h > source.Height)
            {
                return Core::BoundedText("Editor UI texture update rectangle is out of bounds");
            }
            region.SetOrigin(rect.x, rect.y).SetSize(rect.w, rect.h, 1);
        }
        const auto bytes = region.width * region.height * PixelBytes;
        // 格式和协议非法仍拒绝整批. 只有来自当前预览列表的合法请求可因额度不足而顺延.
        if (preview)
        {
            // 创建项要到复制阶段才占槽. 连同本次尚未注册的请求, 同时核对空槽和不可回绕的代号.
            const auto creates = std::ranges::count_if(uploads.items,
                [](const auto &upload) { return !upload.Updates(); });
            auto freeSlots = std::ranges::count_if(m_Entries,
                [](const auto &entry) { return !entry.id.IsValid(); });
            const auto generations = std::numeric_limits<std::uint32_t>::max() - LastTextureGeneration;
            // 整图顺延只跳过合法请求的资源分配. 在回收其它预览前分流, 留下原请求和像素供下轮重试.
            // RequestVisible 按首个空位借出矩形, 行在下次借用前填好列表指针.
            // 首项即可标识模型行, 图集是否可用则须按各行分别判断.
            // 各原因与 Preparing preview 使用相同的 16 个可见字形, 避免下次悬停增加几何上传.
            const bool modelRow = preview->modelFallbacks.front().list != nullptr;
            if (preview->deferUpload)
            {
                preview->deferred = modelRow ? "Frame upload limit" : "Preview deferred for frame upload capacity";
            }
            else if (bytes > UploadBudget - uploads.bytes)
            {
                preview->deferred = modelRow ? "Over upload budget" : "Preview upload limit";
            }
            else if (create)
            {
                // 上传和代号无法靠回收补足. 当前布局借用的图像不参与, 已发引用由原提交持有.
                if (creates < generations && (creates >= freeSlots || bytes > remainingResident))
                {
                    const auto missing = creates >= freeSlots ? std::size_t(creates - freeSlots + 1) : 0;
                    freeSlots += ReclaimIdlePreviews(previews, missing, bytes, remainingResident);
                }
                if (bytes > remainingResident)
                {
                    preview->deferred = modelRow ? "UI residency limit" : "Preview residency limit";
                }
                else if (creates >= freeSlots || creates >= generations)
                {
                    preview->deferred = modelRow ? "Texture slot limit" : "Preview identity limit";
                }
            }
            if (preview->deferred)
            {
                uploads.deferredPreviews.push_back(preview);
                return std::nullopt;
            }
        }
        if (bytes > UploadBudget - uploads.bytes || (create && bytes > remainingResident))
        {
            return Core::BoundedText("Editor UI texture upload or residency budget exceeded");
        }

        // 此阶段只封存范围. 所有像素在完成统一预留后才写入帧槽.
        auto &upload = uploads.items.emplace_back();
        upload.request = &source;
        upload.preview = preview != nullptr;
        upload.region = region;
        uploads.bytes += bytes;
        if (create)
        {
            remainingResident -= bytes;
        }
        else
        {
            upload.target = entry->texture;
            upload.retainedTarget = entry->retained;
        }
        return std::nullopt;
    }

    // 从已预留的 arena 填充像素. 更新复用原身份, 创建只安装当轮协议关联的临时 token.
    std::optional<Core::BoundedText> UiTextures::PrepareUploads(UiTextureUploads &uploads, Core::FrameArena &arena)
    {
        for (auto &upload : uploads.items)
        {
            const auto &region = upload.region;
            // 同一请求只能安装一次临时身份. 前面的上传项可能已经为它建立 token.
            if (!upload.Updates() && upload.request->TexID != ImTextureID_Invalid)
            {
                return Core::BoundedText("Editor UI texture create repeats a prepared identity");
            }
            auto pixels = arena.Allocate(upload.ByteCount(), 1);
            if (pixels.empty())
            {
                return Core::BoundedText("Editor UI texture upload exceeds the reserved frame storage");
            }
            CopyTexturePixels(*upload.request, region, reinterpret_cast<std::uint8_t *>(pixels.data()));
            upload.pixels = pixels;

            if (upload.Updates())
            {
                continue;
            }
            auto registered = Register(Entry{
                .imported = {{RHI::ResourceStates::Common, RHI::ResourceStates::Common, true}, {}},
                .managed = upload.request, .managedBytes = pixels.size(), .preview = upload.preview});
            if (const auto *error = std::get_if<Core::BoundedText>(&registered))
            {
                return *error;
            }
            upload.created = std::get<UiTextureId>(registered);
            // 临时 token 只供当前准备解析. 上传获有效提交前维持 WantCreate.
            upload.request->SetTexID(EncodeUiTexture(upload.created));
        }
        return std::nullopt;
    }

    bool UiTextures::HasManagedTexture(const ImTextureData &source) noexcept
    {
        const auto *entry = Find(DecodeUiTexture(source.TexID));
        return entry && entry->managed == &source;
    }

    std::size_t UiTextureUpload::ByteCount() const noexcept
    {
        return static_cast<std::size_t>(region.width) * region.height * PixelBytes;
    }

    // 解析前已安装全部临时身份. 本轮图声明沿同一逻辑 token 查找已复制载荷的生产版本.
    UiTextures::Sample UiTextures::FindSample(const ImDrawCmd &draw, const UiFrameBindings &bindings) noexcept
    {
        // 视口图像已为同一个原因排入可见状态. 按命令身份选用对应的占位绑定.
        // 保留输出的状态标签不改变采样, 其余失败原因才使用共享占位.
        if (&draw == bindings.viewportDraw && bindings.viewportFallback != UiFallback::None &&
            bindings.viewportFallback != UiFallback::RetainedOutput)
        {
            return {nullptr, bindings.viewportFallback};
        }
        const auto &ref = draw.TexRef;
        if (const auto *entry = Find(DecodeUiTexture(ref.GetTexID()));
            entry && (ref._TexData != nullptr ? entry->managed == ref._TexData :
                      !entry->managed || entry->managed->Status != ImTextureStatus_WantCreate))
        {
            // 临时创建只由其 ImTextureData 引用采样. 直接 token 必须在本批准备前已经发布.
            const bool matchingView = bindings.output && bindings.output->view == entry->view;
            if (!entry->view.IsValid() || (matchingView && bindings.output->role == entry->role) ||
                (entry->role == Renderer::ViewOutputRole::SurfacePreviewColor && (!bindings.output || matchingView)))
            {
                return {entry};
            }
            return {nullptr, bindings.output ? UiFallback::MissingOutput : bindings.missingView};
        }
        if (ref._TexData != nullptr)
        {
            const auto &fontTextures = ImGui::GetIO().Fonts->TexList;
            // 本帧计划创建的身份会在解析前安装. 必需字体缺失则在解析时拒绝整批.
            if (std::ranges::find(fontTextures, ref._TexData) != fontTextures.end())
            {
                return {};
            }
        }
        return {nullptr, UiFallback::InvalidIdentity};
    }

    // 普通可见 draw 才进入这里. 无效非字体引用登记共享占位, View 引用记录本轮实际消费.
    std::optional<UiTextureId> UiTextures::Resolve(const ImDrawCmd &draw, UiTextureUploads &uploads,
                                                  UiFrameBindings &bindings)
    {
        const auto sample = FindSample(draw, bindings);
        if (!sample.entry)
        {
            if (sample.fallback == UiFallback::None)
            {
                return std::nullopt;
            }
            Placeholder(uploads, sample.fallback);
            return UiTextureId{};
        }
        if (sample.entry->view.IsValid() && sample.entry->role == Renderer::ViewOutputRole::SurfacePreviewColor)
        {
            bindings.usesSurfacePreview = true;
            // 缺少诊断颜色时由合成器绘制状态标签, 共用已有字体, 不需要单独初始化占位纹理.
        }
        else
        {
            bindings.usesDiagnostic |= sample.entry->view.IsValid();
        }
        // 托管和 View 条目不能由注销入口移除, 下一次 Advance 又会先取消准备值, 只需快照外部驻留项.
        if (!sample.entry->view.IsValid() && !sample.entry->managed &&
            std::ranges::find(bindings.residents, sample.entry->id, &UiResidentSnapshot::token) ==
                bindings.residents.end())
        {
            // 准备后 registry 可被注销或复用. 原对象和导入事实属于已封存批次, 不再借用可变条目.
            bindings.residents.push_back({sample.entry->id, sample.entry->texture, sample.entry->imported,
                                          sample.entry->retained});
        }
        return sample.entry->id;
    }

    // 预留共享像素不代表已经发生解析失败. 首个真实失败单独锁存本批诊断.
    void UiTextures::Placeholder(UiTextureUploads &uploads, UiFallback reason) const
    {
        uploads.usesPlaceholder = true;
        if (!std::exchange(uploads.reportedPlaceholder, true))
        {
            if (auto *callback = m_Device.GetMessageCallback())
            {
                const char *message = "Editor UI texture identity is invalid or stale";
                if (reason == UiFallback::UploadPending)
                {
                    message = "Editor UI viewport is waiting for diagnostic upload capacity";
                }
                else if (reason != UiFallback::InvalidIdentity)
                {
                    message = "Editor UI viewport output is unavailable for this frame";
                }
                callback->Message(RHI::MessageSeverity::Warning, message);
            }
        }
    }

    /// @brief 区域更新的图值, 源为本轮紧密暂存, 目标 region 使用原图像像素坐标.
    struct UiRegionCopy
    {
        Renderer::TextureId source;
        Renderer::TextureId target;
        RHI::TextureSlice region;
    };

    // 声明全部合法候选但不设导出根. 之后的普通 draw 决定哪些上传真正存活.
    Renderer::GraphFailure UiTextures::DeclareUploads(Renderer::RenderGraph &graph, UiTextureUploads &uploads,
        FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &writes)
    {
        using namespace Renderer;
        if (uploads.usesPlaceholder)
        {
            auto target = m_RetainedPlaceholder ? graph.ImportTexture(m_RetainedPlaceholder, RHI::ResourceStates::Common)
                : m_Placeholder ? graph.ImportTexture(m_Placeholder,
                    {RHI::ResourceStates::Common, RHI::ResourceStates::Common, true})
                : graph.CreateTexture(UploadDescription(1, 1, true));
            if (const auto *error = std::get_if<GraphError>(&target))
            {
                return *error;
            }
            uploads.placeholder.texture = std::get<TextureId>(target);
            if (!m_Placeholder && !m_RetainedPlaceholder)
            {
                auto written = AddTextureUpload(graph, uploads.placeholder.texture,
                    std::as_bytes(std::span(PlaceholderPixel)), PixelBytes, writes);
                if (const auto *error = std::get_if<GraphError>(&written))
                {
                    return *error;
                }
                uploads.placeholder = std::get<GraphTextureWrite>(written);
            }
            bindings.tokens.push_back({{}, {uploads.placeholder.texture.AsReadOnly(), {}}});
        }
        for (auto &upload : uploads.items)
        {
            const auto &region = upload.region;
            auto source = graph.CreateTexture(UploadDescription(region.width, region.height, !upload.Updates()));
            if (const auto *error = std::get_if<GraphError>(&source))
            {
                return *error;
            }
            auto written = AddTextureUpload(graph, std::get<TextureId>(source), upload.pixels,
                                             region.width * PixelBytes, writes);
            if (const auto *error = std::get_if<GraphError>(&written))
            {
                return *error;
            }
            upload.written = std::get<GraphTextureWrite>(written);
            if (upload.Updates())
            {
                // 池内托管纹理用原出口的更新许可接入. 区域复制通过 Load 保留矩形外的 texel.
                auto imported = upload.retainedTarget ?
                    graph.ImportTexture(upload.retainedTarget, RHI::ResourceStates::Common, {}, true) :
                    graph.ImportTexture(upload.target, {RHI::ResourceStates::Common, RHI::ResourceStates::Common, true});
                if (const auto *error = std::get_if<GraphError>(&imported))
                {
                    return *error;
                }
                TextureId target;
                auto copied = graph.AddPass<UiRegionCopy>("UI region copy", [&](PassBuilder &builder, auto &data)
                {
                    target = builder.Write(std::get<TextureId>(imported), GraphUsage::CopyDestination,
                                           {.load = LoadOp::Load});
                    data = {upload.written.texture, target, region};
                    return builder.Read(data.source, GraphUsage::CopySource) && target.IsValid();
                }, +[](PassResources &resources, const UiRegionCopy &data, RHI::CommandList &commands) noexcept
                    -> GraphFailure
                {
                    auto *sourceTexture = resources.Resolve(data.source, GraphUsage::CopySource);
                    auto *targetTexture = resources.Resolve(data.target, GraphUsage::CopyDestination);
                    if (sourceTexture && targetTexture)
                    {
                        commands.CopyTexture(targetTexture, data.region, sourceTexture,
                            RHI::TextureSlice().SetSize(data.region.width, data.region.height, 1));
                    }
                    return std::nullopt;
                });
                if (const auto *error = std::get_if<GraphError>(&copied))
                {
                    return *error;
                }
                upload.written = {target, std::get<PassId>(copied)};
            }
            bindings.tokens.push_back({DecodeUiTexture(upload.request->TexID), {upload.written.texture.AsReadOnly(), {}}});
        }
        return std::nullopt;
    }

    // 先取本轮生产者版本, 再使用驻留快照. 其余托管和 View 条目的寿命由活动准备值的会话合同保证.
    Renderer::GraphResult<UiFrameTexture> UiTextures::ResolveGraph(Renderer::RenderGraph &graph,
        UiTextureId token, Renderer::TextureId diagnostic, Renderer::TextureId surfacePreview,
        FrameSlotUiFrameBindings &bindings,
        std::span<const UiResidentSnapshot> residents)
    {
        using namespace Renderer;
        const auto known = std::ranges::find(bindings.tokens, token, &FrameSlotUiFrameBindings::Token::token);
        if (known != bindings.tokens.end())
        {
            return known->value;
        }
        // 快照按原 token 的完整代匹配. registry 即使复用同一槽位, 本批仍导入准备时的原对象.
        const auto resident = std::ranges::find(residents, token, &UiResidentSnapshot::token);
        const auto *entry = resident == residents.end() ? Find(token) : nullptr;
        if (resident == residents.end() && !entry)
        {
            return GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Expired UI graph token")};
        }
        UiFrameTexture value{diagnostic.AsReadOnly(), {}};
        if (entry && entry->role == ViewOutputRole::SurfacePreviewColor)
        {
            if (surfacePreview.IsValid())
            {
                value.texture = surfacePreview.AsReadOnly();
            }
            else
            {
                const auto placeholder = std::ranges::find(bindings.tokens, UiTextureId{},
                                                            &FrameSlotUiFrameBindings::Token::token);
                assert(placeholder != bindings.tokens.end());
                value = placeholder->value;
            }
        }
        if (resident != residents.end() || !entry->view.IsValid())
        {
            const auto &texture = resident != residents.end() ? resident->texture : entry->texture;
            const auto &facts = resident != residents.end() ? resident->imported : entry->imported;
            const auto &retained = resident != residents.end() ? resident->retained : entry->retained;
            auto imported = retained
                ? graph.ImportTexture(retained, facts.states.final, facts.range)
                : graph.ImportTexture(texture, facts.states, facts.range);
            if (const auto *error = std::get_if<GraphError>(&imported))
            {
                return *error;
            }
            value = {std::get<TextureId>(imported).AsReadOnly(), facts.range};
            // 沿同一规范身份取得最新内容版本, 采样引用的权限保持只读.
            for (const auto &item : bindings.tokens)
            {
                if (item.value.texture.Identity() == value.texture.Identity() &&
                    item.value.texture.version > value.texture.version)
                {
                    value.texture.version = item.value.texture.version;
                }
            }
        }
        bindings.tokens.push_back({token, value});
        return value;
    }

    // 非空回执已证明整图成功, 因而存活终结 Pass 等价于本请求实际执行成功.
    // 同一票据也可包含该版本的只读出口. 创建项须取得自己声明的可更新 ShaderRead 出口和匹配的接受事实.
    // 区域更新已有长期持有, 成功回执只确认本次复制.
    // 未确认的创建撤销临时身份并归还逻辑预算.
    // 主图取消和安全图重试各持自己的 uploads. 即使 request 相同, 也只能由成功图的终结 Pass 确认.
    void UiTextures::Finish(const UiTextureUploads &uploads, const UiSubmission *submission) noexcept
    {
        for (const auto &upload : uploads.items)
        {
            const bool live = submission && Renderer::IsLivePass(submission->plan, upload.written.pass);
            auto *created = upload.created.IsValid() ? Find(upload.created) : nullptr;
            const auto *output = live && created ?
                Renderer::FindTextureExport(*submission->outputs, Renderer::TextureExport{
                    upload.written.texture, created->imported.range, Renderer::ExportUsage::ShaderRead, true}) : nullptr;
            if (live && (!created || (output && output->Get() &&
                (!output->retained || (output->retained.Accepted(submission->ticket) &&
                                       output->retained.AllowsOwnerWrite())))))
            {
                if (created)
                {
                    created->texture = output->object;
                    created->retained = output->retained;
                }
                upload.request->SetStatus(ImTextureStatus_OK);
            }
            else if (created)
            {
                upload.request->SetTexID(ImTextureID_Invalid);
                Erase(*created);
            }
        }
        if (submission && Renderer::IsLivePass(submission->plan, uploads.placeholder.pass))
        {
            const auto *output = Renderer::FindTextureExport(*submission->outputs, Renderer::TextureExport{
                uploads.placeholder.texture, {}, Renderer::ExportUsage::ShaderRead, false});
            if (output && (!output->retained || output->retained.Accepted(submission->ticket)))
            {
                m_Placeholder = output->object;
                m_RetainedPlaceholder = output->retained;
            }
        }
    }

    // 会话销毁前结束纹理协议关联. 已发工作需要的绑定和纹理由原提交包保活.
    // 按托管条目解除身份, 也能覆盖未列入 ImGui 用户纹理列表的固定图集. 此时图集成员仍然存活.
    void UiTextures::Detach() noexcept
    {
        for (auto &entry : m_Entries)
        {
            if (entry.managed != nullptr)
            {
                Destroy(*entry.managed);
            }
        }
    }
}
