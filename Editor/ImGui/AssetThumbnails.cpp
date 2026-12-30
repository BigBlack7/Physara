#include "AssetThumbnails.hpp"

/// @file
/// @brief 把可见项的固定 CPU 像素缩成显示图像, 绘制与上传沿正常 ImGui 帧推进.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <variant>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>
#include <Core/Jobs.hpp>

#include "UiRenderer.hpp"

namespace Physara::Editor::Detail
{
    static constexpr int ThumbnailEdge = 64;
    static constexpr std::size_t ThumbnailEntries = 32;
    static constexpr std::size_t ThumbnailJobs = 4;

    /// @brief kind 区分 sRGB 图片, 模型基色和线性环境的 SDR 展示用途.
    struct ThumbnailKey
    {
        Asset::AssetId id;
        Asset::ContentRevision revision;
        Asset::CatalogKind kind;
        int edge = ThumbnailEdge;
        bool operator==(const ThumbnailKey &) const = default;
    };

    using ThumbnailSource = std::variant<Asset::ImageVersion, Asset::ModelVersion, Asset::EnvironmentVersion>;

    /// @brief 后台输入持有不可变 CPU 资产, 不借用浏览器选择或目录.
    struct ThumbnailInput
    {
        ThumbnailKey key;
        ThumbnailSource source;
        std::uint64_t request{};
    };

    /// @brief RGBA8 显示像素和原请求身份, 空像素留在占位路径.
    struct ThumbnailPixels
    {
        ThumbnailKey key;
        std::uint64_t request;
        int width{}, height{};
        std::vector<unsigned char> rgba;
    };

    using ThumbnailQueue = Core::JobQueue<ThumbnailInput, ThumbnailPixels>;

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

    /// @brief 从三类固定版本提取同一缓存键字段. 尚无可用版本时返回零代, 本轮不派发作业.
    [[nodiscard]] static Asset::ContentRevision Revision(const ThumbnailSource &source) noexcept
    {
        return std::visit([](const auto &record) { return record ? record->revision : Asset::ContentRevision{}; },
                          source);
    }

    /// @brief 环境预览使用单调 SDR 压缩, 然后转 sRGB, 不借用 View 曝光和环境烘焙.
    [[nodiscard]] static unsigned char RadianceByte(float value) noexcept
    {
        const float linear = value / (1.f + value);
        const float srgb = linear <= 0.0031308f ? 12.92f * linear : 1.055f * std::pow(linear, 1.f / 2.4f) - 0.055f;
        return static_cast<unsigned char>(std::clamp(std::lround(srgb * 255.f), 0L, 255L));
    }

    /// @brief 从场景实际引用的材质中选首张基色图, 缺少图像的模型保留类型占位.
    [[nodiscard]] static const Asset::Rgba8Image *ModelBaseColor(const Asset::ModelRecord &model,
                                                               std::stop_token stop) noexcept
    {
        for (const auto &node : model.nodes)
        {
            if (stop.stop_requested())
            {
                break;
            }
            if (node.mesh)
            {
                for (const auto &primitive : model.meshes[*node.mesh].primitives)
                {
                    const auto &slot = model.materials[primitive.material].slots[std::size_t(Asset::MaterialSlot::BaseColor)];
                    if (slot)
                    {
                        return &model.images[model.textures[slot->texture].image].pixels;
                    }
                }
            }
        }
        return nullptr;
    }

