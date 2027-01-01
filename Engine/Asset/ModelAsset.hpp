#pragma once

/// @file
/// @brief glTF 静态模型的拥有型 CPU 数据. 索引只在所属模型版本内有效.
/// sourceIndex/sourceSlot 保留源文件身份, 其它索引指向本记录的紧凑表; 不引用解析器或 GPU 对象.

#include <algorithm>
#include <array>
#include <chrono>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <Asset/AssetManager.hpp>

namespace Physara::Asset
{
    /// @brief 源局部变换. matrix 存在时使用列主序仿射矩阵, 否则使用 TRS (旋转为 xyzw).
    struct ModelTransform
    {
        std::array<double, 3> translation{};
        std::array<double, 4> rotation{0, 0, 0, 1};
        std::array<double, 3> scale{1, 1, 1};
        std::optional<std::array<double, 16>> matrix;
    };

    /// @brief 网格局部空间的静态顶点, 保留源右手系和 UV 原点约定. color 是线性乘数.
    /// normal 对有效表面可用; tangent/uv 的有效性由所属 Primitive 的标志决定.
    struct ModelVertex
    {
        std::array<float, 3> position{};
        std::array<float, 3> normal{};
        std::array<float, 4> tangent{};
        std::array<std::array<float, 2>, 2> uv{};
        std::array<float, 4> color{1, 1, 1, 1};
    };

    /// @brief 有效三角形所用顶点的局部 AABB, 不包含被剔除的面或未引用顶点.
    struct ModelBounds
    {
        std::array<float, 3> minimum;
        std::array<float, 3> maximum;
    };

    /// @brief 三角形以模型局部绕序存储. 空表面保留源槽, 且不具备 bounds.
    /// indices 索引本 Primitive 的 vertices, material 索引 ModelRecord::materials.
    /// 拆顶点后源顶点下标不再稳定, 实例负缩放的绕序和 handedness 调整留给下游.
    struct ModelPrimitive
    {
        std::uint32_t sourceSlot{};
        std::uint32_t material{};
        std::array<bool, 2> hasUv{};
        bool hasTangent{};
        bool hasSourceTangent{}; ///< 源 NORMAL/TANGENT 配对有效, 可独立于基底 normal 槽提供框架.
        std::optional<ModelBounds> bounds;
        std::vector<ModelVertex> vertices;
        std::vector<std::uint32_t> indices;
        Core::Sha256Digest geometryFingerprint{}; ///< 导入时有效顶点和索引的比较依据, 不参与持久化.
    };

    /// @brief 一个被选中节点引用的源 mesh, primitives 保持源槽顺序, 多个节点可共享此表项.
    struct ModelMesh
    {
        std::uint32_t sourceIndex{};
        std::vector<ModelPrimitive> primitives;
    };

    /// @brief 保留 glTF 的采样枚举和未指定的 filter. 具体 GPU 采样器由下游创建.
    struct ModelSampler
    {
        std::optional<std::uint32_t> sourceIndex;
        std::optional<std::uint32_t> minFilter;
        std::optional<std::uint32_t> magFilter;
        std::uint32_t wrapS = 10497;
        std::uint32_t wrapT = 10497;
    };

    /// @brief 由源 image 下标去重的单层像素, 颜色域由各材质槽决定而非图像本身决定.
    struct ModelImage
    {
        std::uint32_t sourceIndex;
        Rgba8Image pixels;
        Core::Sha256Digest pixelFingerprint{}; ///< 对照采用前后实际解码像素, 不作为图像身份.
    };

    /// @brief glTF texture 到本记录 image/sampler 表的关联, 不合并不同采样器的纹理身份.
    struct ModelTexture
    {
        std::uint32_t sourceIndex;
        std::uint32_t image;
        std::uint32_t sampler;
    };

