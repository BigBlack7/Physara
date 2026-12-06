#pragma once

/// @file
/// @brief 供 CPU 烘焙显示 LUT 使用的 Filament 标量适配. 工作色由调用方预曝光, 输出编码交给附件.

#include <glm/mat3x3.hpp>
#include <glm/vec3.hpp>

namespace Physara::FilamentDisplay
{
    /// @brief 一次标量显示结果及对应的非线性限幅或色域边缘标记.
    struct SdrSample
    {
        glm::vec3 rgb;
        bool refine;
    };

    /// @brief 一组 LUT 节点共用的 Filament 标量调色与显示映射.
    /// @pre 色温、色偏、对比度和饱和度已经按 View 合同校验.
    class SdrGrade final
    {
    public:
        SdrGrade(double temperature, double tint, double contrast, double saturation) noexcept;

        /// @brief 借用烘焙使用的线性 Rec.709 至白平衡后 Rec.2020 变换.
        [[nodiscard]] const glm::dmat3 &InputTransform() const noexcept { return m_InputTransform; }
        /// @brief 求有限的 SDR 线性 Rec.709 色, 同时标记限幅及目标色域外节点.
        [[nodiscard]] SdrSample Evaluate(glm::vec3 rec709) const noexcept;

    private:
        glm::dmat3 m_InputTransform;
        double m_Contrast;
        double m_Saturation;
        bool m_Neutral;
    };
}
