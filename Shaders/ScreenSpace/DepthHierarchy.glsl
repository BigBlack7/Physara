// 取样值来自主相机的 [0,1] Reverse-Z. 负值只表示该格没有覆盖.
const float NoHierarchyDepth = -1.0;

bool HasHierarchyDepth(float depth)
{
    return depth >= 0.0;
}

ivec2 HierarchyPixel(ivec2 localPixel, int mip, ivec2 extent)
{
    // 奇数尾行列逐级并入最后一个格; 取样坐标沿用完全相同的区域划分.
    return min(localPixel >> mip, extent - 1);
}
