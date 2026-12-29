#include "RecentProjects.hpp"

/// @file
/// @brief 历史仅提供用户主动重开的参数. 读记录时不探测旧项目, 实际选择后重新确认物理范围.

#include <algorithm>
#include <exception>
#include <fstream>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

#include "SceneDocumentTypes.hpp"
#include "UserSettings.hpp"

namespace Physara::Editor::Detail
{
    static constexpr std::size_t RecentLimit = 8;
    static constexpr std::size_t RecentByteLimit = 1024 * 1024;

    // 只转换有界的 JSON 字符串. 根目录和相对场景名在调用处分别校验, 类型错误交给加载边界.
    static std::filesystem::path ReadPath(const nlohmann::json &value)
    {
        const auto &text = value.get_ref<const std::string &>();
        if (text.size() > 128 * 1024 || text.find('\0') != text.npos)
        {
            return {};
        }
        return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t *>(text.data()), text.size()))
            .make_preferred();
    }

    // 磁盘统一写 UTF-8 和正斜杠, 不写入菜单的缺字转义或缩略文字.
    static std::string PathText(const std::filesystem::path &path)
    {
        const auto text = path.generic_u8string();
        return {reinterpret_cast<const char *>(text.data()), text.size()};
    }

    // 此处检查非空路径和四个无符号整数, 不访问历史目录. 是否属于当前项目由实际打开的根比对.
    static Core::ProjectIdentity ReadIdentity(const nlohmann::json &value)
    {
        Core::ProjectIdentity identity;
        identity.physical = ReadPath(value.at("physical")).native();
        const auto &ids = value.at("directories");
        if (identity.physical.empty() || !ids.is_array() || ids.size() != identity.directories.size())
        {
            throw Core::BoundedText("Invalid project identity");
        }
        for (std::size_t i = 0; i < ids.size(); ++i)
        {
            if (!ids[i].is_number_unsigned())
            {
                throw Core::BoundedText("Invalid project directory identity");
            }
            identity.directories[i] = ids[i].get<std::uint64_t>();
        }
        return identity;
    }

    // 传入项来自已确认的项目根. 同路径的旧项让出位置, 只有身份相同才沿用其场景.
    // 这里只限制单个项目的场景数. 调用方决定何时裁剪项目列表.
    static void Promote(std::vector<RecentProject> &entries, RecentProject entry)
    {
        const auto same = std::ranges::find(entries, entry.identity, &RecentProject::identity);
        if (same != entries.end())
        {
            // 传入项可能已包含读取失败期间登记的多个场景. 优先保留其顺序, 其余位置按原顺序补入未重复的旧场景.
            for (const auto &scene : same->scenes)
            {
                if (entry.scenes.size() == RecentLimit)
                {
                    break;
                }
                if (std::ranges::find(entry.scenes, scene) == entry.scenes.end())
                {
                    entry.scenes.push_back(scene);
                }
            }
        }
        entries.reserve(RecentLimit + 1);
        std::erase_if(entries, [&](const auto &old)
        {
            return old.root == entry.root || old.identity == entry.identity;
        });
        entries.insert(entries.begin(), std::move(entry));
    }

    // 一次登记或一整批恢复完成后才确定最终顺序. 中途裁剪会使仍待前移的项目丢失原有场景.
    static void TrimProjects(std::vector<RecentProject> &entries)
    {
        if (entries.size() > RecentLimit)
        {
            entries.resize(RecentLimit);
        }
    }

    void RecentProjects::Load() noexcept
    {
        m_Enabled = true;
        try
        {
            m_File = UserSettingsPath(L"RecentProjects.json");
        }
        catch (const std::exception &)
        {
            // 无法定位用户目录时保留会话内入口.
        }
        Restore();
    }

    void RecentProjects::Restore() noexcept
    {
        if (m_File.empty())
        {
            m_Issue.emplace("Recent projects are available for this session only");
            return;
        }
        try
        {
            if (!std::filesystem::exists(m_File))
            {
                m_Loaded = true;
                m_Issue.reset();
                return;
            }
            std::ifstream input(m_File, std::ios::binary | std::ios::ate);
            const auto length = static_cast<std::streamoff>(input.tellg());
            if (length <= 0 || length > static_cast<std::streamoff>(RecentByteLimit))
            {
                m_Issue.emplace("Recent projects file is unavailable or too large");
                return;
            }
            std::string content(static_cast<std::size_t>(length), '\0');
            if (!input.seekg(0) || !input.read(content.data(), length))
            {
                m_Issue.emplace("Could not read recent projects");
                return;
            }
            // 固定版解析器把原始 NUL 当作输入结束. 在解析前检查全串, 防止合法前缀冒充完整记录.
            // JSON 转义产生的 NUL 要到解码后才能识别, 路径字段另由 ReadPath 拒绝.
            if (content.find('\0') != std::string::npos)
            {
                m_Issue.emplace("Invalid recent projects file");
                return;
            }
            // 限定 JSON 嵌套深度, 不让损坏的用户配置构造无界嵌套结构.
            const auto data = nlohmann::json::parse(content, [](int depth, auto, auto &)
            {
                if (depth > 4)
                {
                    throw Core::BoundedText("Invalid recent projects nesting");
                }
                return true;
            });
            if (!data.is_array() || data.size() > RecentLimit)
            {
                m_Issue.emplace("Invalid recent projects list");
                return;
            }
            // 逐项目恢复最近顺序. 历史文件只提供快捷入口, 实际打开时仍由项目与文档入口检查目标.
            std::vector<RecentProject> restored;
            for (const auto &item : data)
            {
                auto path = ReadPath(item.at("root"));
                const auto &scenes = item.at("scenes");
                if (!Core::ProjectRoot::ValidPath(path) || !scenes.is_array() || scenes.size() > RecentLimit ||
                    std::ranges::find(restored, path, &RecentProject::root) != restored.end())
                {
                    throw Core::BoundedText("Invalid recent project");
                }
                RecentProject entry{std::move(path), {}};
                if (item.contains("identity"))
                {
                    entry.identity = ReadIdentity(item.at("identity"));
                    if (std::ranges::find(restored, entry.identity, &RecentProject::identity) != restored.end())
                    {
                        throw Core::BoundedText("Duplicate project identity");
                    }
                }
                for (const auto &value : scenes)
                {
                    const auto parsed = SceneDocumentPath::Parse(ReadPath(value));
                    if (const auto *scene = std::get_if<SceneDocumentPath>(&parsed))
                    {
                        if (std::ranges::find(entry.scenes, scene->Relative()) == entry.scenes.end())
                        {
                            entry.scenes.push_back(scene->Relative());
                        }
                    }
                    else
                    {
                        throw Core::BoundedText("Invalid recent scene");
                    }
                }
                restored.push_back(std::move(entry));
            }
            // 会话列表已按最后访问时间从近到远排列. 从尾到头前移, 使最近访问的项目排在最前.
            // 两份列表各至多八项. 先在临时列表里匹配所有身份并裁剪, 合并失败仍可使用原会话列表.
            restored.reserve(restored.size() + m_Entries.size());
            for (auto it = m_Entries.rbegin(); it != m_Entries.rend(); ++it)
            {
                Promote(restored, *it);
            }
            TrimProjects(restored);
            m_Entries = std::move(restored);
            m_Loaded = true;
            m_Issue.reset();
        }
        catch (...)
        {
            m_Issue.emplace("Could not restore recent projects");
        }
    }

    void RecentProjects::Save() noexcept
    {
        if (!m_Loaded)
        {
            return;
        }
        try
        {
            auto data = nlohmann::json::array();
            for (const auto &entry : m_Entries)
            {
                auto scenes = nlohmann::json::array();
                for (const auto &scene : entry.scenes)
                {
                    scenes.push_back(PathText(scene));
                }
                data.push_back({{"root", PathText(entry.root)}, {"scenes", std::move(scenes)}});
                if (entry.identity)
                {
                    // 保留卷 GUID 路径的原始分隔符, 不能经 generic 路径转换合并前缀.
                    const auto text = std::filesystem::path(entry.identity->physical).u8string();
                    data.back()["identity"] = {
                        {"physical", std::string(reinterpret_cast<const char *>(text.data()), text.size())},
                        {"directories", entry.identity->directories}};
                }
            }
            // 上限针对整份编码后的文件. 写入超限或失败只影响快捷记录的持久化.
            const auto encoded = data.dump();
            if (encoded.size() <= RecentByteLimit && WriteUserSettings(m_File, encoded))
            {
                m_Issue.reset();
                return;
            }
        }
        catch (const std::exception &)
        {
            // 独立设置写入失败不撤销已完成的场景或项目操作.
        }
        m_Issue.emplace("Recent projects are available for this session only");
    }

    void RecentProjects::Remember(const Core::ProjectRoot &root,
                                  const std::optional<std::filesystem::path> &scene) noexcept
    {
        if (!m_Enabled)
        {
            return;
        }
        try
        {
            RecentProject entry{root.Path(), {}, root.Identity()};
            if (scene)
            {
                entry.scenes.push_back(*scene);
            }
            // 先纳入触发重试的这次访问, 避免恢复时提前淘汰该项目. 会话内只需保留最新的八组.
            Promote(m_Entries, std::move(entry));
            TrimProjects(m_Entries);
            // 首次读取失败后在新的成功操作上重试. 已读但未写回时直接沿用内存列表, 保留用户的移除.
            if (!m_Loaded)
            {
                Restore();
            }
            Save();
        }
        catch (const std::exception &)
        {
            m_Issue.emplace("Could not update recent projects");
        }
    }

    void RecentProjects::Remove(const RemoveRecent &entry) noexcept
    {
        // 移除也可能是原件恢复可读后的第一次操作. 合并会改变位置, 用菜单复制的路径重新查找.
        if (!m_Loaded)
        {
            Restore();
        }
        const auto found = std::ranges::find(m_Entries, entry.root, &RecentProject::root);
        if (found == m_Entries.end())
        {
            return;
        }
        if (!m_Loaded)
        {
            // 无法对照原件时, 用户的移除仅作用于会话. 不再合并以免重新带回刚移除的入口.
            m_File.clear();
            m_Issue.emplace("Recent projects are available for this session only");
        }
        if (entry.scene)
        {
            std::erase(found->scenes, *entry.scene);
        }
        else
        {
            m_Entries.erase(found);
        }
        Save();
    }
}
