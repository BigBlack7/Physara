// KHR_materials_iridescence 锁定规范的两界面, 两阶光谱灵敏度近似. 来源见 Architecture.md K23.
// 输入厚度为 nm, 外侧 IOR 为 1, 返回线性 Rec.709 反射率. 上层清漆在波瓣之外合成.

// OPD 对应光谱相位, 以拟合的高斯灵敏度积分得到 XYZ, 再转换到线性工作色域.
vec3 FilmSensitivity(float opticalPathNm, vec3 shift)
{
    const float twoPi = 6.283185307179586;
    const vec3 amplitudes = vec3(5.4856e-13, 4.4201e-13, 5.2481e-13);
    const vec3 frequencies = vec3(1.6810e6, 1.7953e6, 2.2084e6);
    const vec3 variances = vec3(4.3278e9, 9.3046e9, 6.6121e9);
    const mat3 xyzToRec709 = mat3(3.2404542, -0.9692660, 0.0556434,
                                 -1.5371385, 1.8760108, -0.2040259,
                                 -0.4985314, 0.0415560, 1.0572252);
    float phase = (twoPi * 1e-9) * opticalPathNm;
    float squared = phase * phase;
    vec3 xyz = amplitudes * sqrt(twoPi * variances) *
        cos(frequencies * phase + shift) * exp(-variances * squared);
    xyz.x += 9.7470e-14 * sqrt(twoPi * 4.5282e9) *
        cos(2.2399e6 * phase + shift.x) * exp(-4.5282e9 * squared);
    return xyzToRec709 * (xyz / 1.0685e-7);
}

// 将 1 - (1 - cosine)^5 因式分解, 保留掠射处与入射余弦成正比的小量.
float FilmSchlickComplement(float cosine)
{
    float grazing = 1.0 - cosine;
    float squared = grazing * grazing;
    return cosine * ((1.0 + grazing) * (1.0 + squared) + squared * squared);
}

// Snell 以倒数及 1 - eta 的分式求值. 等折射率掠射时仍保留入射余弦的平方项.
float ThinFilmTransmittedCosine(float filmIor, float cosine)
{
    float eta = 1.0 / filmIor;
    float refracted = eta * cosine;
    float delta = (filmIor - 1.0) / filmIor;
    return sqrt(min(fma(delta, 1.0 + eta, refracted * refracted), 1.0));
}

// 厚度严格为正, 入射余弦在 [0, 1] 内. 直接求 1 - F, 供接近全反射时的等效 F0 反解.
vec3 ThinFilmReflectanceLoss(vec3 baseF0, float ior, float thicknessNm, float cosine, float schlickComplement)
{
    // 固定参考在极薄膜处连续移除第一界面. 先求透过的小量, 再构造界面反射.
    float filmIor = mix(1.0, ior, smoothstep(0.0, 0.03, thicknessNm));
    float transmittedCosine = ThinFilmTransmittedCosine(filmIor, cosine);
    float twiceDenominatorInverse = 2.0 / (filmIor + 1.0);
    float transmission = twiceDenominatorInverse * (2.0 - twiceDenominatorInverse) * schlickComplement;

    vec3 root = sqrt(clamp(baseF0, vec3(0.0), vec3(0.9999)));
    vec3 baseIor = (1.0 + root) / (1.0 - root);
    vec3 secondAmplitude = (baseIor - filmIor) / (baseIor + filmIor);
    vec3 secondTransmission = fma(-secondAmplitude, secondAmplitude, vec3(1.0)) *
        FilmSchlickComplement(transmittedCosine);
    // 往返损失为 1 - r12*r23. 用两次透过求它, 避免从接近 1 的反射率相减.
    vec3 roundTripLoss = clamp(transmission + (1.0 - transmission) * secondTransmission,
                              vec3(1.0 - 0.9999), vec3(1.0 - 1e-5));
    vec3 repeatedReflectance = (transmission * transmission) * (1.0 - secondTransmission) / roundTripLoss;
    vec3 loss = transmission - repeatedReflectance;

    // OPD>=25000 nm 时最慢的高斯项也低于 FP32 幅度. 先约束乘积再计算相位.
    const float halfPathLimit = 12500.0;
    float projectedIor = filmIor * transmittedCosine;
    bool evaluateInterference = projectedIor <= 1.0 ? projectedIor * thicknessNm <= halfPathLimit :
        thicknessNm <= halfPathLimit / projectedIor;
    if (evaluateInterference)
    {
        const float pi = 3.141592653589793;
        float opd = 2.0 * (projectedIor * thicknessNm);
        vec3 phaseShift = pi + mix(vec3(0.0), vec3(pi), lessThan(baseIor, vec3(filmIor)));
        vec3 amplitudeRatio = sqrt(1.0 - roundTripLoss);
        vec3 first = -loss * amplitudeRatio;
        loss -= 2.0 * (first * FilmSensitivity(opd, phaseShift) +
            first * amplitudeRatio * FilmSensitivity(2.0 * opd, 2.0 * phaseShift));
    }
    return clamp(loss, vec3(0.0), vec3(1.0));
}

// 未按金属度混合的介质及金属端点. 两种求值入口分别用它传反射率或反射亏量.
struct FilmReflectance
{
    vec3 dielectric;
    vec3 metal;
};

// 先分别使用已加权的介质 F0 和线性金属基色. 未参与当前材质的端点保持零反射.
FilmReflectance EvaluateFilmLoss(PixelParams pixel, float cosine, float schlickComplement)
{
    float ior = pixel.iridescence.y;
    float thickness = pixel.iridescence.z;
    FilmReflectance result = FilmReflectance(vec3(1.0), vec3(1.0));
    if (pixel.metallic < 1.0)
    {
        result.dielectric = ThinFilmReflectanceLoss(pixel.dielectricF0 * pixel.specularWeight, ior, thickness,
                                                   cosine, schlickComplement);
    }
    if (pixel.metallic > 0.0)
    {
        result.metal = ThinFilmReflectanceLoss(pixel.baseColor, ior, thickness, cosine, schlickComplement);
    }
    return result;
}

// 逐灯 LoH 入口将反射亏量还原为线性反射率. 视向补偿直接使用亏量.
FilmReflectance EvaluateFilm(PixelParams pixel, float cosine)
{
    FilmReflectance loss = EvaluateFilmLoss(pixel, cosine, FilmSchlickComplement(cosine));
    return FilmReflectance(1.0 - loss.dielectric, 1.0 - loss.metal);
}