    /// @brief 按源比例落入预览尺寸, 在每行检查取消, 像素按最近的源采样点读取.
    static ThumbnailPixels MakeThumbnail(const ThumbnailInput &input, std::stop_token stop) noexcept
    {
        ThumbnailPixels result{input.key, input.request};
        try
        {
            const Asset::Rgba8Image *image = nullptr;
            const Asset::EnvironmentImage *environment = nullptr;
            if (const auto *source = std::get_if<Asset::ImageVersion>(&input.source))
            {
                image = &(*source)->image;
            }
            else if (const auto *model = std::get_if<Asset::ModelVersion>(&input.source))
            {
                image = ModelBaseColor(**model, stop);
            }
            else
            {
                environment = &std::get<Asset::EnvironmentVersion>(input.source)->image;
            }
            if (!image && !environment)
            {
                return result;
            }
            const auto width = image ? image->width : environment->width;
            const auto height = image ? image->height : environment->height;
            const auto longest = std::max(width, height);
            result.width = std::max(1, int(std::uint64_t(width) * input.key.edge / longest));
            result.height = std::max(1, int(std::uint64_t(height) * input.key.edge / longest));
            result.rgba.resize(std::size_t(result.width) * result.height * 4);
            for (int y = 0; y < result.height; ++y)
            {
                if (stop.stop_requested())
                {
                    result.rgba.clear();
                    break;
                }
                for (int x = 0; x < result.width; ++x)
                {
                    const auto sx = std::uint64_t(2 * x + 1) * width / (2 * result.width);
                    const auto sy = std::uint64_t(2 * y + 1) * height / (2 * result.height);
                    const auto index = sy * width + sx;
                    auto *target = result.rgba.data() + (std::size_t(y) * result.width + x) * 4;
                    if (image)
                    {
                        std::memcpy(target, image->Pixels().data() + index * 4, 4);
                    }
                    else
                    {
                        const auto *rgb = environment->Pixels().data() + index * 3;
                        target[0] = RadianceByte(rgb[0]);
                        target[1] = RadianceByte(rgb[1]);
                        target[2] = RadianceByte(rgb[2]);
                        target[3] = 255;
                    }
                }
            }
        }
        catch (const std::bad_alloc &)
        {
            result.rgba.clear();
        }
        return result;
    }

    /// @brief 在 UI 线程管理像素缓存与待办表, worker 仅通过有界结果交回像素.
    struct AssetThumbnails::State
    {
        struct Cached
        {
            ThumbnailKey key;
            std::unique_ptr<ImTextureData> image;
            bool registered = false; ///< 仅在本帧实际用于 UI 时登记到 ImGui.
        };

        struct Pending
        {
            ThumbnailKey key;
            std::uint64_t request;
            ThumbnailQueue::Id id;
        };

        std::vector<Cached> cache;
        std::vector<Pending> pending;
        std::unique_ptr<ThumbnailQueue> queue;
        std::uint64_t serial{};

        State()
        {
            cache.reserve(ThumbnailEntries);
            pending.reserve(ThumbnailJobs);
        }

        /// @brief 撤下本轮 ImGui 注册, 保留可在下次可见时复用的像素和托管代.
        static void Detach(Cached &entry) noexcept
        {
            if (entry.registered)
            {
                ImGui::UnregisterUserTexture(entry.image.get());
                entry.registered = false;
            }
        }

        /// @brief 先结束 CPU 注册, 再把托管纹理交给既有 UI/RHI 退休路径.
        static void Release(UiRenderer *renderer, Cached &entry) noexcept
        {
            Detach(entry);
            if (entry.image && renderer)
            {
                renderer->ReleaseManagedTexture(*entry.image);
            }
        }
    };

    AssetThumbnails::AssetThumbnails() : m_State(std::make_unique<State>()) {}
    AssetThumbnails::~AssetThumbnails() = default;

    AssetThumbnails::Budget AssetThumbnails::Statistics() const noexcept
    {
        return {m_State->cache.size(), ThumbnailEntries, m_State->pending.size(), ThumbnailJobs, ThumbnailEdge};
    }

    void AssetThumbnails::BeginFrame(UiRenderer *renderer, const Asset::AssetManager *assets) noexcept
    {
        std::erase_if(m_State->cache, [&](auto &entry)
        {
            if (assets && Revision(CurrentSource(*assets, entry.key.id, entry.key.kind)) == entry.key.revision)
            {
                State::Detach(entry);
                return false;
            }
            State::Release(renderer, entry);
            return true;
        });
    }

    ImTextureData *AssetThumbnails::RequestVisible(const Asset::AssetManager &assets, BrowserAsset source,
                                                   std::vector<BrowserAsset> &visible) const
    {
        if (visible.size() >= ThumbnailEntries)
        {
            return nullptr;
        }
        const auto id = AssetBrowser::Registered(assets, source);
        const ThumbnailKey key{id, Revision(CurrentSource(assets, id, source.kind)), source.kind};
        if (!key.revision.value)
        {
            return nullptr;
        }
        // 只有已发布且当前就绪的版本占用需求名额. 缓存命中也要保留需求, 供 Use 登记并避免淘汰.
        visible.push_back(std::move(source));
        const auto found = std::ranges::find(m_State->cache, key, &State::Cached::key);
        return found == m_State->cache.end() ? nullptr : found->image.get();
    }

