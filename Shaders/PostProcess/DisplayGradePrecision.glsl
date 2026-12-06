// 色域边界的重新求值需要保留创作参数的小量舍入残差. vec2 的 x 是主值, y 是余量.
// 按两个 FP32 分量运算, 仅在边界路径用来还原烘焙时的工作值, 最终仍交给固定的 FP32 ACES.

// 从主值之和还原本次加法丢失的低位, 加上两个输入的余量, 再分成新的主值和余量.
precise vec2 GradeSum(vec2 a, vec2 b)
{
    precise float sum = a.x + b.x;
    precise float part = sum - a.x;
    precise float error = ((a.x - (sum - part)) + (b.x - part)) + a.y + b.y;
    precise float rounded = sum + error;
    return vec2(rounded, error - (rounded - sum));
}

precise vec2 GradeProduct(vec2 a, vec2 b)
{
    precise float product = a.x * b.x;
    // 分离两个乘数的有效位, 让高低部分的乘积能够用 FP32 表示.
    float aHigh = uintBitsToFloat(floatBitsToUint(a.x) & 0xfffff000u);
    float bHigh = uintBitsToFloat(floatBitsToUint(b.x) & 0xfffff000u);
    precise float aLow = a.x - aHigh;
    precise float bLow = b.x - bHigh;
    precise float productError = ((aHigh * bHigh - product) + aHigh * bLow + aLow * bHigh) + aLow * bLow;
    precise float error = productError + (a.x * b.y + a.y * b.x);
    return GradeSum(vec2(product, 0.0), vec2(error, 0.0));
}

// 先估商, 再用被除数与回乘结果之差修正商的低位. 调用处须提供非零的除数主值.
precise vec2 GradeQuotient(vec2 a, vec2 b)
{
    precise float quotient = a.x / b.x;
    precise vec2 residual = GradeSum(a, -GradeProduct(b, vec2(quotient, 0.0)));
    return GradeSum(vec2(quotient, 0.0), vec2(residual.x / b.x, 0.0));
}

const vec2 GradeLn2 = vec2(0.6931471825, -1.904654212e-9);

// 对正数求对数. 缩放尾数到 [1/sqrt(2), sqrt(2)) 后用 atanh 级数保留 float 舍入前的余量.
precise vec2 GradeLog(vec2 value)
{
    int exponent;
    float mantissa = frexp(value.x, exponent);
    exponent -= int(mantissa < 0.7071067812);
    vec2 scaled = ldexp(value, ivec2(-exponent));
    vec2 ratio = GradeQuotient(GradeSum(scaled, vec2(-1.0, 0.0)), GradeSum(scaled, vec2(1.0, 0.0)));
    vec2 square = GradeProduct(ratio, ratio);
    vec2 series = vec2(0.0);
    for (int n = 15; n >= 1; n -= 2)
    {
        vec2 coefficient = GradeQuotient(vec2(1.0, 0.0), vec2(float(n), 0.0));
        series = GradeSum(coefficient, GradeProduct(square, series));
    }
    return GradeSum(GradeProduct(GradeLn2, vec2(float(exponent), 0.0)), GradeProduct(2.0 * ratio, series));
}

// 去掉最接近的 ln(2) 整数倍后, 对短区间内的余量求指数.
precise vec2 GradeExp(vec2 value)
{
    float exponent = floor(value.x / GradeLn2.x + 0.5);
    vec2 reduced = GradeSum(value, GradeProduct(GradeLn2, vec2(-exponent, 0.0)));
    vec2 series = vec2(1.0, 0.0);
    for (int n = 12; n >= 1; --n)
    {
        vec2 term = GradeQuotient(GradeProduct(reduced, series), vec2(float(n), 0.0));
        series = GradeSum(vec2(1.0, 0.0), term);
    }
    return ldexp(series, ivec2(int(exponent)));
}

// 白平衡矩阵及调色请求的两部分随实际 LUT 绑定. 在进入 ACES 前统一舍入工作色.
precise vec3 GradeWorkingNearBoundary(vec3 hdr)
{
    const vec2 A = vec2(5.555555820, 1.795349078e-7);
    const vec2 B = vec2(0.04799599946, 5.445480178e-10);
    // (LogC 中灰 - LogC 偏置) * ln(10) / LogC 斜率.
    const vec2 logPivot = vec2(0.2598356903, 1.452588094e-8);
    const vec2 luma[3] = vec2[3](vec2(0.2627002001, -8.087158720e-11),
        vec2(0.6779981256, -2.555313117e-8), vec2(0.05930170044, -4.430293910e-10));
    vec2 contrast = vec2(displayRects.gradeContrast, displayRects.gradeContrastResidual);
    vec2 saturation = vec2(displayRects.gradeSaturation, displayRects.gradeSaturationResidual);
    vec2 offset = GradeProduct(logPivot, GradeSum(vec2(1.0, 0.0), -contrast));
    vec2 channels[3];
    vec2 luminance = vec2(0.0);
    for (int row = 0; row < 3; ++row)
    {
        vec2 linear = vec2(0.0);
        for (int column = 0; column < 3; ++column)
        {
            vec2 coefficient = vec2(displayRects.gradeInput[column][row], displayRects.gradeInputResidual[column][row]);
            linear = GradeSum(linear, GradeProduct(coefficient, vec2(hdr[column], 0.0)));
        }
        if (linear.x < 0.0) linear = vec2(0.0);
        if (contrast != vec2(1.0, 0.0))
        {
            vec2 base = GradeSum(GradeProduct(linear, A), B);
            vec2 exponent = GradeSum(GradeProduct(GradeLog(base), contrast), offset);
            linear = GradeQuotient(GradeSum(GradeExp(exponent), -B), A);
        }
        channels[row] = linear;
        luminance = GradeSum(luminance, GradeProduct(linear, luma[row]));
    }
    vec3 result;
    for (int channel = 0; channel < 3; ++channel)
    {
        vec2 linear = channels[channel];
        if (saturation != vec2(1.0, 0.0))
        {
            linear = GradeSum(luminance, GradeProduct(saturation, GradeSum(linear, -luminance)));
        }
        result[channel] = max(0.0, linear.x);
    }
    return result;
}