    /// @brief 材质槽顺序. 扩展槽接在核心槽之后, sheen 颜色使用 sRGB RGB, 粗糙度使用线性 A.
    enum class MaterialSlot
    {
        BaseColor,
        MetallicRoughness,
        Normal,
        Occlusion,
        Emissive,
        Specular,
        SpecularColor,
        Clearcoat,
        ClearcoatRoughness,
        ClearcoatNormal,
        SheenColor,
        SheenRoughness,
        Anisotropy,
        Iridescence,
        IridescenceThickness,
        Transmission,
        VolumeThickness,
        Count
    };

    /// @brief texture 和 texCoord 引用所属模型的纹理与顶点集. UV 变换不烘进几何.
    /// texCoord 已采用 KHR_texture_transform 的覆盖值; 变换顺序为 scale, rotation, offset.
    /// domain 只描述 RGB 解释. 覆盖 A 结合 alphaMode, specular 强度和 sheen 粗糙度的 A 是独立数据.
    struct ModelTextureSlot
    {
        std::uint32_t texture{};
        std::uint32_t texCoord{};
        ImageUse use{};
        ImageDomain domain{};
        AlphaMeaning alpha{};
        std::array<float, 2> offset{};
        std::array<float, 2> scale{1, 1};
        float rotationRadians{};
        bool hasTransformExtension = false; ///< 显式缺省变换也保留声明身份.

        /// 仅在同一份已解码的模型内排序. texture 下标不能跨版本直接比较.
        auto operator<=>(const ModelTextureSlot &) const = default;
    };

    enum class ModelAlpha
    {
        Opaque,
        Mask,
        Blend
    };

    /// @brief 文件级扩展报告目录, 包含只支持核心回退的旧 specular-glossiness.
    /// 扩展名, 声明状态和源材质状态共用此顺序.
    enum class ModelExtension : std::uint8_t
    {
        PunctualLights, Unlit, EmissiveStrength, TextureTransform, Ior, Specular, Clearcoat, Sheen,
        Anisotropy, Iridescence, SpecularGlossiness, Transmission, Volume, Dispersion, Count
    };

    inline constexpr std::array<std::string_view, static_cast<std::size_t>(ModelExtension::Count)> ModelExtensionNames{
        "KHR_lights_punctual", "KHR_materials_unlit", "KHR_materials_emissive_strength", "KHR_texture_transform",
        "KHR_materials_ior", "KHR_materials_specular", "KHR_materials_clearcoat", "KHR_materials_sheen",
        "KHR_materials_anisotropy", "KHR_materials_iridescence", "KHR_materials_pbrSpecularGlossiness",
        "KHR_materials_transmission", "KHR_materials_volume", "KHR_materials_dispersion"};

    enum class ModelExtensionDeclaration : std::uint8_t { Absent, Optional, Required };

    /// @brief 固定源材质的 CPU 结论. Inactive 保留声明和有效数据, Omitted 表示使用可定位的回退.
    enum class SourceExtensionSupport : std::uint8_t { Absent, Omitted, Inactive, Validated };
    using SourceMaterialExtensions = std::array<SourceExtensionSupport, ModelExtensionNames.size()>;

    /// @brief 固定源材质省略可选各向异性时的冲突层. 清漆与 sheen 都冲突时优先记录清漆.
    enum class AnisotropySourceFallback : std::uint8_t
    {
        None,
        Clearcoat,
        Sheen
    };

    /// @brief 固定材质省略可选薄膜时实际保留的冲突层.
    enum class IridescenceSourceFallback : std::uint8_t
    {
        None,
        Sheen,
        Anisotropy
    };

    /// @brief 活动薄壁透射超出本配方范围时, 保存对实际覆盖或叠层的诊断.
    enum class TransmissionConflict : std::uint8_t { None, Blend, Layers };

    inline constexpr char VolumeDependencyReason[] = "Volume requires supported transmission on the same material";
    inline constexpr char DispersionDependencyReason[] = "Dispersion requires supported volume on the same material";
    inline constexpr char DispersionValueReason[] = "Dispersion must be a representable nonnegative float";

