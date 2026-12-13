#pragma once

/// @file
/// @brief 从单个 canonical 模块提取阶段接口, 为布局匹配和采样配对提供同一份数值解释.
/// 这里只保存模块与接口值. 包身份由包消费者核对, 设备限额和原生位置由各后端处理.

#include <array>
#include <compare>
#include <optional>
#include <vector>

#include "../ImmediateGraphics.hpp"

namespace Physara::RHI::Spirv
{
    /// @brief IR 标量按数值意义区分, 归一化属性和采样值交付浮点数.
    enum class Numeric : std::uint32_t
    {
        None,
        Float,
        Int,
        UInt
    };

    /// @brief 以实际视图或输入格式判定 Shader 看到的标量类别.
    [[nodiscard]] inline Numeric FormatNumeric(const FormatInfo &format) noexcept
    {
        return format.kind == FormatKind::Integer ? (format.isSigned ? Numeric::Int : Numeric::UInt) : Numeric::Float;
    }

    /// @brief canonical set/binding 身份, 不含后端物理单元.
    struct ShaderBindingKey
    {
        std::uint32_t set = 0;
        std::uint32_t binding = 0;
        auto operator<=>(const ShaderBindingKey &) const = default;
    };
    /// @brief canonical PushConstant 没有 descriptor set, 用保留键合并相容阶段.
    inline constexpr ShaderBindingKey GraphicsPushConstantKey{~std::uint32_t{}, 0};

    /// @brief 入口使用的一个资源. id 仅在本模块有效, 跨阶段以 key 合并并核对布局.
    /// extent 为整块所需的字节数, 结构化缓冲还须逐条匹配 recordStride. 图像另核对视图维度和类型.
    /// layout 是供比较的字段序列, 包括成员偏移与步长, 不含名称和对象填充.
    struct ShaderResource
    {
        ShaderBindingKey key;
        ResourceType type = ResourceType::None;
        TextureDimension dimension = TextureDimension::Unknown; ///< 采样图像或存储图像的实际视图目标.
        std::uint32_t id = 0;
        std::uint32_t extent = 0;
        std::uint32_t recordStride = 0;
        std::vector<std::uint32_t> layout;
        StorageAccess access = StorageAccess::None; ///< 存储资源的声明权限, 未限制方向时按读写处理.
        Numeric sampledScalar{}; ///< 活动纹理视图所需的基本数值类型.
        Format imageFormat = Format::UNKNOWN;
    };

    /// @brief 一个标量/向量 location, scalar 为 Float/Int/UInt 对应的数值类型.
    /// @note interpolation 的 bit 0 为 flat, bit 1 为 noperspective, 零表示 smooth.
    struct ShaderIo
    {
        std::uint32_t location = 0;
        Numeric scalar{};
        std::uint32_t components = 0;
        std::uint32_t interpolation = 0;
        bool operator==(const ShaderIo &) const = default;
    };

    /// @brief IR 里的图像和采样器可跨集合配对, 同一图像也可出现多次.
    /// dummy 表示仅取 texel, 此时忽略 sampler. GL 自备采样器, Vulkan 只需图像描述符.
    struct ShaderSamplingPair
    {
        ShaderBindingKey texture;
        ShaderBindingKey sampler;
        bool dummy = false;
        auto operator<=>(const ShaderSamplingPair &) const = default;
    };

    /// @brief 持有原始模块和反射结果. 各查询返回的引用只在本对象存活期间有效.
    /// 资源按静态使用筛选. Vulkan 的顶点输入和跨阶段 IO 取入口声明, GL 只取活动 IO.
    class Reflection
    {
    public:
        /// @brief 接管对齐的字存储, 核对唯一入口和阶段, 提取块布局, IO, 工作组和采样对.
        /// @pre 后端已检查阶段及长度, 至少有 5 个头部字. Vulkan 另在构造前验证完整指令.
        /// @throws std::exception 解析失败或接口超出 profile, 由后端工厂附上原始阶段身份并报告.
        Reflection(const ShaderDesc &desc, std::vector<std::uint32_t> words, GraphicsAPI api);
        [[nodiscard]] const std::vector<std::uint32_t> &Words() const noexcept
        {
            return m_Words;
        }
        [[nodiscard]] const std::vector<ShaderResource> &Resources() const noexcept
        {
            return m_Resources;
        }
        [[nodiscard]] const std::vector<ShaderSamplingPair> &Pairs() const noexcept
        {
            return m_Pairs;
        }
        /// @brief 用户输入按 location 排序, 位置可不连续. Vulkan 保留入口声明但未读取的输入.
        /// 内建量单独处理, 只依赖内建量的 VS 不要求顶点属性.
        [[nodiscard]] const std::vector<ShaderIo> &Inputs() const noexcept
        {
            return m_Inputs;
        }
        /// @brief 片元阶段只返回活动输出, 未写入的声明不要求绑定同位置的颜色附件.
        [[nodiscard]] const std::vector<ShaderIo> &Outputs() const noexcept
        {
            return m_Outputs;
        }
        /// @brief Vulkan 片元入口声明的最高用户输出位置, 含未写入的声明. 无此声明时返回空.
        /// @note 返回值是从零开始的位置编号. 它用于检查设备上限, 所需颜色附件另按 Outputs() 确定.
        [[nodiscard]] std::optional<std::uint32_t> MaxFragmentOutputLocation() const noexcept
        {
            return m_MaxFragmentOutputLocation;
        }
        /// @brief CS 的每组调用数按 X, Y, Z 排列. 图形阶段保留全零, 不能用作调度组数.
        [[nodiscard]] const std::array<std::uint32_t, 3> &LocalSize() const noexcept
        {
            return m_LocalSize;
        }
        /// @brief 记录 VS 的活动 PointSize 输出, 供 GL 设置点光栅状态.
        [[nodiscard]] bool WritesPointSize() const noexcept
        {
            return m_WritesPointSize;
        }
        /// @brief Vulkan CS 中全部 Workgroup 声明的 std430 字节上界, 包括未使用的变量和可能的填充.
        /// @note 设备在创建计算管线前按此值检查限额. 图形阶段和 GL 路径未计算此预算, 返回零.
        [[nodiscard]] std::uint64_t WorkgroupBytes() const noexcept { return m_WorkgroupBytes; }
        /// @brief 模块声明了扩展存储格式能力. 设备支持和逻辑设备实际启用情况须另查.
        [[nodiscard]] bool ExtendedStorageFormats() const noexcept { return m_ExtendedStorageFormats; }

    private:
        bool m_ExtendedStorageFormats = false;
        bool m_WritesPointSize = false;
        std::optional<std::uint32_t> m_MaxFragmentOutputLocation;
        std::array<std::uint32_t, 3> m_LocalSize{};
        std::uint64_t m_WorkgroupBytes{};
        std::vector<std::uint32_t> m_Words;
        std::vector<ShaderResource> m_Resources;
        std::vector<ShaderSamplingPair> m_Pairs;
        std::vector<ShaderIo> m_Inputs;
        std::vector<ShaderIo> m_Outputs;
    };
}
