#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>

// 横纵分两次按实际尺寸映射像素中心. 预乘 RGB 和置信度 A 使用同一归一化核.
void main()
{
    ivec2 dst = ivec2(gl_FragCoord.xy);
    ivec2 srcSize = ivec2(screenControls.extent.xy);
    bool horizontal = screenControls.rectMode.z == 0u;
    int axis = horizontal ? 0 : 1;
    float center = (float(dst[axis]) + 0.5) * float(srcSize[axis]) / float(screenControls.extent[axis + 2]) - 0.5;
    int nearest = int(floor(center + 0.5));
    // 核宽 21 个源 texel, sigma 与受光端的 reflectionLodOffset 使用同一校准.
    // 本次只缩小 axis. 另一轴沿用源坐标, 边缘重复端点并参与归一化.
    const float sigma = 22.0 / 6.0;
    float total = 0.0;
    vec4 sum = vec4(0.0);
    for (int offset = -10; offset <= 10; ++offset)
    {
        float distance = float(nearest + offset) - center;
        float w = exp(-0.5 * distance * distance / (sigma * sigma));
        ivec2 p = dst;
        p[axis] = clamp(nearest + offset, 0, srcSize[axis] - 1);
        sum += texelFetch(screenDepth, p, 0) * w;
        total += w;
    }
    outColor = sum / total;
}