    /// @brief 世界空间的衰减距离, 单位为米. 无有限值表示无限距离.
    struct VolumeDistance
    {
        std::optional<float> meters;

        bool operator==(const VolumeDistance &) const = default;
    };

    /// @brief 先校验宽值, 避免缩窄把无效数值当成零或丢失正值的含义.
    [[nodiscard]] inline std::optional<float> NarrowNonnegativeFloat(double value) noexcept
    {
        if (!(value >= 0 && value <= std::numeric_limits<float>::max()))
        {
            return std::nullopt;
        }
        const auto narrowed = static_cast<float>(value);
        return value > 0 && narrowed == 0 ? std::nullopt : std::optional{narrowed};
    }

    /// @brief 从已校验的中心 IOR 和 20/Abbe 派生红光与蓝光端点, 绿光仍用输入 IOR.
    /// @note Khronos RGB 近似. 兼容 IOR 保持原值, 红端至少为 1, 蓝端按 FP32 范围交付.
    [[nodiscard]] inline std::array<float, 2> DispersionIorEndpoints(float ior, float dispersion) noexcept
    {
        if (ior <= 1 || dispersion == 0)
        {
            return {ior, ior};
        }
        const double center = ior;
        const double spread = (center - 1) * 0.025 * dispersion;
        return {static_cast<float>(std::max(1.0, center - spread)),
                static_cast<float>(std::min(double(std::numeric_limits<float>::max()), center + spread))};
    }

    /// @brief 无金属度图且金属因子为 1 时没有介质份额. 有图时保留可能透射的颜色需求.
    [[nodiscard]] constexpr bool HasTransmissionEffect(float factor, float metallic, bool metallicTexture) noexcept
    {
        return factor > 0 && (metallic < 1 || metallicTexture);
    }

    /// @brief 用已经合成的覆盖和活动层判定薄壁透射组合, 供源导入和实例事务共用.
    [[nodiscard]] constexpr TransmissionConflict ThinTransmissionConflict(ModelAlpha alpha, bool hasLayers) noexcept
    {
        if (alpha == ModelAlpha::Blend)
        {
            return TransmissionConflict::Blend;
        }
        return hasLayers ? TransmissionConflict::Layers : TransmissionConflict::None;
    }

    /// @brief 返回该固定源省略或实例覆盖拒绝使用的原因.
    [[nodiscard]] constexpr const char *TransmissionConflictReason(TransmissionConflict conflict) noexcept
    {
        switch (conflict)
        {
        case TransmissionConflict::Blend: return "Thin transmission combined with BLEND coverage is unsupported";
        case TransmissionConflict::Layers:
            return "Thin transmission combined with active clearcoat, sheen, anisotropy or iridescence is unsupported";
        default: return nullptr;
        }
    }

    /// @brief 根据已验证的因子和当前厚度来源判定是否需要薄膜颜色. 无厚度图时只使用 maximum.
    [[nodiscard]] constexpr bool HasIridescenceEffect(float factor, float minimumNm, float maximumNm,
                                                       bool hasThicknessTexture) noexcept
    {
        return factor > 0 && (maximumNm > 0 || (hasThicknessTexture && minimumNm > 0));
    }

    /// @brief 返回本薄膜 profile 与已选其它基底波瓣的冲突.
    [[nodiscard]] constexpr IridescenceSourceFallback IridescenceConflict(bool sheen, float anisotropy) noexcept
    {
        if (sheen)
        {
            return IridescenceSourceFallback::Sheen;
        }
        return anisotropy > 0 ? IridescenceSourceFallback::Anisotropy : IridescenceSourceFallback::None;
    }

    /// @brief 返回与固定材质降级或实例编辑拒绝对应的诊断.
    [[nodiscard]] constexpr const char *IridescenceConflictReason(IridescenceSourceFallback conflict) noexcept
    {
        switch (conflict)
        {
        case IridescenceSourceFallback::Sheen: return "Iridescence combined with active sheen is unsupported";
        case IridescenceSourceFallback::Anisotropy: return "Iridescence combined with active anisotropy is unsupported";
        default: return nullptr;
        }
    }

