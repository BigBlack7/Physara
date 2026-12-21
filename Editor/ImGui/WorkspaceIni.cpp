#include "WorkspaceIni.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <string>
#include <unordered_map>

/// @file
/// @brief 先核对实际写入格式的结构前提, 再由 ImGui 还原窗口和节点.
/// 旧缺省的判断只读取原文, 避免将剔除坏节点后的用户配置误判为旧缺省.

namespace Physara::Editor::Detail
{
    // 返回原缓冲区中的一行, 游标越过相邻换行符. 空行不参与旧版特征匹配.
    static std::string_view NextLine(std::string_view &text) noexcept
    {
        const auto line = text.substr(0, text.find_first_of("\r\n"));
        text.remove_prefix(line.size());
        while (!text.empty() && (text.front() == '\r' || text.front() == '\n'))
        {
            text.remove_prefix(1);
        }
        return line;
    }

    // 只在前缀完整匹配时推进, 便于从同一位置尝试可选字段.
    static bool Take(std::string_view &line, std::string_view field) noexcept
    {
        if (!line.starts_with(field))
        {
            return false;
        }
        line.remove_prefix(field.size());
        return true;
    }

    // 对应固定版保存器的十进制坐标和八位十六进制 ID. 拒绝解析时截断或进制不同的值.
    template<class T>
    static bool Number(std::string_view &line, T &value, int base = 10) noexcept
    {
        const auto *begin = line.data();
        const auto parsed = std::from_chars(begin, begin + line.size(), value, base);
        if (parsed.ec != std::errc{} || (base == 16 && (parsed.ptr - begin != 8 || !value)) ||
            (base == 10 && parsed.ptr - begin > 1 && (begin[0] == '0' || (begin[0] == '-' && begin[1] == '0'))))
        {
            return false;
        }
        line.remove_prefix(static_cast<std::size_t>(parsed.ptr - begin));
        return true;
    }

    // ImGui 用有符号短整型保存两轴. 浮窗位置可为负, 节点尺寸和拆分参考尺寸须为正.
    static bool Pair(std::string_view &line, bool size) noexcept
    {
        short x{}, y{};
        return Number(line, x) && Take(line, ",") && Number(line, y) && (!size || (x > 0 && y > 0));
    }

    /// @brief 按文件顺序登记已见节点. 子节点逐条到达时更新父项, 节末才能判断分支是否缺失.
    struct NodeShape
    {
        unsigned root{};
        int depth{};
        int children{};
        bool split{};
        bool hasCentral{}; ///< 仅根节点记录整棵树是否已有中央叶.
    };

    // 固定版按顺序读取可选标记, NoResize 可以出现在 CentralNode 之前.
    // 拒绝未消费的尾部, 防止预检跳过而实际读取器仍能识别第二个中央节点.
    static bool ReadNodeFlags(std::string_view line, bool &central) noexcept
    {
        constexpr std::string_view fields[]{" NoResize=", " CentralNode=", " NoTabBar=", " HiddenTabBar=",
                                            " NoWindowMenuButton=", " NoCloseButton="};
        for (const auto field : fields)
        {
            if (!Take(line, field))
            {
                continue;
            }
            int value{};
            if (!Number(line, value))
            {
                return false;
            }
            if (field == " CentralNode=")
            {
                // 与 ImGui 的整数标志保持一致. 负数也会设置标志, 不能只检查字面值 1.
                central = value != 0;
            }
        }
        unsigned selected{};
        if (Take(line, " Selected=0x") && !Number(line, selected, 16))
        {
            return false;
        }
        return line.find_first_not_of(" \t") == line.npos;
    }

