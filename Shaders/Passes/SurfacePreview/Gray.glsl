// 范围只用于已通过覆盖和有效性判断的标量样点. 先做线性映射, UI 合成统一执行显示编码.
// CPU 按 FP32 检查端点和正跨度. 默认 [0, 1] 保留归一化取值, 超出观察范围的值在量化前饱和.
float PreviewGray(float value, vec2 endpoints)
{
    return clamp((value - endpoints.x) / (endpoints.y - endpoints.x), 0.0, 1.0);
}
