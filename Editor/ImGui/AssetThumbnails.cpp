#include "AssetThumbnails.hpp"

/// @file
/// @brief 合并可见需求. UI 线程选择不可变来源并裁决发布, 单个 worker 过滤图像或绘制模型.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <new>
#include <variant>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>
#include <Core/Jobs.hpp>

#include "UiRenderer.hpp"

namespace Physara::Editor::Detail
{
    static constexpr std::size_t ThumbnailEntries = 32;
    static constexpr std::string_view VisibleLimit = "Visible preview limit. Select a file for priority.";
    static constexpr std::size_t ThumbnailJobs = 4;
    static constexpr std::size_t PixelLimit = 12 * 1024 * 1024;
    static constexpr std::size_t ResultLimit = 5 * 1024 * 1024;

    // 登记内的内容代用于匹配发布. 模型另存解析出的 scene 和含依赖的指纹, 未登记图片的指纹随结果返回.
    struct ThumbnailVersion
    {
        Asset::ContentRevision revision;
        std::uint32_t scene{};
        Core::Sha256Digest source{};
        bool operator==(const ThumbnailVersion &) const = default;
    };

    // asset.scene 是请求选项, 默认和显式编号即使解析到同一 scene 也各自匹配登记. 换项目时整体清空.
    struct ThumbnailKey
    {
        BrowserAsset asset;
        Asset::AssetId id;
        ThumbnailVersion version;
        PreviewStyle style;
        bool enlarged{};
        bool operator==(const ThumbnailKey &) const = default;
    };

    using ThumbnailSource = std::variant<Asset::ImageVersion, Asset::ModelVersion, Asset::EnvironmentVersion>;

    // 作业持有固定版本或独立读取器和目录项. 两条路径都不回访 UI 线程的资产服务.
    struct ThumbnailInput
    {
        std::shared_ptr<const ThumbnailKey> key;
        std::uint64_t request{};
        ThumbnailSource source;
        std::optional<Asset::PreviewReader> reader;
        Asset::CatalogEntry file;
    };

    struct ThumbnailResult
    {
        std::shared_ptr<const ThumbnailKey> key;
        std::uint64_t request;
        PreviewPixels pixels;
        std::optional<Core::Sha256Digest> fingerprint;
        Core::BoundedText reason;
        ModelPreviewWork model;
        bool retry{};
    };

    using ThumbnailQueue = Core::JobQueue<ThumbnailInput, ThumbnailResult>;

    /// @brief 请求必须仍在当前登记内且已就绪, 刷新期间此前的发布代不再产生预览需求.
    [[nodiscard]] static ThumbnailSource CurrentSource(const Asset::AssetManager &assets, Asset::AssetId id,
                                                       Asset::CatalogKind kind) noexcept
    {
        const auto ready = [](auto status)
        {
            return status.state == Asset::AssetState::CpuReady ? status.published : decltype(status.published){};
        };
        switch (kind)
        {
        case Asset::CatalogKind::Model: return ready(assets.StatusModel(id));
        case Asset::CatalogKind::Environment: return ready(assets.StatusEnvironment(id));
        case Asset::CatalogKind::Image: break;
        }
        return ready(assets.Status(id));
    }

    // 模型还须匹配实际解析的源 scene 与含依赖的指纹. 只复制已发布字段, 不重新读文件或散列.
    [[nodiscard]] static ThumbnailVersion Version(const ThumbnailSource &source) noexcept
    {
        if (const auto *model = std::get_if<Asset::ModelVersion>(&source); model && *model)
        {
            return {(*model)->revision, (*model)->sourceScene, (*model)->sourceVersion};
        }
        return std::visit([](const auto &record)
        {
            return record ? ThumbnailVersion{record->revision} : ThumbnailVersion{};
        }, source);
    }

