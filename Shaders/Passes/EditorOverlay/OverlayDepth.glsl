// 显示锚点先经过有效矩形归一化. 本轮 J 只在渲染像素空间加一次.
ivec2 OverlaySamplePixel(vec2 displayPixel, uvec4 displayRect, uvec4 renderRect, vec2 jitter)
{
    vec2 uv = (displayPixel - vec2(displayRect.xy)) / vec2(displayRect.zw);
    ivec2 first = ivec2(renderRect.xy);
    ivec2 last = first + ivec2(renderRect.zw) - 1;
    return clamp(ivec2(floor(vec2(first) + uv * vec2(renderRect.zw) + jitter)), first, last);
}

// 图标显示与拾取读取同一份代表深度及左上像素约定.
bool VisibleOverlayDepth(float z, ivec2 pixel)
{
    return z >= 0.0 && z <= 1.0 && z >= texelFetch(sceneDepth, pixel, 0).r;
}
