#pragma once

/// @file
/// @brief 保存项目路径及各自的最近场景快捷入口. 记录本身不授权文件访问.

#include <filesystem>
#include <optional>
#include <span>
#include <vector>

#include <Core/Error.hpp>
#include <Core/ResourceIO.hpp>

namespace Physara::Editor::Detail
{
    /// @brief 一个根路径及最近使用的项目相对场景名. 列表首项最近, 文件可能已移动或失效.
    struct RecentProject
    {
        std::filesystem::path root;
        std::vector<std::filesystem::path> scenes;
        std::optional<Core::ProjectIdentity> identity; ///< 旧记录没有身份, 仅允许用户重选目录.
    };

    /// @brief 供菜单提交自持的移除意图. 只删快捷记录, 不访问对应资产.
    struct RemoveRecent
    {
        std::filesystem::path root;
        std::optional<std::filesystem::path> scene;
    };

    /// @brief 只在交互入口启用. 用户文件错误不改变已完成的文档操作.
    class RecentProjects final
    {
    public:
        /// @brief 会话接入文档时调用一次, 启用记录并加载本机列表. 仅校验格式, 不探测历史目录.
        void Load() noexcept;
        /// @brief 在项目进入或场景读写成功后更新顺序. 同址换根或更换 Assets 后从空列表开始.
        /// @pre root 是本次操作绑定的项目, scene 如有值, 已通过场景路径校验. 未启用记录时直接返回.
        void Remember(const Core::ProjectRoot &root,
                      const std::optional<std::filesystem::path> &scene = {}) noexcept;
        /// @brief 按原路径移除单个场景或整组快捷记录. 目标不存在时不执行删除.
        /// @note 原件仍不可读时, 已执行的移除及本会话后续更新仅保留在内存中.
        void Remove(const RemoveRecent &entry) noexcept;
        /// @brief 在会话线程借看列表. Load, Remember 或 Remove 都可能重新装入整份列表, 调用后须重新取得.
        [[nodiscard]] std::span<const RecentProject> Entries() const noexcept { return m_Entries; }
        /// @brief 借用本机记录的读写提示, 与场景文件回执分开显示.
        [[nodiscard]] const std::optional<Core::BoundedText> &Issue() const noexcept { return m_Issue; }

    private:
        /// @brief 尝试恢复用户记录并合入会话新增项. 读取或解析报错时保留会话列表, 暂停写回.
        void Restore() noexcept;
        /// @brief 尝试一次性替换磁盘列表. 失败时保留内存中的调整, 由 Issue 提示.
        void Save() noexcept;
        bool m_Enabled{};
        bool m_Loaded{}; ///< 恢复流程已接受磁盘列表或确认文件不存在. 写入失败时仍保留内存中的最新顺序.
        std::filesystem::path m_File;
        std::vector<RecentProject> m_Entries;
        std::optional<Core::BoundedText> m_Issue;
    };
}