    // worker 只交付缩放后的像素或有界原因. 未登记来源的整图随读取结果释放, 取消资格由 UI 线程裁决.
    static ThumbnailResult MakeThumbnail(const ThumbnailInput &input, std::stop_token stop) noexcept
    {
        ThumbnailResult result{input.key, input.request};
        const auto style = input.key->style;
        try
        {
            if (input.reader)
            {
                auto read = input.reader->Read(input.file, stop);
                if (const auto *failure = std::get_if<Asset::AssetFailure>(&read))
                {
                    result.reason = failure->description;
                }
                else if (const auto *image = std::get_if<Asset::PreviewImage>(&read))
                {
                    result.fingerprint = image->fingerprint;
                    result.pixels = std::visit([&](const auto &source) { return FilterPreview(source, style, stop); },
                                               image->pixels);
                }
            }
            else if (const auto *image = std::get_if<Asset::ImageVersion>(&input.source))
            {
                result.pixels = FilterPreview((*image)->image, style, stop);
            }
            else if (const auto *model = std::get_if<Asset::ModelVersion>(&input.source))
            {
                result.pixels = RenderModelPreview(**model, style.edge, result.model, stop);
                if (!result.model.failure.empty())
                {
                    result.reason.Assign(result.model.failure);
                }
            }
            else
            {
                result.pixels = FilterPreview(std::get<Asset::EnvironmentVersion>(input.source)->image, style, stop);
            }
        }
        catch (const std::bad_alloc &)
        {
            result.reason.Assign("Not enough memory for preview. Retrying...");
            result.retry = true;
        }
        return result;
    }

    // 有登记但尚未就绪时保留 id 和零版本. 这与可用只读入口的未登记来源有不同的准入条件.
    static ThumbnailKey ResolveThumbnail(const Asset::AssetManager &assets, const PreviewDemand &demand)
    {
        const auto id = AssetBrowser::Registered(assets, demand.asset);
        return {demand.asset, id, id.IsValid() ? Version(CurrentSource(assets, id, demand.asset.kind)) :
            ThumbnailVersion{}, demand.style, demand.enlarged};
    }

    // 固定 ImGui 的 Create 在返回前就会清零分配结果. 先取得完整存储, 再交给初构图像配对释放.
    // 图像滤波和模型绘制都交付紧密 RGBA8, 首传覆盖全图, 不登记局部更新.
    // 任一分配返回空指针时都不交付图像. 作业像素仍归完成包, 发布方可仅缓存失败原因.
    [[nodiscard]] static std::unique_ptr<UiPreviewTexture> MakeDisplayCopy(const PreviewPixels &pixels)
    {
        std::unique_ptr<UiPreviewTexture> texture(new (std::nothrow) UiPreviewTexture{});
        if (!texture)
        {
            return {};
        }
        auto *data = static_cast<unsigned char *>(ImGui::MemAlloc(pixels.rgba.size()));
        if (!data)
        {
            return {};
        }
        std::memcpy(data, pixels.rgba.data(), pixels.rgba.size());
        auto &image = texture->image;
        image.Format = ImTextureFormat_RGBA32;
        image.Width = pixels.width;
        image.Height = pixels.height;
        image.BytesPerPixel = 4;
        image.Pixels = data;
        image.UpdateRect = {0xffff, 0xffff, 0, 0};
        image.SetStatus(ImTextureStatus_WantCreate);
        return texture;
    }

    struct AssetThumbnails::State
    {
        // 缓存项会随容器整理而移动. 纹理单独分配, 保持绘制命令和托管表借用的地址稳定.
        struct Cached
        {
            ThumbnailKey key;
            std::optional<Core::Sha256Digest> fingerprint;
            Core::BoundedText reason;
            std::uint32_t width{}, height{};
            std::optional<float> white;
            std::unique_ptr<UiPreviewTexture> texture;
            bool held{};       ///< 本轮需求命中或已借出绘制指针, 普通淘汰不能复用该项.
            bool registered{}; ///< 已加入本帧 ImGui 用户纹理列表, 与设备是否接受上传无关.
            bool stale{};      ///< 不再交给下一轮布局. 若本轮仍在用, 保留到绘制借用结束.
            unsigned retryFrames{}; ///< 作业或显示副本分配失败后的剩余帧数, 零表示没有定时重试.

