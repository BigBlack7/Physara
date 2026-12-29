#include "ViewportOverlay.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <EditorOverlay/Bindings.hpp>

/// @file
/// @brief 用当前主 View 的显示色和透明后深度合成世界标记. 准备阶段封存锚点, 声明阶段绑定同图版本.

namespace Physara::Editor
{
    using namespace Renderer;
    namespace OverlayAbi = Shader::Generated::EditorOverlay;
    static constexpr TextureRange DepthRange{.aspect = TextureAspect::Depth};

    struct ViewportOverlay::Data
    {
        OverlayAbi::OverlayControls controls;
        ViewId view;
        Scene::SceneId scene;
        std::uint64_t content;
        CameraSnapshot camera;
        ViewImageLayout render, display;
        std::vector<OverlayAbi::OverlayIcon> icons;
        std::vector<PickIcon> pickIcons;
        RHI::GraphicsPipelineHandle pipeline;
    };

    ViewportOverlay::ViewportOverlay(std::unique_ptr<Data> data) noexcept : m_Data(std::move(data)) {}
    ViewportOverlay::ViewportOverlay(ViewportOverlay &&) noexcept = default;
    ViewportOverlay &ViewportOverlay::operator=(ViewportOverlay &&) noexcept = default;
    ViewportOverlay::~ViewportOverlay() = default;

    /// @brief ABI 的矩阵按四个列写入. 过大或非有限的投影不能送给本叠加程序.
    static bool WriteMatrix(auto &target, const std::array<double, 16> &matrix) noexcept
    {
        for (std::size_t index = 0; index < matrix.size(); ++index)
        {
            if (!(std::abs(matrix[index]) <= std::numeric_limits<float>::max()))
            {
                return false;
            }
            target[index / 4].value[index % 4] = static_cast<float>(matrix[index]);
        }
        return true;
    }

    static std::array<std::uint32_t, 4> RectValues(const ViewImageRect &rect) noexcept
    {
        return {rect.x, rect.y, rect.extent.width, rect.extent.height};
    }

    /// @brief 稳定 XY 决定锚点显示, 实际采样 Z 用于和同帧 D32 比较.
    static std::optional<OverlayAbi::OverlayIcon> IconAnchor(const CameraSnapshot &camera,
        const ViewImageRect &rect, const Scene::Pose &pose, float kind) noexcept
    {
        const auto rotation = glm::dmat3(glm::make_mat4(camera.viewFromWorld.data()));
        const auto relative = glm::make_vec3(pose.translation.data()) - glm::make_vec3(camera.worldFromView.data() + 12);
        const auto view = glm::dvec4(rotation * relative, 1.0);
        const auto stable = glm::make_mat4(camera.stableClipFromView.data()) * view;
        const auto raster = glm::make_mat4(camera.renderClipFromView.data()) * view;
        if (!(stable.w > 0 && raster.w > 0 && raster.z >= 0 && raster.z <= raster.w))
        {
            return std::nullopt;
        }
        const auto u = 0.5 + 0.5 * stable.x / stable.w;
        const auto v = 0.5 - 0.5 * stable.y / stable.w;
        if (!(u >= 0 && u < 1 && v >= 0 && v < 1))
        {
            return std::nullopt;
        }
        return OverlayAbi::OverlayIcon{{static_cast<float>(rect.x + rect.extent.width * u),
            static_cast<float>(rect.y + rect.extent.height * v), static_cast<float>(raster.z / raster.w), kind}};
    }

    std::variant<ViewportOverlay, Core::BoundedText> ViewportOverlay::Prepare(const Scene::Scene &scene,
        const ViewOutput &image, std::optional<Scene::EntityHandle> selected, RHI::GraphicsPipelineHandle pipeline)
    {
        const auto &rendered = *image.scene;
        auto data = std::make_unique<Data>();
        data->view = image.view;
        data->scene = rendered.scene;
        data->content = rendered.contentRevision;
        data->camera = rendered.camera;
        data->render = rendered.renderLayout;
        data->display = image.layout;
        data->pipeline = std::move(pipeline);
        auto &controls = data->controls;
        // 网格按十米重复. X/Z 用相机平移的双精度相位, 避免远离原点时在 Shader 中减掉大坐标.
        auto gridFromView = rendered.camera.worldFromView;
        gridFromView[12] = std::remainder(gridFromView[12], 10.0);
        gridFromView[14] = std::remainder(gridFromView[14], 10.0);
        if (!WriteMatrix(controls.gridFromView, gridFromView) ||
            !WriteMatrix(controls.viewFromStableClip, rendered.camera.viewFromStableClip) ||
            !WriteMatrix(controls.renderClipFromView, rendered.camera.renderClipFromView))
        {
            return Core::BoundedText("Editor overlay camera exceeds its finite shader representation");
        }
        controls.displayRect = RectValues(image.layout.rect);
        controls.renderRect = RectValues(rendered.renderLayout.rect);
        controls.canvas = {image.layout.outputExtent.width, image.layout.outputExtent.height, 0, 0};
        controls.jitter = {static_cast<float>(rendered.camera.jitterPixels[0]),
                           static_cast<float>(rendered.camera.jitterPixels[1]), 0, 0};

        data->icons.emplace_back(); // 第一条实例记录绘制整张合成画布.
        bool tooMany = false;
        scene.VisitEntities([&](Scene::EntityHandle entity, const Scene::EntityView &entry)
        {
            const auto &properties = entry.record.properties;
            if (tooMany || !properties.visible || (!properties.camera && !properties.light))
            {
                return;
            }
            const auto kind = ((properties.camera ? 2.f : 0.f) + (properties.light ? 1.f : 0.f)) *
                (entity == selected ? -1.f : 1.f);
            if (const auto icon = IconAnchor(rendered.camera, image.layout.rect, entry.world.pose, kind))
            {
                if (data->icons.size() > OverlayAbi::OverlayIconCapacity)
                {
                    tooMany = true;
                    return;
                }
                data->icons.push_back(*icon);
                // 身份按真实图标实例的顺序追加. 首条全屏合成实例没有对应实体.
                data->pickIcons.push_back({entity, icon->anchor});
            }
        });
        if (tooMany)
        {
            return Core::BoundedText("Editor viewport icon capacity exceeded");
        }
        return ViewportOverlay(std::move(data));
    }

