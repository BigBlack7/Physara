#pragma once

/// @file
/// @brief 编辑器单文档的文件操作, 模型实例意图和状态值. 主线程使用, 由工作区只读展示.
/// 文件保存版本与模型请求资格各自管理, CPU 就绪不代表 GPU 已输出相应图像.

#include <filesystem>
#include <optional>

#include <Scene/Scene.hpp>

namespace Physara::Editor
{
    /// @brief 用已解析的实际源 scene 定位文档固定模型的恢复入口.
    struct ModelSource
    {
        std::filesystem::path path;
        std::uint32_t scene{};
    };

    /// @brief 单文档文件动作. Close 安装新的未命名文档, 不终止编辑会话.
    enum class SceneFileAction : std::uint8_t
    {
        New,
        Open,
        Save,
        SaveAs,
        Close
    };

    /// @brief 可替换活动 Scene 的动作, 共用未保存版本的处置规则.
    [[nodiscard]] constexpr bool ReplacesScene(SceneFileAction action) noexcept
    {
        return action == SceneFileAction::New || action == SceneFileAction::Open || action == SceneFileAction::Close;
    }

    /// @brief 文件操作的可观察阶段. Cancelling 表示已撤销发布资格, 正在回收仍占槽的文件作业.
    enum class SceneFilePhase : std::uint8_t
    {
        Idle,
        Reading,
        LoadingAssets,
        Validating,
        Saving,
        Cancelling
    };

    /// @brief 标识当前文档及两个持久化 owner 的已观察 revision.
    struct SceneDocumentVersion
    {
        Scene::SceneId scene;
        std::uint64_t document{};
        std::uint64_t view{};

        bool operator==(const SceneDocumentVersion &) const = default;
    };

    /// @brief 绑定当前文档身份的文件意图. discard 是对指定版本的放弃授权, 不预先清除原内容.
    struct SceneFileRequest
    {
        SceneFileAction action;
        Scene::SceneId scene;
        std::filesystem::path path; ///< Open 或 Save As 的项目相对路径.
        std::optional<SceneDocumentVersion> discard; ///< 只放弃该版本, 更晚编辑需要重新处理.
    };

    /// @brief 本轮文件操作和未保存状态. 空路径表示尚未保存的内存文档.
    struct SceneDocumentStatus
    {
        SceneDocumentVersion version;
        std::optional<std::filesystem::path> path;
        SceneFilePhase phase = SceneFilePhase::Idle;
        std::uint64_t operation{};
        bool modified{};
        std::optional<Core::BoundedText> lastFailure;
        // 保存冲突指向该次快照中实际固定的模型来源及所选场景.
        std::optional<ModelSource> modelConflict;
    };

    /// @brief 单次实例意图的阶段. CpuReady 可以等待活动手势结束, Instantiated 仅确认 Scene 事务成功.
    enum class SceneImportPhase : std::uint8_t
    {
        Idle,
        Loading,
        CpuReady,
        Instantiated,
        Failed,
        Cancelled
    };

    /// @brief 最近一次编辑器导入. operation 只标识本会话的实例意图, 与共享资产请求代独立.
    struct SceneImportStatus
    {
        SceneImportPhase phase = SceneImportPhase::Idle;
        std::uint64_t operation{};
        Core::BoundedText path;
        Core::BoundedText detail;
        // CPU 源发布后才知道实际解析的 scene, 可据此进入资产恢复.
        std::optional<ModelSource> modelSource;

        [[nodiscard]] bool Pending() const noexcept
        {
            return phase == SceneImportPhase::Loading || phase == SceneImportPhase::CpuReady;
        }
    };
}