            [[nodiscard]] std::size_t Bytes() const noexcept
            {
                return texture ? std::size_t(texture->image.GetSizeInBytes()) : 0;
            }

            // 脱离 ImGui 的逐帧用户列表后仍能命中缓存, 已接受的逻辑身份也可复用.
            void Detach() noexcept
            {
                if (registered)
                {
                    ImGui::UnregisterUserTexture(&texture->image);
                    registered = false;
                }
            }

            // 永久移除前再解除托管表关联. 已提交的图和设备包继续保有各自的原生资源.
            void Release(UiRenderer *renderer) noexcept
            {
                Detach();
                if (texture && renderer)
                {
                    renderer->ReleaseManagedTexture(texture->image);
                }
            }
        };

        // 排队取消立即销毁输入. 运行取消仍有输入或完成包, 弱引用消失后才可退还预留量.
        struct Pending
        {
            std::weak_ptr<const ThumbnailKey> key;
            std::uint64_t request;
            ThumbnailQueue::Id id;
            bool cancelled{};
        };

        std::vector<Cached> cache;
        std::vector<Pending> pending;
        std::unique_ptr<ThumbnailQueue> queue;
        std::shared_ptr<const Asset::CatalogSnapshot> catalog;
        std::array<UiPreviewTexture *, ThumbnailEntries> borrowed{};
        std::uint64_t serial{};
        std::string_view visiblePressure;
        Budget budget{.entryLimit = ThumbnailEntries, .jobLimit = ThumbnailJobs, .maxEdge = 1024,
                      .pixelLimit = PixelLimit, .resultLimit = ResultLimit};

        State()
        {
            cache.reserve(ThumbnailEntries);
            pending.reserve(ThumbnailJobs);
        }

        // 在途结果按档位的正方形上界预留. 缓存至多一张 1024 大图及其余 256 卡片, 总量在像素额度内.
        // 失败项只占条目. 模型工作区另按单作业上界预留, 不在 UI 线程读取正在使用的数组.
        void Measure() noexcept
        {
            budget.modelReserved = 0;
            budget.entries = cache.size();
            budget.pending = pending.size();
            budget.pixels = budget.reserved = budget.resident = budget.deferred = 0;
            for (const auto &entry : cache)
            {
                budget.pixels += entry.Bytes();
                if (entry.texture && entry.texture->image.Status == ImTextureStatus_OK)
                {
                    budget.resident += entry.Bytes();
                }
                if (entry.texture && entry.texture->deferred)
                {
                    ++budget.deferred;
                }
            }
            for (const auto &job : pending)
            {
                if (const auto key = job.key.lock())
                {
                    if (key->style.use == PreviewUse::Model)
                    {
                        budget.modelReserved = ModelPreviewWork::WorkspaceLimit;
                    }
                    budget.reserved += std::size_t(key->style.edge) * key->style.edge * 4;
                }
            }
            budget.pixelPeak = std::max(budget.pixelPeak, budget.pixels);
            budget.reservedPeak = std::max(budget.reservedPeak, budget.reserved);
            budget.entriesPeak = std::max(budget.entriesPeak, budget.entries);
            budget.jobsPeak = std::max(budget.jobsPeak, budget.pending);
        }