    std::vector<PickIcon> ViewportOverlay::TakePickIcons() noexcept
    {
        return std::move(m_Data->pickIcons);
    }

    /// @brief 一次主视口合成的图内数据. Pipeline 由准备值保活, 各资源版本只在本次声明的图中有效.
    struct OverlayRaster
    {
        RHI::GraphicsPipeline *pipeline;
        TextureId color, depth, mask;
        BufferId controls, icons;
        ViewExtent extent;
        std::uint32_t count;
    };

    /// @brief 由 Pass 权限解析本图深度范围及显示色, 然后按实际布局建立同图 BindingSet.
    static GraphFailure BindOverlay(PassPreparation &prep, const OverlayRaster &raster)
    {
        const auto controls = prep.ReadBuffer(0, raster.controls, GraphUsage::ConstantBuffer);
        const auto color = prep.SampledTexture(1, raster.color);
        const auto depth = prep.SampledTexture(2, raster.depth, DepthRange);
        const auto mask = prep.SampledTexture(3, raster.mask);
        if (controls && color && depth && mask)
        {
            const std::array items{*controls, *color, *depth, *mask};
            static_cast<void>(prep.CreateBindingSet(*raster.pipeline->GetDesc().bindingLayouts.front(), items));
        }
        return {};
    }

    GraphResult<TextureId> ViewportOverlay::Declare(RenderGraph &graph, const ForwardOutput &source,
        std::vector<GraphUpload> &uploads)
    {
        auto &data = *m_Data;
        if (!source.composite || source.source.camera != data.camera || source.source.view != data.view ||
            source.source.scene != data.scene || source.source.contentRevision != data.content ||
            source.source.layout != data.render || source.displayLayout != data.display)
        {
            return GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Editor overlay lacks matching scene depth")};
        }
        const auto &extent = data.display.outputExtent;
        const auto target = graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = RHI::Format::SRGBA8_UNORM, .debugName = "Editor linear display overlay", .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&target))
        {
            return *error;
        }
        // 无选中覆盖时只读一次物理色并复用其纹理槽. 标志位使片元跳过遮罩取样.
        data.controls.canvas[2] = std::uint32_t(source.selectionCoverage.IsValid());
        // 上传借用本次准备的常量和图标. 撤回候选后可用同一份锚点重新声明, 图内版本随新图取得.
        const std::array<std::span<const std::byte>, 2> writes{
            std::as_bytes(std::span(&data.controls, 1)), std::as_bytes(std::span(data.icons))};
        std::array<BufferId, 2> versions{};
        for (std::size_t i = 0; i < versions.size(); ++i)
        {
            const auto buffer = graph.CreateBuffer({.byteSize = writes[i].size(),
                .debugName = i == 0 ? "Editor overlay controls" : "Editor overlay icons",
                .isVertexBuffer = i == 1, .isConstantBuffer = i == 0});
            if (const auto *error = std::get_if<GraphError>(&buffer))
            {
                return *error;
            }
            const auto upload = AddBufferUpload(graph, std::get<BufferId>(buffer), writes[i], uploads);
            if (const auto *error = std::get_if<GraphError>(&upload))
            {
                return *error;
            }
            uploads.back().source = GraphUploadSource::EditorOverlay;
            versions[i] = std::get<BufferId>(upload);
        }
        TextureId output;
        auto pass = graph.AddPass<OverlayRaster>("Editor viewport overlay", [&](PassBuilder &builder, OverlayRaster &raster)
        {
            const auto color = source.display.Color();
            raster = {data.pipeline.Get(), color, source.composite->depth,
                source.selectionCoverage.IsValid() ? source.selectionCoverage : color,
                versions[0], versions[1], extent, static_cast<std::uint32_t>(data.icons.size())};
            output = builder.Write(std::get<TextureId>(target), GraphUsage::ColorAttachment,
                {.load = LoadOp::Clear, .clearValue = RHI::Color(0.f)});
            return output.IsValid() && builder.Read(raster.controls, GraphUsage::ConstantBuffer) &&
                builder.Read(raster.icons, GraphUsage::VertexBuffer) && builder.Read(raster.color, GraphUsage::Sampled) &&
                builder.Read(raster.depth, GraphUsage::Sampled, DepthRange) &&
                (raster.mask == raster.color || builder.Read(raster.mask, GraphUsage::Sampled));
        }, +[](PassResources &resources, const OverlayRaster &raster, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            auto *icons = resources.Resolve(raster.icons, GraphUsage::VertexBuffer);
            if (!icons)
            {
                return {};
            }
            RHI::GraphicsState state;
            state.SetPipeline(raster.pipeline).SetFramebuffer(resources.Framebuffer())
                .AddBindingSet(resources.BindingSet(0)).AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(icons));
            state.viewport.AddViewportAndScissorRect(RHI::Viewport(float(raster.extent.width), float(raster.extent.height)));
            // 只有存活的叠加 Pass 经过此处. 记录实际绑定的程序, 成功使用仍由主路提交和交换确认.
            resources.SetGraphicsState(commands, state);
            commands.Draw(RHI::DrawArguments().SetVertexCount(6).SetInstanceCount(raster.count));
            return {};
        }, BindOverlay);
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return output;
    }
}