    /// @brief 核心材质及本阶段支持的扩展值. 因子在线性域, slots 缺席时按 glTF 缺省采样值解释.
    /// sourceIndex 缺席表示未指定材质的标准缺省; unlit 只保留参与采样的基础颜色槽.
    struct ModelMaterial
    {
        std::optional<std::uint32_t> sourceIndex;
        std::array<float, 4> baseColor{1, 1, 1, 1};
        std::array<float, 3> emissive{};
        float metallic = 1;
        float roughness = 1;
        float normalScale = 1;
        float occlusionStrength = 1;
        float emissiveStrength = 1;
        ModelAlpha alphaMode = ModelAlpha::Opaque;
        float alphaCutoff = 0.5f;
        bool doubleSided = false;
        bool unlit = false;
        std::array<std::optional<ModelTextureSlot>, static_cast<std::size_t>(MaterialSlot::Count)> slots;
        float ior = 1.5f; ///< 源中的零值保留兼容模式, 大于等于 1 的值是物理折射率.
        float specularFactor = 1;
        std::array<float, 3> specularColorFactor{1, 1, 1};
        bool hasIorExtension = false; ///< 空扩展对象仍表示启用相应材质模型.
        bool hasSpecularExtension = false;
        float clearcoatFactor{};
        float clearcoatRoughnessFactor{};
        float clearcoatNormalScale = 1;
        bool hasClearcoatExtension = false; ///< 空扩展保留声明身份, 缺省层权重为零.
        bool hasSpecularGlossinessExtension = false; ///< 核心回退仍保留源声明, 用于报告及实例扩展排斥.
        std::array<float, 3> sheenColorFactor{};
        float sheenRoughnessFactor{};
        bool hasSheenExtension = false; ///< 保留源声明, 有效颜色因子决定是否准备 sheen 受光.
        float anisotropyStrength{}; ///< [0, 1] 的源因子. 方向图 B 在片元采样后才参与强度计算.
        float anisotropyRotation{}; ///< 源弧度, 正向从切线转向副切线.
        bool hasAnisotropyExtension = false; ///< 通过组合检查的源声明, 包含零强度.
        AnisotropySourceFallback anisotropySourceFallback{}; ///< 随固定模型保留, 独立于实例覆盖和摘要容量.
        float iridescenceFactor{}; ///< [0, 1] 的源值, 在颜色片元乘以强度图的 R.
        float iridescenceIor = 1.3f; ///< 大于等于 1 的薄膜折射率, 独立于基底 IOR.
        float iridescenceThicknessMinimum = 100.f; ///< nm, 对应厚度图 G=0.
        float iridescenceThicknessMaximum = 400.f; ///< nm, 对应厚度图 G=1 或无图, 可小于 minimum.
        bool hasIridescenceExtension = false; ///< 合法的源声明, 包含零效果.
        IridescenceSourceFallback iridescenceSourceFallback{}; ///< 固定源的局部降级, 与实例覆盖独立.
        float transmissionFactor{}; ///< [0, 1] 的介质透射份额, 片元乘以线性 R.
        bool hasTransmissionExtension = false; ///< 通过源校验的声明, 包含零效果.
        TransmissionConflict transmissionSourceFallback{}; ///< 可选透射省略原因, 属于固定源材质.
        float thicknessFactor{}; ///< mesh 空间厚度, 乘该材质的线性 G.
        std::array<float, 3> attenuationColor{1, 1, 1}; ///< 沿衰减距离前进后的线性透过率.
        VolumeDistance attenuationDistance;
        bool hasVolumeExtension = false; ///< 保留的源声明, 包含未产生体积响应的合法值.
        bool volumeSourceOmitted = false; ///< 源透射依赖不可用导致的可选扩展省略.
        float dispersion{}; ///< 标准无量纲 20/Abbe, 保留原始输入供实例继承.
        bool hasDispersionExtension = false; ///< 已校验并保留的源声明, 包含无活动效果.
        bool dispersionSourceOmitted = false; ///< 可选声明缺少可用的同材质体积依赖.
        bool hasEmissiveStrengthExtension = false; ///< 显式使用标准发射强度, 含无活动发射的材质.
    };