        // 只接纳本轮仍需要的完成包. 只读图片的指纹变化也会淘汰同源其它尺寸, 已登记给本帧的图延后撤下.
        void Publish(ThumbnailResult &result, UiRenderer &renderer)
        {
            const auto &key = *result.key;
            for (auto &entry : cache)
            {
                if ((key.enlarged && entry.key.enlarged) ||
                    (entry.key.asset == key.asset && entry.fingerprint != result.fingerprint))
                {
                    entry.stale = true;
                }
            }
            std::erase_if(cache, [&](Cached &entry)
            {
                if (entry.stale && !entry.registered)
                {
                    entry.Release(&renderer);
                    return true;
                }
                return false;
            });
            if (cache.size() == ThumbnailEntries)
            {
                const auto old = std::ranges::find(cache, false, &Cached::held);
                if (old == cache.end())
                {
                    budget.pressure = "All preview slots visible";
                    return;
                }
                old->Release(&renderer);
                cache.erase(old);
            }
            const auto &pixels = result.pixels;
            Cached item{key, result.fingerprint, result.reason, pixels.sourceWidth, pixels.sourceHeight,
                        pixels.whiteLuminance};
            if (key.style.use == PreviewUse::Model)
            {
                budget.model = result.model;
                if (result.retry)
                {
                    budget.model.failure = "Model workspace allocation failed";
                }
            }
            if (result.retry)
            {
                item.retryFrames = 30;
            }
            if (!pixels.rgba.empty())
            {
                item.texture = MakeDisplayCopy(pixels);
                if (!item.texture)
                {
                    // 只缓存原因, 不扣留作业像素. 延迟过后仍可见的需求才会重新取样.
                    item.reason.Assign("Preview allocation failed. Retrying...");
                    item.retryFrames = 30;
                }
            }
            cache.push_back(std::move(item));
        }
    };

    AssetThumbnails::AssetThumbnails() : m_State(std::make_unique<State>()) {}
    AssetThumbnails::~AssetThumbnails() = default;

    AssetThumbnails::Budget AssetThumbnails::Statistics() const noexcept
    {
        return m_State->budget;
    }

    void AssetThumbnails::BeginFrame(UiRenderer *renderer, const Asset::AssetManager *assets) noexcept
    {
        auto &state = *m_State;
        if (renderer)
        {
            renderer->SetAssetPreviews({});
        }
        state.visiblePressure = {};
        const auto catalog = assets ? assets->Catalog().published : nullptr;
        // 扫描开始, 取消或失败时仍可能借读上一快照. 只有发布新快照才让未登记项重新取证.
        const bool refresh = catalog != state.catalog;
        state.catalog = catalog;
        const auto current = [&](const ThumbnailKey &key)
        {
            if (!assets || !catalog || !catalog->FindExact(key.asset.path))
            {
                return false;
            }
            const auto id = AssetBrowser::Registered(*assets, key.asset);
            return key.id == id && (id.IsValid() ?
                Version(CurrentSource(*assets, id, key.asset.kind)) == key.version : !refresh);
        };
        for (auto &job : state.pending)
        {
            if (const auto key = job.key.lock(); key && !job.cancelled && !current(*key))
            {
                job.cancelled = true;
                state.queue->Cancel(job.id);
            }
        }
        std::erase_if(state.cache, [&](State::Cached &entry)
        {
            // 隐藏期间也推进倒计时. 到期只撤掉失败项, 是否重读由 Use 收到的实际需求决定.
            if (entry.stale || !current(entry.key) || (entry.retryFrames && --entry.retryFrames == 0))
            {
                entry.Release(renderer);
                return true;
            }
            entry.Detach();
            if (entry.texture)
            {
                // 像素可以复用, 上轮绘制列表和顶点位置不能复用. 此时旧准备值已结算或取消.
                entry.texture->modelFallbacks = {};
            }
            entry.held = false;
            return false;
        });
        state.Measure();
    }

    std::string_view PreviewDisplay::FinalStatus(std::span<const PreviewDemand> visible) const noexcept
    {
        // 收集只会追加需求或将普通项原位替换为优先项, 不对数组排序. 没有暂定位置的拒绝保留原原因.
        if (ordinarySlot && (*ordinarySlot >= visible.size() || visible[*ordinarySlot].selected ||
                             visible[*ordinarySlot].enlarged))
        {
            return VisibleLimit;
        }
        return status;
    }

