// 景深各级使用有效图像的局部坐标. Reverse-Z 深度的 -1 专用于无覆盖的远背景.
const float DofBackground = -1.0;
const float DofMaxHdr = 65504.0;
const float DofMinRadius = 0.25;
const float DofNearFullRadius = 1.5;
const float DofNearHalfRadius = 2.0;

// 基线用冻结的矩形派生各级尺寸, 与图声明的向上取整规则一致.
ivec2 DofHalfExtent()
{
    return (ivec2(dofControls.renderRect.zw) + 1) / 2;
}

ivec2 DofTileExtent()
{
    return (DofHalfExtent() + int(DofTileSize) - 1) / int(DofTileSize);
}

// 纵向 CoC 乘此比例后得到渲染栅格上的两轴半径, 映射到显示像素时为圆.
vec2 DofRadiusScale()
{
    return dofControls.maxRadius / dofControls.maxRadius.y;
}

// 有效有限视深的纵向 CoC. 先限制 raw 差, 保留焦点余量并避免半径乘法溢出.
float DofRadiusAtDepth(float raw)
{
    float delta = (dofControls.focusRaw.x - raw) + dofControls.focusRaw.y;
    float maxRadius = dofControls.maxRadius.y;
    float limit = maxRadius / dofControls.radiusPerRaw;
    return abs(delta) >= limit ? sign(delta) * maxRadius : delta * dofControls.radiusPerRaw;
}

// 远层每轴至多七个抽头. 半径超过三格时, 渐进地把相邻格的面积纳入候选.
vec2 DofFarPrefilterBorder(vec2 radius)
{
    return clamp(radius - 3.0, vec2(0.0), vec2(1.0));
}

// 近源把相同份额的预乘色和覆盖交给孔径过滤, 其余份额在原像素保持清晰.
float DofNearBlurWeight(float radius)
{
    return smoothstep(DofMinRadius, DofNearFullRadius, radius);
}

// 使用较长渲染轴的像素半径. 一格附近的散景在全分辨率形成, 随半径增大过渡到半分辨率.
float DofNearHalfWeight(float radius)
{
    return smoothstep(DofNearFullRadius, DofNearHalfRadius, radius);
}

// 三个参数都使用纵向半径的度量. feather 表示孔径边缘从满权重衰减到零的宽度.
float DofApertureWeight(float radius, float distance, float feather)
{
    return clamp((radius - distance) / feather + 0.5, 0.0, 1.0);
}

// 最长轴半径不超过 1.5 格时, 圆及其边缘权重至多覆盖中心、两轴和四个角.
float DofApertureMass3x3(float radius, vec2 inverseScale)
{
    float feather = min(inverseScale.x, inverseScale.y);
    return DofApertureWeight(radius, 0.0, feather) + 2.0 * (DofApertureWeight(radius, inverseScale.x, feather) +
        DofApertureWeight(radius, inverseScale.y, feather)) +
        4.0 * DofApertureWeight(radius, length(inverseScale), feather);
}

// 半分辨率近层的小核按离散权重归一. 较大来源用椭圆面积, 极窄轴保留长轴的一格宽离散足迹.
float DofNearApertureArea(float radius, vec2 scale)
{
    const float pi = 3.141592653589793;
    vec2 axes = radius * scale;
    float longest = max(axes.x, axes.y);
    float area = max(max(1.0, 2.0 * longest), pi * axes.x * axes.y);
    return longest >= 1.5 ? area :
        mix(DofApertureMass3x3(radius, 1.0 / scale), area, smoothstep(1.0, 1.5, longest));
}

// 半分辨率末格有单像素时, 将其中心向内移四分之一格. 偶数尺寸保留常规 texel 中心.
vec2 DofLastHalfCenter()
{
    return min(vec2(DofHalfExtent() - 1), 0.5 * vec2(dofControls.renderRect.zw) - 0.75);
}

// 镜头输入像素的局部中心对应到当前采样栅格. 空间 AA 的两张图使用相同栅格, 偏移为零.
ivec2 DofSamplePixel(ivec2 local)
{
    ivec2 last = ivec2(dofControls.renderRect.zw) - 1;
    ivec2 samplePixel = ivec2(floor(vec2(local) + 0.5 + dofControls.jitterPixels));
    return ivec2(dofControls.renderRect.xy) + clamp(samplePixel, ivec2(0), last);
}

bool DofInside(ivec2 pixel, ivec2 extent)
{
    return all(greaterThanEqual(pixel, ivec2(0))) && all(lessThan(pixel, extent));
}

// 比较分层后保留的代表性深度. source 和 receiver 均来自 CoC 的第二通道.
bool DofInFront(float source, float receiver)
{
    // 有限远面 raw 0 依然遮挡背景. 同一表面允许少量深度量化和局部斜率变化.
    return receiver < 0.0 ||
        (source >= 0.0 && (source >= receiver || receiver - source <= receiver * 0.0002));
}

vec3 DofFiniteColor(vec3 color)
{
    return any(isnan(color)) || any(isinf(color)) ? vec3(0.0) : clamp(color, vec3(0.0), vec3(DofMaxHdr));
}