    /// @brief 原始透视参数, yfov 为弧度, 裁剪距离为米. 空 zfar 为无限远, 空 aspectRatio 由 View 决定.
    struct ModelPerspective
    {
        double yfov{};
        double znear{};
        std::optional<double> zfar;
        std::optional<double> aspectRatio;

        bool operator==(const ModelPerspective &) const = default;
    };

    /// @brief 正交半宽/半高和有限裁剪区间, 单位为米; 导入 profile 要求正 magnification.
    struct ModelOrthographic
    {
        double xmag{};
        double ymag{};
        double znear{};
        double zfar{};

        bool operator==(const ModelOrthographic &) const = default;
    };

    /// @brief 可由多个节点引用的源投影描述, 位姿来自引用节点, 不预生成 GPU 投影矩阵.
    struct ModelCamera
    {
        std::uint32_t sourceIndex;
        std::variant<ModelPerspective, ModelOrthographic> projection;
    };

    enum class ModelLightKind
    {
        Directional,
        Point,
        Spot
    };

    enum class ModelLightUnit
    {
        Lux,
        Candela
    };

    /// @brief 保留发布者的强度和单位. range 缺席表示不作距离截断.
    struct ModelLight
    {
        std::uint32_t sourceIndex{};
        ModelLightKind kind{};
        ModelLightUnit intensityUnit{};
        std::array<float, 3> color{1, 1, 1};
        double intensity = 1;
        std::optional<double> range;
        double innerConeAngle{};
        double outerConeAngle{};
    };

    /// @brief 所选层级中的一个源节点. children 和组件引用均为 ModelRecord 局部索引.
    /// 节点按源根/子节点顺序深度优先存储, local 相对父节点; 动画不改变初始姿态.
    struct ModelNode
    {
        std::uint32_t sourceIndex{};
        std::string name;
        ModelTransform local;
        std::optional<std::uint32_t> mesh;
        std::optional<std::uint32_t> camera;
        std::optional<std::uint32_t> light;
        std::vector<std::uint32_t> children;
    };

    /// @brief 模型源校验所需的规范相对路径, 字节上界和摘要. 仅保留实际消费的输入.
    struct ModelInputFile
    {
        std::filesystem::path source;
        Core::Sha256Digest fingerprint{};
        std::size_t byteCount{};
    };

    /// @brief v1 旧文件可能以目录的另一个大小写拼写记录外部依赖. 保留原始 URI 路径及同一快照摘要.
    struct ModelInputReference
    {
        std::filesystem::path relative;
        Core::Sha256Digest fingerprint{};
    };

    /// @brief 原快照的分项证据. 仅用于比较两次导入, 不改变 v1 源指纹或授予保存资格.
    struct ModelRefreshEvidence
    {
        Core::Sha256Digest tokens; ///< JSON 仅去掉字符串外的排版空白.
        Core::Sha256Digest payload; ///< GLB 在 JSON 块之后的全部字节, 含块头.
        std::optional<Core::Sha256Digest> mapping; ///< 屏蔽选定数值后的有序描述摘要, 缺席时不能据此配对.
        bool binary{};
    };

