#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "OverlayDepth.glsl"

// 仅保留锚点可见的候选. 同次实例绘制保持接受叠加的覆盖顺序.
void main()
{
    ivec2 pixel = OverlaySamplePixel(vAnchor.xy, controls.displayRect, controls.renderRect, controls.jitter.xy);
    if (!VisibleOverlayDepth(vAnchor.z, pixel))
    {
        discard;
    }
    outPick = vIndex;
}
