#pragma once

/// @file
/// @brief 当前项目的只读预览. 按实际显示需求准备像素, 由正常 UI 图上传, 采样和退休.

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "ModelPreview.hpp"
#include "Session/AssetBrowser.hpp"

struct ImTextureData;

namespace Physara::Editor::Detail
{
    class UiRenderer;
    struct ModelIconFallback;

    /// @brief 布局交给调度器的值快照. 选中只影响优先级, 放大图与卡片有各自的显示参数.
    struct PreviewDemand
    {
        BrowserAsset asset;
        PreviewStyle style;
        bool enlarged{};
        bool selected{};
    };

    /// @brief 状态文本只借到本次布局结束. 有图时宽高取原图尺寸或模型方形画布, CPU 就绪仍可能等待上传.
    /// @note 只将图像引用交给当帧绘制列表, 不跨帧保存指针. 无图时使用类型或文字占位.
    /// modelFallback 非空时, 当前模型行在下一次请求前填入本行备用标识, Use 之后只供准备阶段读取.
    /// preparationFailed 只描述像素准备结果. 既有像素等待上传时仍可借出 image, 实际状态由 status 说明.
    struct PreviewDisplay
    {
        ImTextureData *image{};
        std::string_view status;
        std::uint32_t width{}, height{};
        std::optional<float> whiteLuminance;
        std::optional<std::size_t> ordinarySlot; ///< 普通卡片的暂定位置, 不借用可能扩容的需求数组.

        std::optional<std::uint32_t> sourceScene; ///< 来自已就绪模型, 0 也是合法编号. 预览作业仍可能失败.
        Asset::ContentRevision revision;
        ModelIconFallback *modelFallback{}; ///< 仅模型行在本次布局写入. 与 image 同属已借出的缓存项.
        bool preparationFailed{}; ///< 缓存已给出失败原因, 包括等待重试的情形. 区别于尚未取得结果.

        /// @brief 本轮所有卡片和大图收集后, 按最终准入结果核对状态. 在 Use 前读取.
        /// @pre visible 是本轮 RequestVisible 收集的同一组需求, 保持收集结束时的顺序和位置.
        /// @note 仅普通卡片可能被后来者替换. 换位后优先解释本轮名额限制, 不缩短已经借出的图像寿命.
        [[nodiscard]] std::string_view FinalStatus(std::span<const PreviewDemand> visible) const noexcept;
    };

    /// @brief 由 UI 线程串行推进. BeginFrame 后收集可见需求, Use 交接绘制引用, 切项目或退出前 Clear.
    class AssetThumbnails
    {
    public:
        /// @brief 字节计数分别覆盖缓存像素, 作业输出预留及已确认的 UI 逻辑驻留. 峰值跨项目保留.
        struct Budget
        {
            std::size_t entries{}, entryLimit{}, pending{}, jobLimit{};
            int maxEdge{};
            std::size_t pixels{}, pixelPeak{}, pixelLimit{}, reserved{}, reservedPeak{}, resultLimit{};
            std::size_t entriesPeak{}, jobsPeak{}, deferred{}, resident{};
            std::string_view pressure;
            std::size_t modelReserved{}, modelPeak{}; ///< 含取消未退的逻辑预留, 已收拢工作区的实际峰值.
            ModelPreviewWork model; ///< 最近接纳的模型作业快照, 不与后台共享可变计数.
        };

        /// @brief 当前逻辑显示字节和含取消未退的在途结果预留, 不含设备仍保有的旧提交.
        [[nodiscard]] Budget Statistics() const noexcept;
        AssetThumbnails();
        ~AssetThumbnails();
        AssetThumbnails(const AssetThumbnails &) = delete;
        AssetThumbnails &operator=(const AssetThumbnails &) = delete;

        /// @brief 移除上轮 ImGui 登记, 按已发布目录和正式版本撤销过期缓存及作业.
        /// @pre 会话已取消未结算的准备值, 不再读取上一轮绘制数据.
        /// @note 保留缓存像素时也要清空各行的备用矩形, 其列表和顶点只在原布局内有效.
        void BeginFrame(UiRenderer *renderer, const Asset::AssetManager *assets) noexcept;
        /// @brief 为可见图像收集有限需求. size 为本帧图像区域的物理像素长边.
        /// @pre 模型使用本行的导入选项, 仅在卡片中显示. 同一轮收集到 Use 之间保持登记与选择快照有效.
        /// @note visible 由本次布局独占. 即使当前只得到等待提示, 也要把收集的需求交给 Use.
        [[nodiscard]] PreviewDisplay RequestVisible(const Asset::AssetManager &assets, const AssetBrowser &browser,
            PreviewDemand demand, float size, std::vector<PreviewDemand> &visible) const;
        /// @brief 在 ImGui::Render 之前登记本轮布局借用的图像, 回收旧工作并调度缺失内容.
        /// @note 面板隐藏或窗口不可绘制时传空需求, 仍须撤销待办并取走迟到的完成包.
        void Use(UiRenderer *renderer, const Asset::AssetManager *assets, std::span<const PreviewDemand> visible);
        /// @brief 收拢后台作业并撤下缓存, 已发帧的原生引用仍按各自提交退休.
        /// @pre 旧绘制数据借用已结束, UI renderer 和 ImGui context 尚未拆除.
        void Clear(UiRenderer *renderer) noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
