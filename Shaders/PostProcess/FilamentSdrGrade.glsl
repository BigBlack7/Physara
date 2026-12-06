/*
 * Copyright (C) 2020 The Android Open Source Project
 * Copyright (C) 2021 The Android Open Source Project
 * Licensed under the Apache License, Version 2.0 (the "License");
 * see ThirdParty/filament-display/LICENSE or http://www.apache.org/licenses/LICENSE-2.0.
 * This file adapts ToneMapper.cpp, ColorSpaceUtils and details/ColorGrading.cpp from
 * Filament b4dfdb073d5543d8569d37e0ee26f79cf794db14. The gamut clip is based on
 * https://bottosson.github.io/posts/gamutclipping/ and retains its notice below.
 *
 * Copyright (c) 2021 Björn Ottosson
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <Source/PostProcess/DisplayGradePrecision.glsl>

// 组合矩阵使用 CPU 固定算子按列完成 FP32 乘加后的系数.
const mat3 GradeRec2020ToAp0 = mat3(0.6686801910, 0.04490011930, 5.932087044e-10,
    0.1518176794, 0.8621603847, 0.02782751806, 0.1771632433, 0.1019073278, 1.051547170);
const mat3 GradeAp1ToRec2020 = mat3(1.041798711, -0.001683072071, -0.005210456438,
    -0.01074164547, 1.000350118, -0.02264482714, -0.006961971521, -0.001408174634, 0.9524440765);
const mat3 GradeRec2020ToRec709 = mat3(1.660213470, -0.1245520413, -0.01815502346,
    -0.5875642896, 1.132946134, -0.1006047949, -0.07282757759, -0.008348330855, 1.118831873);
const mat3 GradeAp1ToXyz = mat3(0.6624541811, 0.2722287168, -0.0055746495,
    0.1340042065, 0.6740817658, 0.0040607335, 0.1561876870, 0.0536895174, 1.0103391003);
const mat3 GradeXyzToAp1 = mat3(1.6410233797, -0.6636628587, 0.0117218943,
    -0.3248032942, 1.6153315917, -0.0082844420, -0.2364246952, 0.0167563477, 0.9883948585);
const mat3 GradeAp0ToAp1 = mat3(1.4514393161, -0.0765537734, 0.0083161484,
    -0.2365107469, 1.1762296998, -0.0060324498, -0.2149285693, -0.0996759264, 0.9977163014);
const vec3 GradeAp1Luma = vec3(0.272229, 0.674082, 0.0536895);

// 和 CPU 标量路径按相同的 FP32 顺序累加, 包括原色乘法的三个列向量.
precise vec3 GradeMultiply(mat3 matrix, vec3 v)
{
    precise vec3 sum = matrix[0] * v.x + matrix[1] * v.y;
    return sum + matrix[2] * v.z;
}

precise float GradeDot(vec3 a, vec3 b)
{
    precise vec3 products = a * b;
    return (products.x + products.y) + products.z;
}

precise vec3 GradeMix(vec3 a, vec3 b, float weight)
{
    return a * (1.0 - weight) + b * weight;
}

// 色域边界按标量路径舍入商. 余量修正补回 GPU 倒数近似在商上留下的误差.
precise float GradeBoundaryDivide(float numerator, float denominator)
{
    return GradeQuotient(vec2(numerator, 0.0), vec2(denominator, 0.0)).x;
}

// 固定 Filament ACES 的 glow、红色调整、RRT 曲线和 ODT 输出. 工作色已经预曝光, 倍率为 1.
precise vec3 GradeAces(vec3 rec2020, bool nearBoundary)
{
    vec3 ap0 = GradeMultiply(GradeRec2020ToAp0, rec2020);
    float low = max(1e-5, min(ap0.r, min(ap0.g, ap0.b)));
    float high = max(1e-5, max(ap0.r, max(ap0.g, ap0.b)));
    float saturation = (high - low) / max(1e-2, high);
    vec3 delta = ap0 - ap0.gbr;
    float yc = (ap0.r + ap0.g + ap0.b + 1.75 * sqrt(0.5 * dot(delta, delta))) / 3.0;
    float sigmoid = (saturation - 0.4) / 0.2;
    float t = max(1.0 - abs(sigmoid * 0.5), 0.0);
    float glow = 0.05 * (1.0 + sign(sigmoid) * (1.0 - t * t)) * 0.5;
    const float glowMid = 0.08;
    if (yc > (2.0 / 3.0) * glowMid)
    {
        glow = yc < 2.0 * glowMid ? glow * (glowMid / yc - 0.5) : 0.0;
    }
    ap0 *= 1.0 + glow;

    float hueX = 2.0 * ap0.r - ap0.g - ap0.b;
    float hueY = sqrt(3.0) * (ap0.g - ap0.b);
    float hue = (180.0 / 3.141592653589793) * (hueX == 0.0 ? sign(hueY) * 1.57079632679 : atan(hueY, hueX));
    if (hue < 0.0) hue += 360.0;
    if (hue > 180.0) hue -= 360.0;
    float weight = clamp(1.0 - abs(2.0 * hue / 135.0), 0.0, 1.0);
    float red = weight * weight * (3.0 - 2.0 * weight);
    ap0.r += red * red * saturation * (0.03 - ap0.r) * (1.0 - 0.82);

    vec3 ap1 = clamp(GradeMultiply(GradeAp0ToAp1, ap0), vec3(0.0), vec3(65504.0));
    ap1 = GradeMix(vec3(GradeDot(ap1, GradeAp1Luma)), ap1, 0.96);
    vec3 numerator = ap1 * (2.785085 * ap1 + 0.107772);
    vec3 denominator = ap1 * (2.936045 * ap1 + 0.887122) + 0.806889;
    vec3 rgbPost = nearBoundary ? vec3(GradeBoundaryDivide(numerator.r, denominator.r),
        GradeBoundaryDivide(numerator.g, denominator.g), GradeBoundaryDivide(numerator.b, denominator.b)) :
        numerator / denominator;
    vec3 xyz = GradeMultiply(GradeAp1ToXyz, rgbPost);
    float sum = max(xyz.x + xyz.y + xyz.z, 1e-5);
    vec2 xy = nearBoundary ? vec2(GradeBoundaryDivide(xyz.x, sum), GradeBoundaryDivide(xyz.y, sum)) : xyz.xy / sum;
    float incomingY = clamp(xyz.y, 0.0, 65504.0);
    const float gamma = 0.9811;
    float Y = nearBoundary && incomingY > 0.0 ?
        GradeExp(GradeProduct(GradeLog(vec2(incomingY, 0.0)), vec2(gamma, 0.0))).x : pow(incomingY, gamma);
    float y = max(xy.y, 1e-5);
    float ratio = nearBoundary ? GradeBoundaryDivide(Y, y) : Y / y;
    xyz = vec3(xy.x * ratio, Y, (1.0 - xy.x - xy.y) * ratio);
    vec3 linearCV = GradeMultiply(GradeXyzToAp1, xyz);
    linearCV = GradeMix(vec3(GradeDot(linearCV, GradeAp1Luma)), linearCV, 0.93);
    return GradeMultiply(GradeAp1ToRec2020, linearCV);
}

const mat3 GradeRec709ToLms = mat3(0.4122214708, 0.2119034982, 0.0883024619,
    0.5363325363, 0.6806995451, 0.2817188376, 0.0514459929, 0.1073969566, 0.6299787005);
const mat3 GradeLmsToLab = mat3(0.2104542553, 1.9779984951, 0.0259040371,
    0.7936177850, -2.4285922050, 0.7827717662, -0.0040720468, 0.4505937099, -0.8086757660);
const mat3 GradeLabToLms = mat3(1.0, 1.0, 1.0, 0.3963377774, -0.1055613458, -0.0894841775,
    0.2158037573, -0.0638541728, -1.2914855480);
const mat3 GradeLmsToRec709 = mat3(4.0767416621, -1.2684380046, -0.0041960863,
    -3.3077115913, 2.6097574011, -0.7034186147, 0.2309699292, -0.3413193965, 1.7076147010);
// 保留固定快照求交时使用的系数, 与最终 Oklab 解码的绿色行略有不同.
const mat3 GradeGamutBoundary = mat3(4.0767416621, -1.2681437731, -0.0041960863,
    -3.3077115913, 2.6097574011, -0.7034186147, 0.2309699292, -0.3413193965, 1.7076147010);
const float GradeGamutLower = -0.03;
const float GradeGamutUpper = 1.03;

// 沿固定色相求出最先接触目标色域下边界的饱和度, 以该比例得到 cusp 的亮度与色度.
vec2 GradeGamutCusp(vec2 hue, vec3 slope)
{
    float a = hue.x;
    float b = hue.y;
    vec3 weights;
    float s;
    if (-1.88170328 * a - 0.80936493 * b > 1.0)
    {
        s = 1.19086277 + 1.76576728 * a + 0.59662641 * b + 0.75515197 * a * a + 0.56771245 * a * b;
        weights = vec3(4.0767416621, -3.3077115913, 0.2309699292);
    }
    else if (1.81444104 * a - 1.19445276 * b > 1.0)
    {
        s = 0.73956515 - 0.45954404 * a + 0.08285427 * b + 0.12541070 * a * a + 0.14503204 * a * b;
        weights = vec3(-1.2681437731, 2.6097574011, -0.3413193965);
    }
    else
    {
        s = 1.35733652 - 0.00915799 * a - 1.15130210 * b - 0.50559606 * a * a + 0.00692167 * a * b;
        weights = vec3(-0.0041960863, -0.7034186147, 1.7076147010);
    }
    vec3 lms = 1.0 + s * slope;
    float f = dot(weights, lms * lms * lms);
    float f1 = dot(weights, 3.0 * slope * lms * lms);
    float f2 = dot(weights, 6.0 * slope * slope * lms);
    s -= f * f1 / (f1 * f1 - 0.5 * f * f2);
    lms = 1.0 + s * slope;
    vec3 rgb = GradeLmsToRec709 * (lms * lms * lms);
    float L = pow(1.0 / max(rgb.r, max(rgb.g, rgb.b)), 1.0 / 3.0);
    return vec2(L, L * s);
}

// Oklab 自适应投影沿色相求交. 下半部分用 cusp 三角形, 上半部分再做一步 Halley 修正.
vec3 GradeGamutMap(vec3 rgb)
{
    if (all(greaterThanEqual(rgb, vec3(GradeGamutLower))) && all(lessThanEqual(rgb, vec3(GradeGamutUpper))))
    {
        return rgb;
    }
    vec3 lms = GradeRec709ToLms * rgb;
    vec3 lab = GradeLmsToLab * (sign(lms) * pow(abs(lms), vec3(1.0 / 3.0)));
    float chroma = max(1e-5, length(lab.yz));
    vec2 hue = lab.yz / chroma;
    float Ld = lab.x - 0.5;
    float e1 = 0.5 + abs(Ld) + 0.05 * chroma;
    float L0 = 0.5 * (1.0 + sign(Ld) * (e1 - sqrt(e1 * e1 - 2.0 * abs(Ld))));

    vec3 slope = GradeLabToLms[1] * hue.x + GradeLabToLms[2] * hue.y;
    vec2 cusp = GradeGamutCusp(hue, slope);
    float dL = lab.x - L0;
    float t;
    if (dL * cusp.y - (cusp.x - L0) * chroma <= 0.0)
    {
        t = cusp.y * L0 / (chroma * cusp.x - cusp.y * dL);
    }
    else
    {
        t = cusp.y * (L0 - 1.0) / (chroma * (cusp.x - 1.0) - cusp.y * dL);
        vec3 dLms = dL + chroma * slope;
        lms = L0 * (1.0 - t) + t * lab.x + (t * chroma) * slope;
        vec3 f = GradeGamutBoundary * (lms * lms * lms) - 1.0;
        vec3 f1 = GradeGamutBoundary * (3.0 * dLms * lms * lms);
        vec3 f2 = GradeGamutBoundary * (6.0 * dLms * dLms * lms);
        vec3 u = f1 / (f1 * f1 - 0.5 * f * f2);
        const float unavailable = 3.402823466e+38;
        vec3 step = mix(vec3(unavailable), -f * u, greaterThanEqual(u, vec3(0.0)));
        t += min(step.r, min(step.g, step.b));
    }
    lms = L0 * (1.0 - t) + t * lab.x + (t * chroma) * slope;
    return GradeLmsToRec709 * (lms * lms * lms);
}

// 从 LUT 自己的请求取得输入矩阵和参数, 在同一限幅后的 HDR 范围内复算完整节点变换.
vec3 EvaluateDisplayGrade(vec3 hdr)
{
    vec3 rgb = max(displayRects.gradeInput * hdr, vec3(0.0));
    if (displayRects.gradeContrast != 1.0)
    {
        const float pivot = 0.4135884;
        const float scale = 0.244161 / log2(10.0);
        vec3 logC = scale * log2(5.555556 * rgb + 0.047996) + 0.386036;
        vec3 adjusted = pivot + displayRects.gradeContrast * (logC - pivot);
        rgb = (exp2((adjusted - 0.386036) / scale) - 0.047996) / 5.555556;
    }
    if (displayRects.gradeSaturation != 1.0)
    {
        float Y = dot(rgb, vec3(0.2627002, 0.6779981, 0.0593017));
        rgb = Y + displayRects.gradeSaturation * (rgb - Y);
    }
    precise vec3 mapped = GradeMultiply(GradeRec2020ToRec709, GradeAces(max(rgb, vec3(0.0)), false));
    // 仅在 float 舍入可能影响分支的邻域重新求值. 最终色域比较仍使用原来的包含等号的区间.
    const float roundingWindow = 0.0001;
    float lower = min(mapped.r, min(mapped.g, mapped.b));
    float upper = max(mapped.r, max(mapped.g, mapped.b));
    if (lower >= GradeGamutLower - roundingWindow && upper <= GradeGamutUpper + roundingWindow &&
        (lower <= GradeGamutLower + roundingWindow || upper >= GradeGamutUpper - roundingWindow))
    {
        mapped = GradeMultiply(GradeRec2020ToRec709, GradeAces(GradeWorkingNearBoundary(hdr), true));
    }
    vec3 display = clamp(GradeGamutMap(mapped), vec3(0.0), vec3(1.0));
    // 与烘焙节点一致, 零饱和度只保留显示线性亮度.
    return displayRects.gradeSaturation == 0.0 ? vec3(dot(display, vec3(0.2126, 0.7152, 0.0722))) : display;
}
