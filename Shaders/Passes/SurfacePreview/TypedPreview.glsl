// 矩形的 xy 是画布起点, zw 是有效尺寸. 从输出像素中心反推源 texel, 缩图时直接取整.
// CPU 只光栅化缩放后的有效矩形, 留边沿用附件清除色. 边界夹取避免浮点舍入越过末端.
ivec2 PreviewSourcePixel()
{
    vec2 fraction = (gl_FragCoord.xy - vec2(typedPreviewMapping.outputRect.xy)) /
                    vec2(typedPreviewMapping.outputRect.zw);
    ivec2 pixel = ivec2(fraction * vec2(typedPreviewMapping.sourceRect.zw));
    return ivec2(typedPreviewMapping.sourceRect.xy) +
           clamp(pixel, ivec2(0), ivec2(typedPreviewMapping.sourceRect.zw) - 1);
}