    /// @brief 源位置与局部索引均以当前记录为基准. sourceVersion 是持久指纹, 与进程内 revision 分开.
    /// source 相对项目资源根, roots 索引 nodes. 指纹含模型正文, 选定 scene 和实际外部依赖快照.
    /// AssetManager 发布后仅交付 const 共享引用, 旧版本可跨请求和 manager 寿命持有.
    /// supportReport 是可能截断的支持说明, CpuReady 不表示 Scene 实例化或 GPU 驻留已经完成.
    struct ModelRecord
    {
        AssetId asset;
        ContentRevision revision;
        std::filesystem::path source; ///< 来自受控文件句柄的项目相对路径拼写.
        std::vector<std::uint8_t> insensitive; ///< 源路径各组件在实际目录中的查找规则.
        std::chrono::steady_clock::time_point nameObservedAt{}; ///< 目录规则的采样时点, 与 CPU 发布顺序独立.
        Core::Sha256Digest sourceVersion{};
        std::optional<Core::Sha256Digest> descriptionFingerprint; ///< glTF 原文件或 GLB 首个 JSON 块的字节摘要.
        std::optional<ModelRefreshEvidence> refresh;
        std::uint32_t sourceScene{};
        /// 同次读取的文件默认项, 未声明且仅有一个 scene 时取 0. 可与实际导入的 sourceScene 不同或为空.
        std::optional<std::uint32_t> defaultScene;
        Core::BoundedText supportReport;
        /// 全文件的已知声明, 可含其它 scene 的输入.
        std::array<ModelExtensionDeclaration, ModelExtensionNames.size()> declaredExtensions{};
        std::vector<std::uint32_t> roots;
        std::vector<ModelNode> nodes;
        std::vector<ModelMesh> meshes;
        std::vector<ModelMaterial> materials;
        std::vector<ModelImage> images;
        std::vector<ModelTexture> textures;
        std::vector<ModelSampler> samplers;
        std::vector<ModelCamera> cameras;
        std::vector<ModelLight> lights;
        std::vector<ModelInputFile> inputFiles; ///< 首项为模型主文件, 后续为去重后的外部文件.
        std::vector<ModelInputReference> externalReferences; ///< 相对模型目录, 供旧 v1 指纹复算.

        [[nodiscard]] Core::ResourceNameView SourceName() const noexcept { return {source, insensitive}; }
    };

    /// @brief 在同一项目内核对文件身份, 供默认刷新跨 scene 取证. 实例归组还须用 SameModelSource.
    /// 拼写有差异时用较新的受控读取判断别名. 同时观测或没有先后证据时用双方共同支持的规则.
    [[nodiscard]] inline bool SameModelFile(const ModelRecord &left, const ModelRecord &right) noexcept
    {
        if (left.nameObservedAt == right.nameObservedAt)
        {
            return left.SourceName().Matches(right.SourceName());
        }
        return left.nameObservedAt > right.nameObservedAt ? left.SourceName().Matches(right.source) :
            right.SourceName().Matches(left.source);
    }

    /// @brief 用实际源 scene 和路径关联两个固定版本.
    [[nodiscard]] inline bool SameModelSource(const ModelRecord &left, const ModelRecord &right) noexcept
    {
        return left.sourceScene == right.sourceScene && SameModelFile(left, right);
    }

    /// @brief 仅判断源关系. Scene 仍须针对每个存活成员校验实际组件和覆盖.
    enum class ModelDifference { Same, Formatting, Content, Unproven };

    /// @brief 对称比较两个固定端点, 供规划, 提交和双向重放共用. 不访问文件.
    /// @pre 两份记录属于同一项目, 路径按各自读取时的目录规则解释.
    /// @return 来源或关联无法确认时返回 Unproven. Formatting 仍是不同的持久版本.
    /// @note Content 不保证输出像素发生变化, 也不能代替对当前实例覆盖和驻留的校验.
    [[nodiscard]] ModelDifference CompareModelSources(const ModelRecord &left, const ModelRecord &right) noexcept;

    /// @brief 从固定模型的材质和对应图像查询 CPU 支持. KHR_lights_punctual 由节点单独报告.
    /// @pre materialIndex 索引本模型的 materials, 槽引用已校验且图像已解码.
    /// 返回值按 ModelExtension 索引, 表达导入时的状态.
    [[nodiscard]] SourceMaterialExtensions SourceExtensions(const ModelRecord &model, std::size_t materialIndex) noexcept;
}
