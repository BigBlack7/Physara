#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/AmbientOcclusion.glsl>

// 一次引导过滤同时完成上采样. 不在越界处重复采样, 避免薄前景污染远面和背景.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec3 position;
    if (!ReconstructAoPixel(pixel, texelFetch(screenDepth, pixel, 0).r, position))
    {
        outColor = vec4(1.0);
        return;
    }
    vec3 normal = AoNormal(pixel);
    int stride = int(aoControls.profile.x);
    ivec2 extent = (ivec2(aoControls.renderRect.zw) - 1) / stride + 1;
    ivec2 center = pixel / stride;
    ivec2 start = max(center - 1, ivec2(0));
    ivec2 end = min(center + 1, extent - 1);
    float obscurance = 0.0;
    float weightSum = 0.0;
    for (int y = start.y; y <= end.y; ++y)
    {
        for (int x = start.x; x <= end.x; ++x)
        {
            ivec2 sampleCell = ivec2(x, y);
            AoSurface guide;
            if (!SelectAoSurface(sampleCell, guide))
            {
                continue;
            }
            const float normalLimit = 0.85;
            // 深度窗口以米计, 法线门限是观察空间单位向量的余弦. 两者均通过才让此格参与平均.
            float depth = 1.0 - abs(guide.position.z - position.z) / aoControls.kernel.w;
            float orientation = (dot(guide.normal, normal) - normalLimit) / (1.0 - normalLimit);
            if (depth > 0.0 && orientation > 0.0)
            {
                vec2 delta = vec2(guide.pixel - pixel) / float(stride);
                float weight = depth * depth * orientation / (1.0 + dot(delta, delta));
                obscurance += weight * (1.0 - texelFetch(screenVisibility, sampleCell, 0).r);
                weightSum += weight;
            }
        }
    }
    // 累加遮蔽使全部引导样本为中性时恰为 1, 避免近似除法误差落入下一个 R16F 刻度.
    outColor = vec4(weightSum > 0.0 ? clamp(1.0 - obscurance / weightSum, 0.0, 1.0) : 1.0);
}