    PreviewDisplay AssetThumbnails::RequestVisible(const Asset::AssetManager &assets, const AssetBrowser &browser,
        PreviewDemand demand, float size, std::vector<PreviewDemand> &visible) const
    {
        auto &state = *m_State;
        auto &style = demand.style;
        const bool model = demand.asset.kind == Asset::CatalogKind::Model;
        if (model)
        {
            style = {PreviewUse::Model};
        }
        else if (demand.asset.kind == Asset::CatalogKind::Environment)
        {
            style.use = PreviewUse::Panorama;
        }
        style.edge = demand.enlarged && !model ? (size <= 512.f ? 512 : 1024) :
                     (size <= 64.f ? 64 : size <= 128.f ? 128 : 256);
        const auto key = ResolveThumbnail(assets, demand);
        // 其它消费者可能已把卸载的模型重新登记为就绪. 先核对用户意图, 被阻止的行不挤占可见名额.
        if (const auto *reason = browser.PreviewBlock(demand.asset, key.id))
        {
            return {nullptr, reason};
        }
        // 编号来自源场景列表时, 同一路径的旧登记可能仍指向重排前的另一项.
        if (model && demand.asset.inspected && key.version.revision.value)
        {
            const auto record = assets.StatusModel(key.id).published;
            if (!record || record->inputFiles.empty() ||
                record->inputFiles.front().fingerprint != *demand.asset.inspected)
            {
                return {nullptr, "Source scenes changed. Refresh and choose again."};
            }
        }
        if (model && !key.version.revision.value)
        {
            switch (assets.StatusModel(key.id).state)
            {
            case Asset::AssetState::Loading: return {nullptr, "Loading model"};
            case Asset::AssetState::Failed: return {nullptr, "Load failed. Select to see Registered."};
            case Asset::AssetState::Cancelled: return {nullptr, "Model load cancelled. Use Load."};
            default: return {nullptr, "Model unloaded. Select a source scene and use Load."};
            }
        }
        if (!key.version.revision.value && key.id.IsValid())
        {
            return {nullptr, "See registered load status"};
        }
        PreviewDisplay display;
        if (model)
        {
            display.sourceScene = key.version.scene;
            display.revision = key.version.revision;
        }
        // 选择可能在最后一行. 已借给本帧的纹理不允许因较晚出现的高优先级需求被换出.
        if (visible.size() >= ThumbnailEntries)
        {
            state.visiblePressure = VisibleLimit;
            const auto lower = std::find_if(visible.rbegin(), visible.rend(), [](const PreviewDemand &other)
            {
                return !other.selected && !other.enlarged;
            });
            if ((!demand.selected && !demand.enlarged) || lower == visible.rend())
            {
                return {nullptr, state.visiblePressure};
            }
            // 这里只替换待调度的值. 前面卡片已取得的绘制指针仍由 held 保护到本轮结束.
            *lower = std::move(demand);
        }
        else
        {
            if (!demand.selected && !demand.enlarged)
            {
                display.ordinarySlot = visible.size();
            }
            visible.push_back(std::move(demand));
        }
        const auto item = std::ranges::find(state.cache, key, &State::Cached::key);
        if (item == state.cache.end())
        {
            // 首次排队与在途请求都尚无可展示的结果. 只有命中带失败原因的缓存项才改用诊断提示.
            display.status = "Preparing preview";
            return display;
        }
        if (!item->texture)
        {
            // 失败正文借自缓存项. Use 发布完成包时可移动或移除该项, 延后显示也须在此之前读完.
            display.status = item->reason.View();
            display.preparationFailed = true;
            return display;
        }
        item->held = true;
        const auto &texture = *item->texture;
        // 本帧上传尚未规划. 这里只能说明最近已知的顺延原因或确认状态, 不能由借到的指针推断上传成功.
        // 模型悬停已有来源和用途行. 当前字体下准备, 上传和成功各用 16 个可见字形.
        // 改动这些提示时也要核对 UiTextures 中的顺延原因, 文字的顶点和索引同样占用整图额度.
        display.status = texture.deferred ? texture.deferred :
            texture.image.Status != ImTextureStatus_OK ? "Uploading preview" :
            model ? "3D preview is ready" :
            key.id.IsValid() ? "Loaded version" : "Preview only / Unloaded";
        // 备用图块跟随已借出的图像, 不随可见名额换位. 普通图片和 EXR 沿用各自的文字退路.
        // 行提交时写入 list, 下一个窗口借同一键也不会覆盖前一份矩形.
        if (model)
        {
            auto &rows = item->texture->modelFallbacks;
            const auto row = std::ranges::find(rows, nullptr, &ModelIconFallback::list);
            if (row == rows.end())
            {
                display.status = VisibleLimit;
                return display;
            }
            display.modelFallback = &*row;
        }
        display.image = &item->texture->image;
        display.width = item->width;
        display.height = item->height;
        display.whiteLuminance = item->white;
        return display;
    }

