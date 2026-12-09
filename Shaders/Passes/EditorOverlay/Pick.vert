#version 450 core
#extension GL_GOOGLE_include_directive : require
#include <Interface/Vertex.glsl>
#include <Source/Geometry/StaticVertexFetch.glsl>

// 共用静态实例变换. 第二路实例属性只提供本次拾取身份及实际透明覆盖模式.
void main()
{
    FetchStaticVertex();
    vPickEntry = aPickEntry;
}
