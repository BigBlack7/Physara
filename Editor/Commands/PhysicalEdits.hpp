#pragma once

/// @file
/// @brief Inspector 的物理字段意图与单个待发布的来源编辑.
/// 体积较大的资产由版本引用持有, 会话在 CPU 编辑边界解析目标并提交现有历史.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>

#include "EditHistory.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 源槽只由目标实体当前固定的模型版本解释.
    struct SurfaceTarget
    {
        Scene::EntityHandle entity;
        Asset::AssetId model;
        Asset::ContentRevision revision;
        std::uint32_t primitive;
        bool operator==(const SurfaceTarget &) const = default;
    };

    /// @brief 纹理槽属于指定实例的源 Primitive, 同一张图可在不同槽取得各自的采样语义.
    struct TextureTarget
    {
        SurfaceTarget surface;
        Asset::MaterialSlot slot;
        bool operator==(const TextureTarget &) const = default;
    };

    /// @brief 面板选择已知成员并交付领域值, 应用时从 owner 合并对应的一个字段.
    template <class Owner, class Value>
    struct SetField
    {
        Value Owner::*field;
        Value value;
    };

    template <class Value>
    using MaterialField = SetField<Scene::MaterialOverride, std::optional<Value>>;

    /// @brief 成员指针标识要改的材质字段, 空 optional 恢复该字段的源值.
    /// 衰减距离用已设的 VolumeDistance 表示一次覆盖, 其中 meters 为空表示显式无限.
    struct MaterialEdit
    {
        SurfaceTarget target;
        std::variant<MaterialField<float>, MaterialField<std::array<float, 3>>, MaterialField<std::array<float, 4>>,
                     MaterialField<Asset::ModelAlpha>, MaterialField<bool>, MaterialField<Asset::VolumeDistance>> field;
    };

    /// @brief 采样成员的空值只清除该项. 整槽清除同时撤销等待中的同槽图像请求.
    struct TextureEdit
    {
        TextureTarget target;
        // monostate 表示整槽. 偏移和缩放是 UV 二分量, 旋转使用弧度.
        std::variant<std::monostate, SetField<Scene::TextureOverride, std::optional<std::uint32_t>>,
                     SetField<Scene::SamplerOverride, std::optional<std::uint32_t>>,
                     SetField<Scene::TextureOverride, std::optional<std::array<float, 2>>>,
                     SetField<Scene::TextureOverride, std::optional<float>>> field;
    };

    /// @brief 灯沿实体代定位, 命令值已采用 Scene 的米, 弧度和光度单位.
    struct LightEdit
    {
        Scene::EntityHandle target;
        std::variant<SetField<Scene::Light, double>, SetField<Scene::Light, std::array<float, 3>>,
                     SetField<Scene::Light, std::optional<double>>> field;
    };

    /// @brief 修改当前场景的环境设置. 图像替换由独立的来源请求处理.
    struct EnvironmentEdit
    {
        Scene::SceneId target;
        // 空字段移除整个请求. 旋转值采用环境空间到世界的单位 xyzw.
        std::variant<std::monostate, SetField<Scene::EnvironmentSettings, std::array<double, 4>>,
                     SetField<Scene::EnvironmentSettings, double>, SetField<Scene::EnvironmentSettings, bool>> field;
    };

    /// @brief 介质编辑沿场景身份提交. 可选全值用于添加或移除, 字段编辑从当前介质合并.
    /// 散射三通道作为一个字段提交和撤销. 环境资产的异步加载由独立的源编辑维护.
    struct HeightFogEdit
    {
        Scene::SceneId target;
        std::variant<std::optional<Scene::HeightFogMedium>, SetField<Scene::HeightFogMedium, double>,
                     SetField<Scene::HeightFogMedium, std::array<double, 3>>> field;
    };

    /// @brief 对象页的局部变换. 使用单字段值, 同一入口支持精确文本确认和连续预览.
    /// @pre 平移用米, 缩放保留符号, 均传三分量. 旋转须传 xyzw 单位四元数.
    struct LocalEdit
    {
        LocalFieldTarget target;
        FieldValue value;
    };

    /// @brief 本批次的创作意图. label 指向控件的静态文字, 在提交失败时定位输入.
    struct PhysicalEdit
    {
        std::variant<MaterialEdit, TextureEdit, LightEdit, EnvironmentEdit, HeightFogEdit, LocalEdit> value;
        const char *label; ///< 固定控件名, 用于字段级诊断.
    };

    using PhysicalResourceTarget = std::variant<Scene::SceneId, TextureTarget>;

    /// @brief 路径仅在用户确认后解析. SceneId 目标表示场景环境.
    struct PhysicalResourceIntent
    {
        PhysicalResourceTarget target;
        std::string path; ///< 自持的 UTF-8 项目相对路径. 后续控件换代不影响已交出的请求.
        std::optional<std::uint32_t> initialUv{}; ///< 新槽只有 UV1 时的起始采样集.
        bool catalog{}; ///< 目录来源还受完整刷新确认缺失的约束.
    };

    enum class PhysicalResourcePhase { Idle, Pending, Applied, Inactive, Failed, Cancelled };

    /// @brief 与在途请求并存的最近一次准入拒绝. 只作反馈, 不持有另一个加载请求或取消资格.
    struct SourceRejection
    {
        PhysicalResourceTarget target;
        std::uint64_t operation{};
        Core::BoundedText path;
        Core::BoundedText reason;
    };

    /// @brief 最近一次来源编辑的状态. Applied 表示该版本仍是 Scene 请求, GPU 由 View 独立确认.
    /// Inactive 保留上次成功操作的路径, 当前采用的创作值由对应 Inspector 字段显示.
    struct PhysicalResourceStatus
    {
        PhysicalResourcePhase phase = PhysicalResourcePhase::Idle;
        PhysicalResourceTarget target{};
        std::uint64_t operation{}; ///< 会话内本次来源意图的代号. 即使资产加载合并, 再次申请也是新操作.
        Asset::AssetRequest request{}; ///< Pending 时核对资产请求. 同源加载可复用此编号, 编号本身不持有资源.
        Core::BoundedText path; ///< 有界的展示摘要, 不能用作再次提交的原文.
        Core::BoundedText reason;
        std::optional<SourceRejection> rejected; ///< 原操作结束后仍可查阅, 后续尝试可覆盖, Reset 清除.
    };

    /// @brief 只在 record 的当前借用期间读取稀疏槽, 不保留容器元素指针.
    [[nodiscard]] const Scene::PrimitiveOverride *FindSurfaceOverride(const Scene::EntityRecord &record,
                                                                      std::uint32_t primitive) noexcept;

    /// @brief 每个会话至多有一个待发布来源. 保留原目标和源, 等到可提交边界才与当前其它字段合并.
    class PhysicalEdits final
    {
    public:
        [[nodiscard]] const PhysicalResourceStatus &Status() const noexcept { return m_Status; }
        /// @brief Session 先核对主 View 与文档冻结, 这里再确认实体和固定模型版本.
        /// @param preview 仅对象连续量可传 true. 采样仍经 Scene 校验, 不单独入栈.
        /// @param restore 只在预览回到起点时传入, 经历史恢复首值和覆盖身份.
        [[nodiscard]] std::optional<Core::BoundedText> Apply(Scene::Scene &scene, Renderer::View &view,
                                                           EditHistory &history, const PhysicalEdit &edit,
                                                           bool preview = false, bool restore = false);
        /// @brief 应用会话的类型化 Scene 命令. 明确清除时也撤销同一目标的候选, 包括领域值已为空的情况.
        /// EditOverride 在此替换指定 Primitive 的整份覆盖. Inspector 的单字段意图由 Apply 合并.
        [[nodiscard]] std::optional<Core::BoundedText> ApplyScene(Scene::Scene &scene, Renderer::View &view,
            EditHistory &history, const Scene::Command &command);
        /// @brief 检查原绑定并申请共享加载, 受理后才替换等待中的候选. 完整材质组合在提交时校验.
        /// @pre 纹理目标来自当前槽枚举. 仅为需指定起始 UV 的空槽提供 initialUv.
        /// @note 准入拒绝时如仍有旧候选, Status 的操作号和路径仍属于旧候选, rejected 单独记录此次拒绝.
        void Begin(Asset::AssetManager &assets, const Scene::Scene &scene, const PhysicalResourceIntent &intent);
        /// @brief 在资产发布后的可编辑边界推进一次. CpuReady 且历史空闲时合入当前字段, 失败保留原创作值.
        void Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view, EditHistory &history);
        /// @brief 编辑或历史移动后核对候选资格, 并根据实际版本更新上次成功编辑的展示.
        void RefreshSourceStatus(const Scene::Scene &scene) noexcept;
        /// @brief 只撤销会话资格, 共享资产任务及已发布内容继续由 AssetManager 管理.
        void Cancel() noexcept;
        /// @brief 文档替换或会话结束时同时释放候选引用和面板上的上一条来源记录.
        void Reset() noexcept;

    private:
        using Source = std::variant<Asset::ImageVersion, Asset::EnvironmentVersion>;

        /// @brief 保有确认时的来源引用与初建槽所需的 UV. 目标和资产请求代由 m_Status 保存.
        /// @note 等待期间可以修改采样器. 来源被替换时取消候选并释放此引用.
        struct Pending
        {
            Source before;
            std::optional<std::uint32_t> initialUv;
            std::optional<std::filesystem::path> source;
            std::shared_ptr<const Asset::CatalogSnapshot> checkedCatalog;
        };

        /// @brief 展示历史只保存已应用版本的身份, 不延长资产寿命.
        struct SourceIdentity
        {
            Asset::AssetId asset;
            Asset::ContentRevision revision;
            bool operator==(const SourceIdentity &) const = default;
        };

        /// @brief 无结果表示目标已退役. 有结果但版本指针为空表示目标仍可接收它的首个外部源.
        [[nodiscard]] static std::optional<Source> CurrentSource(const Scene::Scene &scene,
                                                                 const PhysicalResourceTarget &target) noexcept;
        /// @brief 仅撤销仍在等待的同一来源目标. 已成功操作的展示由 RefreshSourceStatus 按当前版本更新.
        void CancelSource(const PhysicalResourceTarget &target) noexcept;
        /// @brief 退役候选并保留目标, 路径和拒绝原因, 供下一次布局显示.
        void Fail(Core::BoundedText failure) noexcept;

        PhysicalResourceStatus m_Status;
        std::uint64_t m_LastOperation{}; ///< 只增不回绕. 取消, 清空状态和文档替换均不复用旧号.
        std::optional<Pending> m_Pending;
        std::optional<SourceIdentity> m_AppliedSource;
    };
}