    // ImGui 的设置处理器在 ApplyAll 中直接链接节点. 先拒绝环, 多余子节点及残缺拆分.
    static bool AddNode(std::string_view line, std::unordered_map<unsigned, NodeShape> &nodes)
    {
        const auto start = line.find_first_not_of(" \t");
        if (start == line.npos)
        {
            return true;
        }
        line.remove_prefix(start);
        const bool space = Take(line, "DockSpace");
        if (!space && !Take(line, "DockNode"))
        {
            return false;
        }
        while (Take(line, " ") || Take(line, "\t"))
        {
        }
        unsigned id{}, parent{};
        if (!Take(line, "ID=0x") || !Number(line, id, 16))
        {
            return false;
        }

        NodeShape node;
        node.root = id;
        if (Take(line, " Parent=0x"))
        {
            if (space || !Number(line, parent, 16) || !Take(line, " SizeRef=") || !Pair(line, true))
            {
                return false;
            }
            const auto found = nodes.find(parent);
            if (found == nodes.end() || !found->second.split || ++found->second.children > 2)
            {
                return false;
            }
            // 继承整棵树的根编号, 使不同分支上的中央标记也能相互排斥.
            node.root = found->second.root;
            node.depth = found->second.depth + 1;
        }
        else
        {
            unsigned host{};
            if ((Take(line, " Window=0x") && !Number(line, host, 16)) ||
                !Take(line, " Pos=") || !Pair(line, false) || !Take(line, " Size=") || !Pair(line, true))
            {
                return false;
            }
        }
        node.split = Take(line, " Split=X") || Take(line, " Split=Y");
        bool central = false;
        if (!ReadNodeFlags(line, central) || (central && node.split))
        {
            return false;
        }
        // 浮动组和主停靠区可各有一个中央叶, 同一棵树内不能重复.
        if (central && parent)
        {
            auto &root = nodes.at(node.root);
            if (root.hasCentral)
            {
                return false;
            }
            root.hasCentral = true;
        }
        node.hasCentral = central && !parent;
        // 工作区仅有少量注册窗口, 多余深度会进入第三方递归遍历.
        return node.depth <= 32 && nodes.emplace(id, node).second;
    }

    // 主停靠区与各浮动组共享节点编号. 读完整份文件后再检查每次拆分是否都有两个子节点.
    bool ValidDockTree(std::string_view ini)
    {
        std::unordered_map<unsigned, NodeShape> nodes;
        bool docking = false;
        while (!ini.empty())
        {
            const auto line = NextLine(ini);
            if (line.starts_with('[') && line.ends_with(']'))
            {
                docking = line == "[Docking][Data]";
                if (!docking && (line.starts_with("[Docking]") || line.find("][") == line.npos))
                {
                    return false;
                }
            }
            else if (docking && !line.starts_with(';') && !AddNode(line, nodes))
            {
                return false;
            }
        }
        return std::ranges::all_of(nodes, [](const auto &entry)
        {
            const auto &node = entry.second;
            return node.children == (node.split ? 2 : 0);
        });
    }

    // 冻结旧版主根, 宿主, 标签顺序及选中页. 只有尺寸和最近使用日期随旧版退出变化.
    bool OriginalWorkspace(std::string_view ini)
    {
        constexpr std::array windows{"WindowOverViewport_11111111", "Physara.Hierarchy", "Physara.Inspector",
                                     "Physara.ViewSettings", "Physara.Viewport", "Debug##Default"};
        std::string_view extent;
        for (std::size_t i = 0; i < windows.size(); ++i)
        {
            if (NextLine(ini) != std::string("[Window][") + windows[i] + "]")
            {
                return false;
            }
            const bool debug = i == windows.size() - 1;
            if (NextLine(ini) != (debug ? "Pos=60,60" : "Pos=0,19"))
            {
                return false;
            }
            const auto size = NextLine(ini);
            if (i == 0)
            {
                extent = size;
            }
            if (size != (debug ? "Size=400,400" : extent) || NextLine(ini) != "Collapsed=0")
            {
                return false;
            }
            if (i && !debug && NextLine(ini) != "DockId=0x08BD597D," + std::to_string(i - 1))
            {
                return false;
            }
            auto date = NextLine(ini);
            if (!Take(date, "LastUsed=") || date.size() != 8 || date.find_first_not_of("0123456789") != date.npos)
            {
                return false;
            }
        }
        if (NextLine(ini) != "[Docking][Data]")
        {
            return false;
        }
        auto root = NextLine(ini);
        // 根必须是最后一条记录. 新版即使重建相同的标签顺序, 末尾仍有独立的版本节.
        return ini.empty() && Take(root, "DockSpace ID=0x08BD597D Window=0x1BBC0F80 Pos=0,19 ") &&
               Take(root, extent) && root == " CentralNode=1 Selected=0x87547BC2";
    }
}
