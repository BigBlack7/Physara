#version 450 core
#extension GL_GOOGLE_include_directive : require

#include <Interface/Vertex.glsl>

// 第零个实例拷贝显示画布并合成网格和轮廓. 后续实例以显示像素为单位绘制各自图标.
void main()
{
    const vec2 Corners[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1),
        vec2(0, 1), vec2(1, 0), vec2(1, 1));
    vec2 corner = Corners[gl_VertexIndex];
    vec2 canvas = vec2(controls.canvas.xy);
    vIcon = aAnchor;
    vLocal = corner * 2.0 - 1.0;
    vec2 pixel = vIcon.w == 0.0 ? canvas * corner : vIcon.xy + float(OverlayIconRadius) * vLocal;
    vec2 ndc = pixel / canvas * vec2(2.0, -2.0) + vec2(-1.0, 1.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
