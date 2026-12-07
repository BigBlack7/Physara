#version 450 core
#extension GL_GOOGLE_include_directive : require

#include <Interface/Fragment.glsl>
#include <Source/Material/StaticCoverage.glsl>

// 场景 D32 由附件测试读取. OPAQUE 保持实心, 透明覆盖使用同一有效基色及 MASK 阈值.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    if (IsMaskedCoverage() || PHYSARA_FORWARD_MATERIAL.alphaMode == AlphaModeBlend)
    {
        float alpha = SampleBaseColor(gradients).a;
        ApplyCoverage(alpha);
        if (PHYSARA_FORWARD_MATERIAL.alphaMode == AlphaModeBlend && !(alpha > 0.0))
        {
            discard;
        }
    }
    outColor = vec4(1.0);
}
