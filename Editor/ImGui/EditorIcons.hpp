#pragma once

/// @file
/// @brief 编辑器程序图标. 窗口标志仅在创建时借用, 控件共享当前 renderer 的小图集.

#include <array>
#include <cstddef>
#include <imgui.h>

namespace Physara::Platform
{
    class DeviceHost;
}

namespace Physara::Editor
{
    struct UiIconSource;

    namespace Detail
    {
        /// @brief 仅列工作区角色. 顺序同时决定文件名和图块位置, 从 Mesh 起使用资产尺寸.
        enum class Icon : std::size_t
        {
            File, Folder, Info, Light, Panel, Rotation, Scale, Scene, Shortcut, Translate, Mesh, Texture, Count
        };

        /// @brief 布局选好的图标或类型字形. 位置为屏幕逻辑坐标, UV 相对所借图集归一化.
        /// @note atlas 为空时不读取其余字段. 非空时借到本轮准备结束, 不保证图集已获上传额度.
        struct IconQuad
        {
            ImTextureData *atlas{};
            ImVec2 start, end, uv0, uv1;
            ImU32 color{};
        };

        /// @brief 标识本轮目录行唯一的模型矩形. firstVertex 是列表内的顶点号, 不是字节偏移.
        /// @note list 只借到这轮绘制数据失效. 合并命令后仍须用局部索引和 VtxOffset 核对四个角.
        struct ModelIconFallback
        {
            const ImDrawList *list{};
            int firstVertex{};
            IconQuad icon;
        };

        /// @brief 会话内保持图集地址稳定. renderer 先结束绘制借用并解除托管身份, 再由成员析构释放像素.
        class EditorIcons final
        {
        public:
            EditorIcons() = default;
            EditorIcons(const EditorIcons &) = delete;
            EditorIcons &operator=(const EditorIcons &) = delete;

            /// @brief 仅在创建会话时调用一次. 单张失败按角色报告, 缺图不影响文字操作.
            /// @pre 在宿主线程进入本会话的 ImGui 上下文, 且尚未开始首帧. source 仅在调用内借用.
            /// @note 窗口标志独立设置. 没有可用的控件图时不提供图集.
            void Load(Platform::DeviceHost &host, const UiIconSource &source);

            /// @brief 供布局判断是否需要为该角色保留图槽. 上传暂缓不改变可用位.
            /// @pre role 为 Count 之前的工作区角色.
            /// @return 该角色的两档 CPU 像素是否已备好. 未加载时返回 false, 本帧能否采样由渲染器另行判定.
            [[nodiscard]] bool Available(Icon role) const noexcept
            {
                return m_Available[static_cast<std::size_t>(role)];
            }

            /// @brief 在当前窗口按逻辑方框选择可见图块. 只取得位置, 颜色和像素映射, 不添加绘制命令.
            /// @pre role 为 Count 之前的角色, position 是屏幕逻辑坐标, size 为正边长.
            /// @return 缺图或方框完全被裁剪时返回空图块. 是否仍须留位由 Available 单独说明.
            [[nodiscard]] IconQuad Quad(Icon role, ImVec2 position, float size);

            /// @brief 在当前窗口按逻辑方框绘制装饰, 不占用控件 ID 或改变光标.
            /// @pre role 为 Count 之前的角色, position 为屏幕逻辑坐标中的左上角, size 为正边长.
            /// @return 缺图返回 false. true 表示已有该角色的像素, 全裁剪或上传推迟时仍可能没有图形.
            bool Draw(Icon role, ImVec2 position, float size);

            /// @brief 借出本会话的 CPU 图集. 准备阶段按同一地址匹配绘制命令, 并维护上传状态和纹理身份.
            /// @return 没有有效图块时返回空指针. 非空只表示像素已备好, 首次可见采样才请求创建 GPU 纹理.
            [[nodiscard]] ImTextureData *Texture() noexcept { return m_Image.Pixels ? &m_Image : nullptr; }

        private:
            ImTextureData m_Image;
            std::array<bool, static_cast<std::size_t>(Icon::Count)> m_Available{};
        };
    }
}
