#pragma once

/// @file
/// @brief 从已有固定 CPU 代准备资产预览, 由正常 UI 图上传, 采样和退休.

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

#include "Session/AssetBrowser.hpp"

struct ImTextureData;

namespace Physara::Editor::Detail
{
    class UiRenderer;

    class AssetThumbnails
    {
    public:
        /// @brief 展示条目和同代待办的用量. 已发 GPU 引用仍由 UI renderer 退休.
        struct Budget
        {
            std::size_t entries, entryLimit, pending, jobLimit;
            int maxEdge;
        };

        /// @brief 在 UI 线程读取缓存项和仍登记的作业数. 空像素占位也占一个缓存项.
        [[nodiscard]] Budget Statistics() const noexcept;
        AssetThumbnails();
        ~AssetThumbnails();
        AssetThumbnails(const AssetThumbnails &) = delete;
        AssetThumbnails &operator=(const AssetThumbnails &) = delete;

        /// @brief 先结束旧 drawData 的 CPU 借用, 再清理上次 UI 登记和版本失效的缓存项.
        void BeginFrame(UiRenderer *renderer, const Asset::AssetManager *assets) noexcept;
        /// @brief 对可见且已就绪的版本登记本帧需求, 命中缓存时同时返回可绘制的预览.
        /// @return 缓存图像仅供本轮 UI 借用. 未就绪, 无可用像素或名额用尽时返回空.
        /// @note 未命中也可能追加需求. 将本帧累计的 visible 原样交给 Use, 在此期间保持登记稳定.
        [[nodiscard]] ImTextureData *RequestVisible(const Asset::AssetManager &assets, BrowserAsset source,
                                                    std::vector<BrowserAsset> &visible) const;
        /// @brief 只为实际可见且已加载的版本排队或提交现有图像, 然后才允许 ImGui::Render.
        void Use(UiRenderer *renderer, const Asset::AssetManager *assets, std::span<const BrowserAsset> visible);
        /// @brief 收拢后台作业并撤下缓存纹理, 已发帧持有的原生引用仍按各自提交退休.
        /// @pre 已结束旧绘制数据的借用, UI renderer 和 ImGui context 尚未拆除.
        void Clear(UiRenderer *renderer) noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
