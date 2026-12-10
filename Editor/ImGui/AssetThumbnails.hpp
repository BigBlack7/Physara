#pragma once

/// @file
/// @brief 从已有固定 CPU 代准备资产预览, 由正常 UI 图上传、采样和退休.

#include <cstddef>
#include <memory>
#include <span>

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
        /// @brief 返回本帧可用的预览. 调用者应在封存前通过 Use 交接实际可见条目.
        [[nodiscard]] ImTextureData *Find(const Asset::AssetManager &assets, const BrowserAsset &source) const noexcept;
        /// @brief 只为实际可见且已加载的版本排队或提交现有图像, 然后才允许 ImGui::Render.
        void Use(UiRenderer *renderer, const Asset::AssetManager *assets, std::span<const BrowserAsset> visible);
        /// @brief 在 UI renderer 和 ImGui context 拆除前结束所有预览借用.
        void Clear(UiRenderer *renderer) noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
