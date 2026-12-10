#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/TypedPreview.glsl>

// 输入已是 mip 0 指定面的二维视图, 直接沿烘焙面坐标读取, 无需再应用天空相机旋转.
// 逐通道压缩非负辐亮度, 写入线性 RGBA8. 最终显示编码由 UI 合成目标完成.
void main()
{
    vec3 radiance = max(texelFetch(typedEnvironment, PreviewSourcePixel(), 0).rgb, vec3(0.0));
    outColor = vec4(radiance / (vec3(1.0) + radiance), 1.0);
}