    void AssetThumbnails::Use(UiRenderer *renderer, const Asset::AssetManager *assets,
                              std::span<const BrowserAsset> visible)
    {
        auto &state = *m_State;
        std::vector<ThumbnailInput> demands;
        if (renderer && assets)
        {
            demands.reserve(std::min(visible.size(), ThumbnailEntries));
            for (const auto &entry : visible.first(std::min(visible.size(), ThumbnailEntries)))
            {
                const auto id = AssetBrowser::Registered(*assets, entry);
                auto source = CurrentSource(*assets, id, entry.kind);
                const ThumbnailKey key{id, Revision(source), entry.kind};
                if (key.revision.value && std::ranges::find(demands, key, &ThumbnailInput::key) == demands.end())
                {
                    demands.push_back({key, std::move(source)});
                }
            }
        }
        const auto wanted = [&](const ThumbnailKey &key)
        {
            return std::ranges::find(demands, key, &ThumbnailInput::key) != demands.end();
        };
        // 只登记布局时已有的图像. 下方收取的新像素要等后续布局实际引用才进入绘制列表.
        for (auto &entry : state.cache)
        {
            if (entry.image && wanted(entry.key))
            {
                ImGui::RegisterUserTexture(entry.image.get());
                entry.registered = true;
            }
        }
        // 先按本次可见集合取消旧请求. 完成时再核对序号与版本, 防止复用槽接收迟到像素.
        if (state.queue)
        {
            std::erase_if(state.pending, [&](const auto &job)
            {
                if (!wanted(job.key))
                {
                    state.queue->Cancel(job.id);
                    return true;
                }
                return false;
            });
            while (auto pixels = state.queue->TakeCompleted())
            {
                const auto job = std::ranges::find(state.pending, pixels->request, &State::Pending::request);
                if (job == state.pending.end() || job->key != pixels->key)
                {
                    continue;
                }
                state.pending.erase(job);
                if (state.cache.size() == ThumbnailEntries)
                {
                    const auto old = std::ranges::find_if(state.cache, [&](const auto &entry) { return !wanted(entry.key); });
                    if (old == state.cache.end())
                    {
                        continue;
                    }
                    State::Release(renderer, *old);
                    state.cache.erase(old);
                }
                std::unique_ptr<ImTextureData> image;
                if (!pixels->rgba.empty())
                {
                    image = std::make_unique<ImTextureData>();
                    image->Create(ImTextureFormat_RGBA32, pixels->width, pixels->height);
                    std::memcpy(image->GetPixels(), pixels->rgba.data(), pixels->rgba.size());
                }
                state.cache.push_back({pixels->key, std::move(image)});
            }
        }
        // 有像素或类型占位的缓存都可终止同代重复解码, 尚在途的需求只占一个作业槽.
        for (auto &demand : demands)
        {
            if (state.pending.size() == ThumbnailJobs)
            {
                break;
            }
            if (std::ranges::find(state.cache, demand.key, &State::Cached::key) != state.cache.end() ||
                std::ranges::find(state.pending, demand.key, &State::Pending::key) != state.pending.end())
            {
                continue;
            }
            if (!state.queue)
            {
                state.queue = std::make_unique<ThumbnailQueue>(ThumbnailJobs, 1, MakeThumbnail);
            }
            if (!Core::AdvanceGeneration(state.serial))
            {
                break;
            }
            demand.request = state.serial;
            const auto key = demand.key;
            const auto submitted = state.queue->TrySubmit(std::make_unique<ThumbnailInput>(std::move(demand)));
            if (const auto *id = std::get_if<ThumbnailQueue::Id>(&submitted))
            {
                state.pending.push_back({key, state.serial, *id});
            }
            else
            {
                break;
            }
        }
    }

    void AssetThumbnails::Clear(UiRenderer *renderer) noexcept
    {
        auto &state = *m_State;
        state.queue.reset();
        state.pending.clear();
        for (auto &entry : state.cache)
        {
            State::Release(renderer, entry);
        }
        state.cache.clear();
    }
}
