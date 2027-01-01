#pragma once

/// @file
/// @brief 场景 v1 编解码与文件作业交换拥有型记录. JSON 类型留在实现中.

#include <array>
#include <filesystem>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <Core/ResourceIO.hpp>
#include <Renderer/View.hpp>

namespace Physara::Editor::Detail
{
    inline constexpr std::size_t DocumentByteLimit = 16 * 1024 * 1024;
    inline constexpr int DocumentDepthLimit = 32;
    inline constexpr std::size_t DocumentNodeLimit = 2'000'000;

    /// @brief v1 序列化值按当前 AmbientOcclusionQuality 的连续枚举索引.
    inline constexpr std::array<std::string_view, 3> DocumentAoQualities{"low", "medium", "high"};
    static_assert(DocumentAoQualities.size() == std::size_t(Renderer::AmbientOcclusionQuality::High) + 1);
    /// @brief v1 普通阴影过滤枚举. 文件中的稳定名称独立于面板标签.
    inline constexpr std::array<std::string_view, 2> DocumentShadowFilters{"hard", "pcf"};
    static_assert(DocumentShadowFilters.size() == std::size_t(Renderer::ShadowFilter::Pcf) + 1);
    /// @brief v1 接触阴影字段的稳定值. Off 写入时省略, 读取仍接受显式 off.
    inline constexpr std::array<std::string_view, 3> DocumentContactShadowQualities{"off", "low", "high"};
    static_assert(DocumentContactShadowQualities.size() == std::size_t(Renderer::ContactShadowQuality::High) + 1);
    /// @brief v1 的反射请求名称, 运行时状态不参与编码.
    inline constexpr std::array<std::string_view, 3> DocumentReflectionQualities{"off", "low", "high"};
    static_assert(DocumentReflectionQualities.size() == std::size_t(Renderer::ReflectionQuality::High) + 1);
    /// @brief v1 的 Bloom 质量名称. 关闭时有非默认参数仍保存完整请求.
    inline constexpr std::array<std::string_view, 3> DocumentBloomQualities{"off", "low", "high"};
    static_assert(DocumentBloomQualities.size() == std::size_t(Renderer::BloomQuality::High) + 1);

    /// @brief v1 的 textures 对象按材质槽寻址. 下标与 Scene 的稀疏覆盖数组一致.
    inline constexpr std::array<std::string_view, Scene::MaterialSlotCount> DocumentTextureSlots{
        "baseColor", "metallicRoughness", "normal", "occlusion", "emissive", "specular", "specularColor",
        "clearcoat", "clearcoatRoughness", "clearcoatNormal", "sheenColor", "sheenRoughness", "anisotropy",
        "iridescence", "iridescenceThickness", "transmission", "volumeThickness"};
    /// @brief 外置图像引用另存 use. 遮蔽与金属粗糙度两个槽共用同一线性数据用途.
    inline constexpr std::array<std::pair<std::string_view, Asset::ImageUse>, Scene::MaterialSlotCount - 1>
        DocumentTextureUses{{
        {"baseColor", Asset::ImageUse::BaseColor},
        {"occlusionRoughnessMetallic", Asset::ImageUse::OcclusionRoughnessMetallic},
        {"normal", Asset::ImageUse::Normal}, {"emissive", Asset::ImageUse::Emissive},
        {"specular", Asset::ImageUse::Specular}, {"specularColor", Asset::ImageUse::SpecularColor},
        {"clearcoat", Asset::ImageUse::Clearcoat}, {"clearcoatRoughness", Asset::ImageUse::ClearcoatRoughness},
        {"clearcoatNormal", Asset::ImageUse::ClearcoatNormal},
        {"sheenColor", Asset::ImageUse::SheenColor}, {"sheenRoughness", Asset::ImageUse::SheenRoughness},
        {"anisotropy", Asset::ImageUse::Anisotropy}, {"iridescence", Asset::ImageUse::Iridescence},
        {"iridescenceThickness", Asset::ImageUse::IridescenceThickness},
        {"transmission", Asset::ImageUse::Transmission}, {"volumeThickness", Asset::ImageUse::VolumeThickness}
    }};

    /// @brief 指向 entities 中实例根的未解析模型引用. scene 和摘要共同限定源节点的解释版本.
    struct ModelFileReference
    {
        std::size_t entity;
        std::filesystem::path path;
        std::uint32_t scene;
        Core::Sha256Digest version;
    };

    /// @brief 指向一个实体的源 Primitive 槽及材质纹理槽, path 始终相对项目资源根.
    struct ImageFileReference
    {
        std::size_t entity;
        std::uint32_t primitive;
        std::size_t slot;
        std::filesystem::path path;
    };

    /// @brief 可省略的场景级环境请求. Open 解析的文件路径在候选建成时由 CPU 版本接管.
    struct EnvironmentFileReference
    {
        std::filesystem::path path;
        Scene::EnvironmentSettings settings;
    };

    /// @brief 已校验格式的 v1 记录. 实体引用指向模型或覆盖图, 场景环境单独固定其源.
    struct ParsedSceneDocument
    {
        std::vector<Scene::EntityRecord> entities;
        Renderer::ViewDocumentRequests view;
        std::vector<ModelFileReference> models;
        std::vector<ImageFileReference> images;
        std::optional<EnvironmentFileReference> environment;
        std::optional<Scene::HeightFogMedium> heightFog;
    };

    /// @brief 冷路径验证文件预算, 类型, ID 和层级. 失败抛出自持的有界错误, 分配错误可传播.
    /// @param bytes 借用文件作业读取的同一份快照, 解码期间不再按路径打开文件.
    [[nodiscard]] ParsedSceneDocument DecodeSceneDocument(std::span<const std::byte> bytes, std::stop_token stop);
    /// @brief 从 Scene/View 的自持值写出 v1. 超预算或无法编码时抛出自持的有界错误.
    /// @pre entities 和 view 来自同一次保存快照. View 已校验枚举和数值, 编码时可直接索引名称表.
    /// @param environment 随保存快照持有的环境. 存在时写入源路径和创作值, 重开时解析届时的源.
    /// @param heightFog 同次保存捕获的场景介质. 有值时单独写出全部字段, 包括零消光和零高度衰减.
    [[nodiscard]] std::string EncodeSceneDocument(std::span<const Scene::EntityRecord> entities,
                                                   const Renderer::ViewDocumentRequests &view,
                                                   std::stop_token stop,
                                                   const std::optional<Scene::SceneEnvironment> &environment = {},
                                                   const std::optional<Scene::HeightFogMedium> &heightFog = {});
}
