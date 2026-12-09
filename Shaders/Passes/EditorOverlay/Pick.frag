#version 450 core
#extension GL_GOOGLE_include_directive : require
#include <Interface/Fragment.glsl>
#include <Source/Material/StaticCoverage.glsl>

// x 是请求内的实体索引. y 非零时复现透明标记变体对零 alpha 的丢弃, 使 ID 与透射入口写深度的范围一致.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    if (IsMaskedCoverage() || vPickEntry.y != 0u)
    {
        float alpha = SampleBaseColor(gradients).a;
        ApplyCoverage(alpha);
        if (vPickEntry.y != 0u && !HasBlendCoverage(alpha))
        {
            discard;
        }
    }
    outPick = vPickEntry.x;
}
