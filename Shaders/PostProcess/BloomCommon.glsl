// 各层格子在渲染矩形内代表固定大小的区间. 末格可以比常规区间更短.
ivec2 BloomRectSize()
{
    return ivec2(bloomControls.renderRect.zw);
}

// 与帧前准备使用同一向上取半规则. 纹理加载无需原生尺寸查询能力.
ivec2 BloomLevelSize(int step)
{
    return (BloomRectSize() + (step - 1)) / step;
}

// 有限工作色原样参加处理. 损坏的通道归零, 避免非有限色扩散至邻域.
vec3 BloomFiniteRgb(vec3 rgb)
{
    return mix(mix(rgb, vec3(0.0), isnan(rgb)), vec3(0.0), isinf(rgb));
}

// 由裁到有效矩形的代表区间求中心. 坐标以全分辨率有效矩形左上角为原点.
float BloomCenter(int cell, int step, int extent)
{
    int begin = cell * step;
    return float(begin) + 0.5 * float(min(step, extent - begin));
}

struct BloomAxis
{
    int first;
    int second;
    float blend;
};

// 常规中心给出相邻下标, 实际中心决定权重. 末格提早结束时, 超过其中心的采样夹到该格.
BloomAxis BloomInterpolation(float position, int step, int extent, int cells)
{
    int first = clamp(int(floor(position / float(step) - 0.5)), 0, cells - 1);
    int second = min(first + 1, cells - 1);
    float lo = BloomCenter(first, step, extent);
    float hi = BloomCenter(second, step, extent);
    float blend = first == second ? 0.0 : clamp((position - lo) / (hi - lo), 0.0, 1.0);
    return BloomAxis(first, second, blend);
}

// 手动双线性插值使用真实区间中心, 免去半格和一像素轴上的偏移及额外 sampler.
vec3 BloomReconstruct(vec2 center, int step)
{
    ivec2 size = BloomLevelSize(step);
    ivec2 extent = BloomRectSize();
    BloomAxis x = BloomInterpolation(center.x, step, extent.x, size.x);
    BloomAxis y = BloomInterpolation(center.y, step, extent.y, size.y);
    vec3 a = texelFetch(coarseColor, ivec2(x.first, y.first), 0).rgb;
    vec3 b = texelFetch(coarseColor, ivec2(x.second, y.first), 0).rgb;
    vec3 c = texelFetch(coarseColor, ivec2(x.first, y.second), 0).rgb;
    vec3 d = texelFetch(coarseColor, ivec2(x.second, y.second), 0).rgb;
    return mix(mix(a, b, x.blend), mix(c, d, x.blend), y.blend);
}
