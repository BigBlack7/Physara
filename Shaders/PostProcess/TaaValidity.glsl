// TAA 写入, 历史重投影和整数预览共用的 R8_UINT 位定义.
// 低两位描述 raw 中心的覆盖和反应性. 第 2 位描述同索引稳定色的整个重建足迹是否可靠.
const uint RawCoverage = 1u;
const uint RawReactive = 2u;
const uint StableReliable = 4u;
