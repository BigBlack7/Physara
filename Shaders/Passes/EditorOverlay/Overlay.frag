#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require

#include <Interface/Fragment.glsl>

bool Inside(vec2 pixel, uvec4 rect)
{
    return all(greaterThanEqual(pixel, vec2(rect.xy))) && all(lessThan(pixel, vec2(rect.xy + rect.zw)));
}

// 稳定显示样点先在有效矩形内归一. 本轮 J 只在渲染像素空间加一次.
ivec2 SamplePixel(vec2 displayPixel)
{
    vec2 uv = (displayPixel - vec2(controls.displayRect.xy)) / vec2(controls.displayRect.zw);
    ivec2 first = ivec2(controls.renderRect.xy);
    ivec2 last = first + ivec2(controls.renderRect.zw) - 1;
    return clamp(ivec2(floor(vec2(first) + uv * vec2(controls.renderRect.zw) + controls.jitter.xy)), first, last);
}

bool VisibleDepth(float z, ivec2 pixel)
{
    return z >= 0.0 && z <= 1.0 && z >= texelFetch(sceneDepth, pixel, 0).r;
}

float SelectedAt(vec2 pixel)
{
    return Inside(pixel, controls.displayRect) ? texelFetch(selectedCoverage, SamplePixel(pixel), 0).r : 0.0;
}

// 在显示栅格上取四邻域. 从选中覆盖内部着色, 因此轮廓宽度以显示像素计.
float Outline(vec2 pixel)
{
    float selected = SelectedAt(pixel);
    float inside = min(min(SelectedAt(pixel - vec2(1, 0)), SelectedAt(pixel + vec2(1, 0))),
                       min(SelectedAt(pixel - vec2(0, 1)), SelectedAt(pixel + vec2(0, 1))));
    return max(0.0, selected - inside);
}

// 使用有限稳定投影上的近远射线与世界 XZ 平面相交. 同一位置用实际渲染投影求 Reverse-Z.
vec3 Grid(vec3 color, vec2 pixel, ivec2 samplePixel)
{
    vec2 uv = (pixel - vec2(controls.displayRect.xy)) / vec2(controls.displayRect.zw);
    vec2 ndc = uv * vec2(2.0, -2.0) + vec2(-1.0, 1.0);
    vec4 nearH = controls.viewFromStableClip * vec4(ndc, 1.0, 1.0);
    vec4 farH = controls.viewFromStableClip * vec4(ndc, 0.0, 1.0);
    vec3 origin = nearH.xyz / nearH.w;
    vec3 direction = normalize(farH.xyz / farH.w - origin);
    vec3 originWorld = (controls.gridFromView * vec4(origin, 1.0)).xyz;
    vec3 directionWorld = mat3(controls.gridFromView) * direction;
    float y = directionWorld.y;
    float t = -originWorld.y / (abs(y) < 1e-6 ? 1e-6 : y);
    vec3 world = originWorld + directionWorld * clamp(t, 0.0, 1000.0);
    vec2 spacing = max(fwidth(world.xz), vec2(1e-5));
    vec2 majorDistance = abs(fract(world.xz * 0.1 + 0.5) - 0.5) * 10.0;
    vec2 minorDistance = abs(fract(world.xz + 0.5) - 0.5);
    vec2 major = (1.0 - smoothstep(vec2(0.0), spacing * 1.25, majorDistance)) *
        (1.0 - smoothstep(vec2(1.0), vec2(4.0), spacing));
    vec2 minor = (1.0 - smoothstep(vec2(0.0), spacing, minorDistance)) *
        (1.0 - smoothstep(vec2(0.1), vec2(0.4), spacing));
    if (!(abs(y) >= 1e-6 && t >= 0.0 && t < 1000.0))
    {
        return color;
    }
    vec4 projected = controls.renderClipFromView * vec4(origin + direction * t, 1.0);
    if (!(projected.w > 0.0 && VisibleDepth(projected.z / projected.w, samplePixel)))
    {
        return color;
    }
    float alpha = max(max(major.x, major.y) * 0.42, max(minor.x, minor.y) * 0.23);
    alpha *= 1.0 - smoothstep(200.0, 1000.0, t);
    return mix(color, vec3(0.22, 0.28, 0.34), alpha);
}

void main()
{
    vec2 pixel = gl_FragCoord.xy;
    bool inside = Inside(pixel, controls.displayRect);
    if (vIcon.w == 0.0)
    {
        vec3 color = texelFetch(sceneColor, ivec2(pixel), 0).rgb;
        vec3 withGrid = Grid(color, pixel, SamplePixel(pixel));
        if (inside)
        {
            color = withGrid;
            if (controls.canvas.z != 0u)
            {
                color = mix(color, vec3(1.0, 0.31, 0.04), Outline(pixel));
            }
        }
        outColor = vec4(color, 1.0);
        return;
    }
    // 整枚图标共用锚点的遮挡结果. 当前片元的位置只决定矩形裁剪和图标笔画.
    if (!inside || !VisibleDepth(vIcon.z, SamplePixel(vIcon.xy)))
    {
        discard;
    }
    // 图标只表达实体类别和选择. 灯为菱形, 相机为带镜头开口的线框.
    vec2 p = abs(vLocal);
    bool light = abs(vIcon.w) == 1.0;
    float mark = light ? abs(p.x + p.y - 0.76) :
        min(abs(max(p.x * 0.8, p.y) - 0.53), abs(length(vLocal) - 0.24));
    if (abs(vIcon.w) == 3.0)
    {
        mark = min(abs(max(p.x * 0.8, p.y) - 0.53), abs(p.x + p.y - 0.34));
    }
    float alpha = 1.0 - smoothstep(0.045, 0.18, mark);
    vec3 color = vIcon.w < 0.0 ? vec3(1.0, 0.37, 0.06) :
        light ? vec3(0.98, 0.76, 0.29) : vec3(0.30, 0.75, 1.0);
    outColor = vec4(color, alpha);
}
