#pragma once

/// @file
/// @brief 编辑器的正常主视口合成. 输入封存相机、图像布局、当前 Scene 锚点与同代 Pipeline.
/// Runtime 只将合成版本交给本图 UI, View 继续拥有物理颜色.

#include <memory>

#include <Renderer/Paths/Forward.hpp>

namespace Physara::Editor
{
    class ViewportOverlay final
    {
    public:
        /// @brief 冻结参与当帧合成的锚点. 后续重组不再借用活动 Scene.
        /// @pre image 是当前 scene 的正常场景色, pipeline 来自该帧冻结的编辑合成程序.
        /// @return 可重试构图的准备值, 或相机参数及可见图标容量的拒绝原因.
        [[nodiscard]] static std::variant<ViewportOverlay, Core::BoundedText> Prepare(const Scene::Scene &scene,
            const Renderer::ViewOutput &image, std::optional<Scene::EntityHandle> selected,
            RHI::GraphicsPipelineHandle pipeline);
        ViewportOverlay(ViewportOverlay &&) noexcept;
        ViewportOverlay &operator=(ViewportOverlay &&) noexcept;
        ~ViewportOverlay();

        /// @brief 声明从当前物理版本到编辑色的单次合成. 结束图前调用者保有本值及上传载荷.
        /// @return 供 UI 采样的图内颜色版本. 失败可能已追加图节点, 重试须放弃本次声明.
        [[nodiscard]] Renderer::GraphResult<Renderer::TextureId> Declare(Renderer::RenderGraph &graph,
            const Renderer::ForwardOutput &source, std::vector<Renderer::GraphUpload> &uploads);

        /// @brief 只在正常 UI 确认实际采样此合成色后移交有序锚点.
        [[nodiscard]] std::vector<Renderer::PickIcon> TakePickIcons() noexcept;

    private:
        struct Data;
        explicit ViewportOverlay(std::unique_ptr<Data> data) noexcept;
        std::unique_ptr<Data> m_Data;
    };
}
