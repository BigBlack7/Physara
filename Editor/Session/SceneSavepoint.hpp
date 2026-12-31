#pragma once

/// @file
/// @brief 单份场景文档的持久化内容. 保存点只保留创作值和文件引用, 不延长资产版本的寿命.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

#include <Core/ContentHash.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>

namespace Physara::Editor::Detail
{
    /// @brief 由 SceneDocuments 在安装候选或受理保存时预备, 仅匹配的成功结果可替换现有基线.
    /// @note 只在文档所属线程使用. 内容相等可以清除修改标记, 不能授予过期操作继续执行的资格.
    class SceneSavepoint final
    {
    public:
        /// @brief 用即将安装的 Scene 和已验证的主 View 请求建立初值, 不借用候选的存储.
        SceneSavepoint(const Scene::Scene &scene, const Renderer::ViewDocumentRequests &view);

        /// @brief 从同一次保存捕获的输入预备基线. 所有借用到构造结束为止.
        /// @pre entities 是完整的已验证快照, 稳定 ID 唯一. revision 是该快照的 Scene 文档版本.
        /// @note 两种构造都可能因分配失败而抛出异常. 调用方须在安装文档或提交文件作业前完成构造.
        SceneSavepoint(std::span<const Scene::EntityRecord> entities, const Renderer::ViewDocumentRequests &view,
                       const std::optional<Scene::SceneEnvironment> &environment,
                       const std::optional<Scene::HeightFogMedium> &heightFog, std::uint64_t revision);

        /// @brief 比较本次安装的场景及主 View. 只缓存相对本基线的 Scene 比较结果.
        /// @pre scene 仍是本保存点所属文档. 替换文档或确认保存时须整体更换保存点.
        /// @note 只读取已接受的值, 包括写入 owner 的手势预览. 取消时要恢复的首值由编辑历史另行检查.
        [[nodiscard]] bool Modified(const Scene::Scene &scene, const Renderer::ViewDocumentRequests &view) const;

    private:
        struct Model
        {
            std::filesystem::path path;
            std::uint32_t scene;
            Core::Sha256Digest version;
        };

        struct Texture
        {
            std::size_t slot;
            std::optional<std::filesystem::path> path;
            Scene::TextureOverride fields; ///< 仅保留用途, 采样和 UV 覆盖. image 始终为空.
        };

        struct Primitive
        {
            std::uint32_t slot;
            Scene::MaterialOverride material;
            std::vector<Texture> textures; ///< 按纹理槽升序, 只存实际覆盖.
        };

        /// @brief 稳定 ID 作为表键. 实例根保存模型的文件身份, 源节点经 source 引用所属实例.
        struct Entity
        {
            explicit Entity(const Scene::EntityRecord &record);
            /// @pre record 来自同一稳定 ID, 其覆盖已由 Scene 按源 Primitive 槽校验.
            [[nodiscard]] bool Matches(const Scene::EntityRecord &record) const noexcept;

            std::optional<Scene::EntityId> parent;
            Scene::EntityProperties properties;
            std::optional<Scene::SourceRef> source;
            std::optional<Model> model;
            std::vector<Primitive> overrides;
        };

        SceneSavepoint(const Renderer::ViewDocumentRequests &view,
                       const std::optional<Scene::SceneEnvironment> &environment,
                       const std::optional<Scene::HeightFogMedium> &heightFog, std::uint64_t revision);
        [[nodiscard]] bool MatchesScene(const Scene::Scene &scene) const;

        Renderer::ViewDocumentRequests m_View;
        std::unordered_map<Scene::EntityId, Entity> m_Entities;
        std::optional<std::filesystem::path> m_EnvironmentPath;
        Scene::EnvironmentSettings m_EnvironmentSettings;
        std::optional<Scene::HeightFogMedium> m_HeightFog;
        mutable std::uint64_t m_ComparedRevision; ///< 最近一次已知比较结果的 Scene 文档版本, 初值为捕获版本.
        mutable bool m_SceneChanged{}; ///< 仅对上述版本有效. 初始快照与自身相同.
    };
}