    void AssetThumbnails::Use(UiRenderer *renderer, const Asset::AssetManager *assets,
                              std::span<const PreviewDemand> visible)
    {
        auto &state = *m_State;
        state.budget.pressure = state.visiblePressure;
        std::vector<ThumbnailKey> demands;
        if (renderer && assets && !visible.empty())
        {
            demands.reserve(visible.size());
            // 先大图, 再选中卡片, 其它沿可见顺序. 卡片可与大图使用同一来源的不同显示解释.
            for (const int priority : {2, 1, 0})
            {
                for (const auto &item : visible)
                {
                    if ((item.enlarged ? 2 : item.selected ? 1 : 0) == priority)
                    {
                        auto key = ResolveThumbnail(*assets, item);
                        if (std::ranges::find(demands, key) == demands.end())
                        {
                            demands.push_back(std::move(key));
                        }
                    }
                }
            }
        }
        const auto wanted = [&](const ThumbnailKey &key)
        {
            return std::ranges::find(demands, key) != demands.end();
        };
        // 先保护布局已引用的图像, 再发布刚完成的结果. 新图最早由下一轮布局借用.
        std::size_t count = 0;
        // 两轮登记的对象都来自同一个有界缓存. 第二轮跳过已登记项, 每张图最多占一个借用位置.
        const auto borrow = [&](State::Cached &entry)
        {
            // 一轮布局只借出一次. 在这里解除旧标记, 同帧重建不会再次借出并抢回已让出的额度.
            entry.texture->deferUpload = false;
            ImGui::RegisterUserTexture(&entry.texture->image);
            entry.registered = true;
            state.borrowed[count++] = entry.texture.get();
        };
        for (const auto &key : demands)
        {
            const auto item = std::ranges::find(state.cache, key, &State::Cached::key);
            if (item != state.cache.end())
            {
                item->held = true;
                if (item->texture)
                {
                    borrow(*item);
                }
            }
        }
        for (auto &entry : state.cache)
        {
            // 被后到的选中项或大图替换的需求可能已有绘制指针. 登记到本帧结束, 下次布局前再让出槽位.
            if (entry.held && !entry.registered && entry.texture && !demands.empty())
            {
                borrow(entry);
                entry.stale = true;
            }
            else if (!entry.held && entry.texture)
            {
                // 本轮没有使用这张图. 重显时不再报告隐藏前的临时压力.
                entry.texture->deferred = nullptr;
            }
        }
        if (renderer)
        {
            renderer->SetAssetPreviews({state.borrowed.data(), count});
        }
        if (state.queue)
        {
            for (auto &job : state.pending)
            {
                if (const auto key = job.key.lock(); key && !job.cancelled && !wanted(*key))
                {
                    job.cancelled = true;
                    state.queue->Cancel(job.id);
                }
            }
            // Cancel 不会移除已经完成的包. 请求号与键对象都须匹配, 同一路径重新滚入也不能接手旧包.
            while (auto result = state.queue->TakeCompleted())
            {
                // 取消前已经分配的空间也计入峰值. 最近一次模型结果只在 Publish 接纳时更新.
                state.budget.modelPeak = std::max(state.budget.modelPeak, result->model.bytes);
                const auto job = std::ranges::find(state.pending, result->request, &State::Pending::request);
                if (job != state.pending.end() && !job->cancelled && job->key.lock() == result->key &&
                    renderer && wanted(*result->key))
                {
                    state.Publish(*result, *renderer);
                }
            }
            std::erase_if(state.pending, [](const auto &job) { return job.key.expired(); });
        }
        state.Measure();
        if (!renderer || !assets)
        {
            return;
        }
        for (const auto &key : demands)
        {
            if (std::ranges::find(state.cache, key, &State::Cached::key) != state.cache.end())
            {
                continue;
            }
            if (state.pending.size() == ThumbnailJobs)
            {
                state.budget.pressure = "Preview queue full";
                break;
            }
            // 取消未退的模型仍持有读者与工作区. 跳过其余模型, 留出图像和 EXR 的调度机会.
            if (key.style.use == PreviewUse::Model && state.budget.modelReserved)
            {
                state.budget.pressure = "Model preview worker busy";
                continue;
            }
            // 同源的不同尺寸串行取样, 大图全局只留一个在制结果. 被取消的旧作业也要等到真正退出.
            if (std::ranges::any_of(state.pending, [&](const auto &job)
                {
                    const auto active = job.key.lock();
                    return active && ((active->enlarged && key.enlarged) || active->asset == key.asset);
                }))
            {
                continue;
            }
            if (std::size_t(key.style.edge) * key.style.edge * 4 > ResultLimit - state.budget.reserved)
            {
                state.budget.pressure = "Preview result limit";
                continue;
            }
            auto input = std::make_unique<ThumbnailInput>();
            if (key.id.IsValid())
            {
                input->source = CurrentSource(*assets, key.id, key.asset.kind);
                if (!key.version.revision.value || Version(input->source) != key.version)
                {
                    continue;
                }
            }
            else
            {
                const auto *file = state.catalog ? state.catalog->FindExact(key.asset.path) : nullptr;
                if (!file || file->kind != key.asset.kind || file->kind == Asset::CatalogKind::Model)
                {
                    continue;
                }
                input->reader = assets->PreviewSource();
                input->file = *file;
            }
            if (!state.queue)
            {
                state.queue = std::make_unique<ThumbnailQueue>(ThumbnailJobs, 1, MakeThumbnail);
            }
            if (!Core::AdvanceGeneration(state.serial))
            {
                state.budget.pressure = "Preview request identity exhausted";
                break;
            }
            input->request = state.serial;
            const auto identity = std::make_shared<const ThumbnailKey>(key);
            input->key = identity;
            const auto submitted = state.queue->TrySubmit(std::move(input));
            if (const auto *id = std::get_if<ThumbnailQueue::Id>(&submitted))
            {
                state.pending.push_back({identity, state.serial, *id});
                state.Measure();
            }
            else
            {
                state.budget.pressure = "Preview queue unavailable";
                break;
            }
        }
    }

    void AssetThumbnails::Clear(UiRenderer *renderer) noexcept
    {
        if (renderer)
        {
            renderer->SetAssetPreviews({});
        }
        // 队列析构会取消并等待 worker. 先收拢独立读取和固定版本, 再清除记录和当前项目的 UI 引用.
        m_State->queue.reset();
        m_State->pending.clear();
        m_State->catalog.reset();
        for (auto &entry : m_State->cache)
        {
            entry.Release(renderer);
        }
        m_State->cache.clear();
        m_State->budget.pressure = {};
        m_State->budget.model = {};
        m_State->Measure();
    }
}
