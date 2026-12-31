#pragma once

/// @file
/// @brief 编辑器单文档的文件操作, 模型实例意图和状态值. 主线程使用, 由工作区只读展示.
/// 文件保存版本与模型请求资格各自管理, CPU 就绪不代表 GPU 已输出相应图像.

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include <Core/ContentHash.hpp>
#include <Core/ResourceIO.hpp>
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

    /// @brief 可替换活动 Scene 的动作, 共用未保存内容的处置规则.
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
    /// @note 撤销回相同内容也会推进版本. 该值用于核对决定的时效, 修改提示取 SceneDocumentStatus::modified.
    struct SceneDocumentVersion
    {
        Scene::SceneId scene;
        std::uint64_t document{};
        std::uint64_t view{};

        bool operator==(const SceneDocumentVersion &) const = default;
    };

    /// @brief 已验证目录和后缀的项目相对场景路径. 可在创建宿主前解析, 交给同一个文件作业入口.
    /// @note 文件是否存在及实际位置是否在资源根内, 由文件作业在访问时判断.
    class SceneDocumentPath final
    {
    public:
        /// @brief 校验 Scenes 目录及非空文件名的 .scene.json 后缀, 失败返回路径诊断.
        [[nodiscard]] static std::variant<SceneDocumentPath, Core::ResourceFailure>
            Parse(const std::filesystem::path &reference);
        /// @brief 只读的规范化目标, 用于保存后继续打开未获受理时的定位.
        [[nodiscard]] const std::filesystem::path &Relative() const noexcept { return m_Path.Relative(); }
        /// @brief 消费已验证的路径, 将规范化后的资源名移交给文件作业.
        [[nodiscard]] Core::ResourcePath TakeResource() && noexcept { return std::move(m_Path); }

    private:
        explicit SceneDocumentPath(Core::ResourcePath path) noexcept : m_Path(std::move(path)) {}
        Core::ResourcePath m_Path;
    };

    /// @brief 绑定当前文档身份的文件意图. discard 是对指定版本的放弃授权, 不预先清除原内容.
    /// Open 和 SaveAs 使用请求路径, Save 沿用活动文档路径, New 和 Close 无需文件名.
    /// 显式 SaveAs 即使选中活动路径也按新建尝试, 同名时须另行确认.
    struct SceneFileRequest
    {
        SceneFileAction action;
        Scene::SceneId scene;
        std::variant<std::filesystem::path, SceneDocumentPath> path; ///< 来自 UI 或启动解析的项目相对文件名.
        std::optional<SceneDocumentVersion> discard; ///< 只放弃该版本, 更晚编辑需要重新处理.
        std::uint64_t overwrite{}; ///< 仅 SaveAs 可携带刚返回的同名冲突操作号, 路径和版本仍须匹配.
    };

    /// @brief 最近受理的文件任务. 目标只用于展示, 不能用作下一次保存授权或确认路径.
    /// 保存后已受理的 Open 使用新号并标记 followsSave. 跟进未启动时保留原保存号和拒因.
    /// @note id 为零时其余字段无意义. target 为有界摘要, 放不下的原文随回执跨帧保留到下一次受理.
    struct SceneFileActivity
    {
        std::uint64_t id{};
        SceneFileAction action{};
        Core::BoundedText target;
        bool cancelled{};
        bool continuationDeclined{}; ///< 文件已保存, lastFailure 只解释随后的替换或退出为何没有开始.
        // 逐帧状态副本共享不可变的 UTF-8 原文, 不借用作业或目录条目.
        // 保存路径和跟进目标可以同时超限. 一次保存最多跟进一个动作, 两种拒绝目标互斥.
        std::shared_ptr<const std::string> longTarget; ///< 受理目标超出 target 容量时保留的完整路径.
        std::shared_ptr<const std::string> declinedOpen; ///< 保存后未启动的打开目标, 仅在拒因放不下全路径时保留.
        std::shared_ptr<const std::string> declinedProject; ///< 保存后切换失败且拒因放不下的完整项目根.
        bool needsOverwrite{}; ///< 此次另存遇到可替换文件, 未写入. 不能用此标志代替用户确认.
        bool followsSave{}; ///< 打开之前的保存已经独立成功.
    };

    /// @brief 本轮文件操作和未保存状态. 空路径表示尚未保存的内存文档.
    /// @note 保存回执可在 version 不变时同时改变路径和修改标记. 推进文件操作后须重新取状态.
    struct SceneDocumentStatus
    {
        SceneDocumentVersion version;
        std::optional<std::filesystem::path> path;
        SceneFilePhase phase = SceneFilePhase::Idle;
        std::uint64_t operation{}; ///< 仅活动文件槽提供取消目标. 槽释放后回到零, activity 仍可供查看.
        bool modified{}; ///< 相对当前文档内容基线的实际持久化差异, 与版本授权分开.
        std::optional<Core::BoundedText> lastFailure; ///< 含保存后的跟进拒因, 需结合 activity 判断哪一步失败.
        // 保存冲突指向该次快照中实际固定的模型来源及所选场景.
        std::optional<ModelSource> modelConflict;
        /// 成功 Open 时解析的文件字节摘要, 后续内存编辑不改写它. 新建或保存成功后为空.
        std::optional<Core::Sha256Digest> openedSourceHash;
        SceneFileActivity activity; ///< 最近受理的打开或保存. 请求在准入前被拒时不分配新记录.
        bool waitForSaveOnClose{}; ///< 当前无差异, 但在途保存可能改变基线. 等待期间只可取消此次关闭.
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
        std::optional<Scene::EntityHandle> root; ///< 实例提交时的根句柄. 删除或重放后须在活动 Scene 重查.
        Core::BoundedText name; ///< 创建时的名称摘要, 不跟随改名, 不能用作定位键.

        [[nodiscard]] bool Pending() const noexcept
        {
            return phase == SceneImportPhase::Loading || phase == SceneImportPhase::CpuReady;
        }
    };
}
