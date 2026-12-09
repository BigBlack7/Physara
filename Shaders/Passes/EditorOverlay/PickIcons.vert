#version 450 core
#extension GL_GOOGLE_include_directive : require
#include <Interface/Vertex.glsl>

// CPU 已筛入命中的四边形. 每个候选仅需要覆盖本次 scissor 的一个像素.
void main()
{
    const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0);
    vAnchor = aAnchor;
    vIndex = aIndex;
}
