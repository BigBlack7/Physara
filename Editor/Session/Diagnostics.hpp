#pragma once

/// @file
/// @brief 宿主与工作区之间的诊断值. 明细只保存数值和标签, 不保活图或 RHI 对象.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <Core/Diagnostics.hpp>
#include <Renderer/RenderGraph/GraphResources.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>

namespace Physara::Editor
{
    inline constexpr auto DiagnosticRefreshInterval = std::chrono::milliseconds(250);

    /// @brief 由工作区按轮次重新收集. 请求交给 Runtime 更新快照, 供后续布局借用.
    /// panelBuilds 和 textRefreshes 分别计面板内容构建与文本缓存更新, seconds 是面板构建的 CPU 秒数.
    struct DiagnosticsDemand
    {
        /// 三项分别请求历史追加, 最近日志和图明细. 正文格式化独立限频, 已提交的查询继续结算.
        bool statistics{}, log{}, graph{};
        std::size_t panelBuilds{}, textRefreshes{};
        double seconds{};
        std::optional<Scene::EntityHandle> light; ///< Inspector 中实际检查的灯.
        /// Render 每页最多查询六盏灯. 只追加实际可见行, 另保留并排 Inspector 的独立目标.
        static constexpr std::size_t LightsPerPage = 6;
        std::array<Scene::EntityHandle, LightsPerPage> rows{};
        std::size_t rowCount{}; ///< rows 的有效前缀长度. 行号只在本次布局内有意义.
        bool shadowBudget{}; ///< 可独立请求总额. 如无单灯需求, Runtime 复制计划摘要后即可返回.
    };

    enum class GpuIntervalState { Unavailable, Skipped, Pending, Ready, Failed };

    /// @brief 始终按接受票据保存 CPU 与异步 GPU 样本, 只在可见采样期间追加.
    struct DiagnosticHistory
    {
        struct Point
        {
            std::uint64_t ticket{};
            Scene::SceneId scene;
            Renderer::ViewId view;
            std::uint64_t revision{}, graph{};
            Renderer::OpaquePath path{};
            Renderer::PreviewMode preview{};
            /// 阴影诊断可保留受光模式. 级联数量和带代灯句柄用来区分曲线实际对应的图像来源.
            std::uint32_t directionalCascades{};
            std::optional<Renderer::LocalShadowSelection> localShadow;
            bool offscreen{};
            GpuIntervalState state{};
            double cpuSeconds{};
            std::optional<double> gpuSeconds;
            bool resumes{}; ///< 在此点前有隐藏期或来源改变.
        };

        // next 指向下一次覆盖的位置. 环满后即为最旧点, 迟到区间只能回填仍保留的同票据点.
        std::array<Point, 240> points;
        std::size_t next{}, size{};
        std::uint64_t evicted{};
    };

    /// @brief 一次准入后的图明细. 复制声明中的值, 不携带回调和物理资源引用.
    /// ticket 为零时尚无提交, 非零时仍须看 accepted 以区分完整图和失败前缀.
    /// Pass, 资源, 用途和贡献段各有上限. truncated 也可能表示回溯预算耗尽, 缺行不证明未参与.
    struct GraphDetails
    {
        static constexpr std::size_t PassLimit = 64, ResourceLimit = 128, UseLimit = 256;

        struct Pass
        {
            std::array<char, 96> label{};
            std::size_t declaration{};
            std::optional<std::size_t> order; ///< 无执行位置表示已裁剪.
        };

        struct Resource
        {
            std::array<char, 96> label{};
            std::size_t index{}, firstUse{}, lastUse{};
            std::optional<std::size_t> slot; ///< 无瞬态槽的资源为导入.
            bool texture{};
        };

        /// @brief pass 指向声明序号. 写访问的 resource 是新版本, 前驱版本由 write 保存.
        struct Use
        {
            std::size_t pass{};
            Renderer::PassUse declaration;
        };

        /// @brief 从导入或写版本到读取的实际交集. 空 producer 为导入, 空 consumer 为图尾出口.
        struct Contribution
        {
            std::optional<std::size_t> producer, consumer;
            bool texture{};
            /// index 只在该类型的资源表内唯一. written 是贡献者的版本, read 是消费者请求的版本.
            std::uint32_t index{}, written{}, read{};
            std::variant<Renderer::TextureRange, RHI::BufferRange> range;
        };

        static constexpr std::size_t SegmentLimit = 512, StepLimit = 4096;
        std::vector<Contribution> contributions;
        std::size_t liveCount{};
        std::uint64_t sequence{}, attempt{};
        std::uint64_t generation{}, ticket{};
        Scene::SceneId scene;
        Renderer::ViewId view;
        bool main{}, offscreen{}, safeComposition{}, swapped{};
        bool safeUi{}, accepted{}, truncated{};
        std::vector<Pass> passes;
        std::vector<Resource> resources;
        std::vector<Use> uses;
    };

    /// @brief 当前诊断面板工作量. 累计计数按会话, 时间按本次宿主轮次.
    struct DiagnosticsPresentationStatistics
    {
        DiagnosticsDemand demand;
        std::uint64_t logReads{}, graphCaptures{};
        double snapshotSeconds{}; ///< 本轮日志读取和图明细复制的 CPU 秒数, 与面板构建分开.
    };
}
