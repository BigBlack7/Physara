#include "SceneDocument.hpp"

/// @file
/// @brief 提供场景路径的词法检查和 v1 文档解码. 解析路径不访问文件, 解码受限 UTF-8 JSON 时暂不绑定资产.
/// 文件层检查字段形状和数值表示, View 校验物理值及派生曝光; 失败不发布部分候选.

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <nlohmann/json.hpp>

#include "SceneDocumentTypes.hpp"

namespace Physara::Editor
{
    // 启动参数和编辑器共用此入口. 先验证 Win32 组件和资源目录, 再检查规范化后的末段有名称和指定后缀.
    std::variant<SceneDocumentPath, Core::ResourceFailure>
    SceneDocumentPath::Parse(const std::filesystem::path &reference)
    {
        constexpr std::array<std::wstring_view, 1> Allowed{L"Scenes"};
        auto result = Core::ResourcePath::Parse(reference, Allowed);
        if (const auto *failure = std::get_if<Core::ResourceFailure>(&result))
        {
            return *failure;
        }
        auto &path = std::get<Core::ResourcePath>(result);
        const auto name = path.Relative().filename().native();
        constexpr std::wstring_view Suffix = L".scene.json";
        if (name.size() <= Suffix.size() || !name.ends_with(Suffix))
        {
            return Core::ResourceFailure{Core::ResourceError::InvalidPath,
                Core::BoundedText("Scene document requires a name ending in .scene.json")};
        }
        return SceneDocumentPath(std::move(path));
    }
}

namespace Physara::Editor::Detail
{
    using Json = nlohmann::json;

    using SceneJsonInput = decltype(nlohmann::detail::input_adapter(
        std::declval<const char *>(), std::declval<const char *>()));
    using SceneJsonDom = nlohmann::detail::json_sax_dom_callback_parser<Json, SceneJsonInput>;

    static constexpr std::string_view ScatterRadianceField = "scatterRadiance";
    static constexpr std::array<std::string_view, 5> HeightFogFields{
        "baseHeightMeters", "densityPerMeter", "heightFalloffPerMeter", "maxDistanceMeters", ScatterRadianceField};
    static constexpr std::string_view ShadowsPath = "/mainView/requested/shadows";
    static constexpr std::string_view BloomPath = "/mainView/requested/bloom";
    static constexpr std::string_view ColorGradingPath = "/mainView/requested/colorGrading";
    static constexpr std::string_view NumberRangeReason = "Number exceeds the field representation";

    /// @brief 仅在报错时截取外来键名. 限制转义前的字节数, 为字段路径, 固定拒因和文件名留出空间.
    /// @pre 键来自已解码的 JSON 字符串, 或保留完整 UTF-8 码点的有界副本.
    /// @note 不同键可以有相同的显示前缀. 白名单与重复键检查均使用完整原键.
    static std::string DiagnosticKey(std::string_view key)
    {
        constexpr std::size_t MaxKeyBytes = 128;
        const bool shortened = key.size() > MaxKeyBytes;
        if (shortened)
        {
            // 检查第一个将被舍弃的字节. 若它是续字节, 则整个跨界码点都要舍弃.
            auto length = MaxKeyBytes;
            while (length && (static_cast<unsigned char>(key[length]) & 0xC0u) == 0x80u)
            {
                --length;
            }
            key = key.substr(0, length);
        }
        // 保留原字段路径写法, 用 JSON 转义内嵌零字节及换行, 防止详情与复制文本在键名处中断.
        const auto quoted = Json(key).dump();
        auto preview = quoted.substr(1, quoted.size() - 2);
        if (shortened)
        {
            preview += "...[truncated]";
        }
        return preview;
    }

    /// @brief 建树事件跟踪下一个需要保留词法精度或错误位置的数值字段.
    /// 浮点词法转换发生在值事件之前, 数值上溢时仍能用此位置报告字段.
    class SceneJsonNumberLocation final
    {
    public:
        /// @brief 键事件定位随后一个成员值. 数组按直接元素的完成事件推进下标.
        void Observe(int depth, Json::parse_event_t type, const Json &eventValue) noexcept
        {
            using enum Json::parse_event_t;
            // 根的成员深度为 1. environment 和 heightFog 各占一层, 散射通道又多一层.
            constexpr int FogFieldDepth = 3;
            constexpr int ViewOptionDepth = 3;
            const bool beginsScatter = depth == FogFieldDepth && type == array_start &&
                m_FogField == ScatterRadianceField;
            m_FogField = {};
            m_NonnegativeFloatField = false;
            if (depth == ViewOptionDepth)
            {
                if (type == object_start)
                {
                    m_ViewOptionObject = !m_ViewOptionPath.empty();
                }
                else if (type == value || type == object_end || type == array_end)
                {
                    m_ViewOptionPath = {};
                    m_ViewOptionObject = false;
                }
            }
            if (depth <= FogFieldDepth)
            {
                m_ScatterChannel.reset();
            }
            if (beginsScatter)
            {
                m_ScatterChannel = 0;
                m_FogField = ScatterRadianceField;
            }
            else if (m_ScatterChannel && depth == FogFieldDepth + 1 &&
                     (type == value || type == array_end || type == object_end))
            {
                ++*m_ScatterChannel;
                m_FogField = ScatterRadianceField;
            }
            if (type == key)
            {
                const std::string_view name = eventValue.get_ref<const std::string &>();
                m_NonnegativeFloatField = name == "dispersion" || name == "thicknessFactor";
                if (depth == 1)
                {
                    m_Environment = name == "environment";
                    m_HeightFog = false;
                    m_MainView = name == "mainView";
                    m_ViewRequested = m_ViewOptionObject = false;
                    m_ViewOptionPath = {};
                }
                else if (depth == 2)
                {
                    m_HeightFog = m_Environment && name == "heightFog";
                    m_ViewRequested = m_MainView && name == "requested";
                    m_ViewOptionPath = {};
                    m_ViewOptionObject = false;
                }
                else if (depth == ViewOptionDepth)
                {
                    m_ViewOptionPath = {};
                    if (m_ViewRequested)
                    {
                        if (name == "shadows")
                        {
                            m_ViewOptionPath = ShadowsPath;
                        }
                        else if (name == "bloom")
                        {
                            m_ViewOptionPath = BloomPath;
                        }
                        else if (name == "colorGrading")
                        {
                            m_ViewOptionPath = ColorGradingPath;
                        }
                    }
                    m_ViewOptionObject = false;
                    m_ViewOptionField.reset();
                    if (m_HeightFog)
                    {
                        if (const auto field = std::ranges::find(HeightFogFields, name); field != HeightFogFields.end())
                        {
                            // 下一次词法错误可能在键回调结束后才到达. 保存静态字段表中的名字.
                            m_FogField = *field;
                        }
                    }
                }
                else if (depth == ViewOptionDepth + 1 && m_ViewOptionObject)
                {
                    // 持有直接成员名, 即使非法容器的内部值在 DOM 校验前上溢也能定位外层字段.
                    m_ViewOptionField.emplace(name);
                }
            }
        }

        /// @brief 当前字段需要辨别零与下溢为零的非零原文时返回 true, 供 SAX 在 DOM 丢弃词法信息前使用.
        [[nodiscard]] bool CheckUnderflow() const noexcept
        {
            // 分割权重和过渡比例允许零. 保留词法检查, 避免把非零下溢误当成线性分割或硬切换.
            const auto &field = ViewOptionField();
            const auto name = field ? field->View() : std::string_view{};
            return m_NonnegativeFloatField || !m_FogField.empty() ||
                (m_ViewOptionPath == BloomPath && (name == "threshold" || name == "intensity")) ||
                ((m_ViewOptionPath == ShadowsPath || m_ViewOptionPath == ColorGradingPath) && field.has_value());
        }
        [[nodiscard]] std::string_view FogField() const noexcept { return m_FogField; }
        [[nodiscard]] std::string_view ViewOptionPath() const noexcept { return m_ViewOptionPath; }
        [[nodiscard]] const std::optional<Core::BoundedText> &ViewOptionField() const noexcept
        {
            return m_ViewOptionField;
        }
        [[nodiscard]] std::optional<std::size_t> ScatterChannel() const noexcept { return m_ScatterChannel; }

    private:
        std::string_view m_FogField;
        std::string_view m_ViewOptionPath;
        std::optional<Core::BoundedText> m_ViewOptionField;
        std::optional<std::size_t> m_ScatterChannel;
        bool m_Environment = false;
        bool m_HeightFog = false;
        bool m_MainView = false, m_ViewRequested = false, m_ViewOptionObject = false;
        bool m_NonnegativeFloatField = false;
    };

    /// @brief 保留既有建树回调, 补足有限数值解码所需的原文与错误位置.
    /// 数字位置借用自 DecodeSceneDocument, 有效期覆盖本次同步解析.
    class SceneJsonSax final : public SceneJsonDom
    {
    public:
        SceneJsonSax(Json &root, Json::parser_callback_t event, const SceneJsonNumberLocation &number)
            : SceneJsonDom(root, std::move(event)), m_Number(number)
        {
        }

        /// @brief nlohmann JSON 按固定名称 number_float 分派浮点事件. 这里仍能同时读取原文和解析值.
        bool number_float(double value, const Json::string_t &token)
        {
            // 只检查尾数. 0e-999 仍是显式零, 非零尾数被解析成零才表示下溢.
            const std::string_view literal(token);
            if (m_Number.CheckUnderflow() && value == 0.0 &&
                literal.substr(0, literal.find_first_of("eE")).find_first_of("123456789") != std::string_view::npos)
            {
                // NaN 只在这棵候选树内表示失去的非零值; 字段解码会拒绝并带上完整路径.
                value = std::numeric_limits<double>::quiet_NaN();
            }
            return SceneJsonDom::number_float(value, token);
        }

        /// @brief nlohmann 按固定名称 parse_error 分派错误, 406 表示在 number_float 前拒绝浮点上溢.
        template <typename Exception>
        bool parse_error(std::size_t position, const Json::string_t &token, const Exception &error)
        {
            if (const auto path = m_Number.ViewOptionPath(); error.id == 406 && !path.empty())
            {
                Core::BoundedText reason(path);
                if (const auto &field = m_Number.ViewOptionField())
                {
                    reason.Append("/");
                    reason.Append(DiagnosticKey(field->View()));
                }
                reason.Append(": ");
                reason.Append(NumberRangeReason);
                throw reason;
            }
            if (error.id == 406 && !m_Number.FogField().empty())
            {
                Core::BoundedText reason("/environment/heightFog/");
                reason.Append(m_Number.FogField());
                if (const auto channel = m_Number.ScatterChannel())
                {
                    reason.Append("/");
                    reason.Append(std::to_string(*channel));
                }
                reason.Append(": ");
                reason.Append(NumberRangeReason);
                throw reason;
            }
            return SceneJsonDom::parse_error(position, token, error);
        }

    private:
        const SceneJsonNumberLocation &m_Number;
    };

    /// @brief 文件定位只随冷路径的字段访问构造, 类型错误能指向具体值.
    class Field final
    {
    public:
        Field(const Json &value, std::string path) : m_Value(value), m_Path(std::move(path)) {}

        /// @brief 形成当前字段的有界错误, 中止整份候选解码.
        [[noreturn]] void Error(std::string_view reason) const
        {
            Core::BoundedText message(m_Path);
            message.Append(": ");
            message.Append(reason);
            throw message;
        }

        /// @brief 限定 v1 对象成员集合; 必填字段由随后的 Required 单独检查.
        void Object(std::initializer_list<std::string_view> keys) const
        {
            Object(std::span(keys.begin(), keys.size()));
        }

        void Object(std::span<const std::string_view> keys) const
        {
            if (!m_Value.is_object())
            {
                Error("Expected an object");
            }
            for (auto item = m_Value.begin(); item != m_Value.end(); ++item)
            {
                if (std::ranges::find(keys, item.key()) == keys.end())
                {
                    Field(item.value(), m_Path + "/" + DiagnosticKey(item.key())).Error("Unknown v1 field");
                }
            }
        }

        /// @brief 区分字段缺席与显式 null, 返回的定位继续借用同一 JSON 树.
        [[nodiscard]] std::optional<Field> Optional(std::string_view key) const
        {
            const auto item = m_Value.find(key);
            return item == m_Value.end() ? std::nullopt :
                std::optional(Field(*item, m_Path + "/" + std::string(key)));
        }

        /// @brief 缺席时报告带成员名的错误, 不以缺省值替代必填字段.
        [[nodiscard]] Field Required(std::string_view key) const
        {
            const auto field = Optional(key);
            if (!field)
            {
                Field(m_Value, m_Path + "/" + std::string(key)).Error("Missing required field");
            }
            return *field;
        }

        /// @brief 校验数组类型并取得长度, 后续 Item 只在此范围内访问.
        [[nodiscard]] std::size_t Size() const
        {
            if (!m_Value.is_array())
            {
                Error("Expected an array");
            }
            return m_Value.size();
        }

        [[nodiscard]] Field Item(std::size_t at) const
        {
            return {m_Value[at], m_Path + "/" + std::to_string(at)};
        }

        [[nodiscard]] bool IsNull() const noexcept { return m_Value.is_null(); }

        /// @brief 读取严格类型的标量. 字符串的 UTF-8 合法性由 JSON 解析器确认.
        [[nodiscard]] std::string Text() const
        {
            if (!m_Value.is_string())
            {
                Error("Expected UTF-8 text");
            }
            return m_Value.get<std::string>();
        }

        [[nodiscard]] bool Flag() const
        {
            if (!m_Value.is_boolean())
            {
                Error("Expected a boolean");
            }
            return m_Value.get<bool>();
        }

        /// @brief 在窄化之前拒绝负数, 非整数和超出 v1 下标表示范围的数值.
        [[nodiscard]] std::uint32_t Index() const
        {
            if (!m_Value.is_number_integer() || (!m_Value.is_number_unsigned() && m_Value.get<std::int64_t>() < 0))
            {
                Error("Expected an unsigned integer");
            }
            const auto value = m_Value.get<std::uint64_t>();
            if (value > std::numeric_limits<std::uint32_t>::max())
            {
                Error("Integer exceeds the v1 range");
            }
            return static_cast<std::uint32_t>(value);
        }

        /// @brief 接受有限 JSON 数字, 转成字段类型前检查其可表示的绝对值上界.
        template <typename T = double>
        [[nodiscard]] T Number() const
        {
            if (!m_Value.is_number())
            {
                Error("Expected a finite number");
            }
            const auto value = m_Value.get<double>();
            if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<T>::max())
            {
                Error(NumberRangeReason);
            }
            return static_cast<T>(value);
        }

        /// @brief 按固定长度读取数值向量, 错误保留具体元素下标.
        template <typename T, std::size_t N>
        [[nodiscard]] std::array<T, N> Vector() const
        {
            if (Size() != N)
            {
                Error("Invalid vector length");
            }
            std::array<T, N> result{};
            for (std::size_t i = 0; i < N; ++i)
            {
                result[i] = Item(i).Number<T>();
            }
            return result;
        }

        /// @brief 将 UTF-8 路径变为受控项目相对路径, 物理落点留待实际 I/O 核验.
        [[nodiscard]] std::filesystem::path Resource(std::wstring_view directory) const
        {
            const auto text = Text();
            std::u8string utf8(text.size(), u8'\0');
            std::memcpy(utf8.data(), text.data(), text.size());
            const std::array allowed{directory};
            const auto result = Core::ResourcePath::Parse(std::filesystem::path(utf8), allowed);
            if (const auto *error = std::get_if<Core::ResourceFailure>(&result))
            {
                Error(error->description.View());
            }
            return std::get<Core::ResourcePath>(result).Relative();
        }

    private:
        const Json &m_Value;
        std::string m_Path;
    };

    /// @brief 解码固定长度 SHA-256 十六进制身份, 不将进程内 revision 解释为源版本.
    static Core::Sha256Digest ReadVersion(const Field &field)
    {
        const auto text = field.Text();
        Core::Sha256Digest version{};
        if (text.size() != version.size() * 2)
        {
            field.Error("Expected a SHA-256 sourceVersion");
        }
        for (std::size_t i = 0; i < version.size(); ++i)
        {
            unsigned value = 0;
            for (std::size_t digit = 0; digit != 2; ++digit)
            {
                const auto c = text[i * 2 + digit];
                if (c >= '0' && c <= '9')
                {
                    value = value * 16 + static_cast<unsigned>(c - '0');
                }
                else if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))
                {
                    value = value * 16 + static_cast<unsigned>(c >= 'a' ? c - 'a' + 10 : c - 'A' + 10);
                }
                else
                {
                    field.Error("Expected hexadecimal sourceVersion");
                }
            }
            version[i] = static_cast<unsigned char>(value);
        }
        return version;
    }

    /// @brief 读取平移和 xyzw 旋转的表示, 单位旋转约束由所属领域入口检查.
    static Scene::Pose ReadPose(const Field &field)
    {
        return {field.Required("translation").Vector<double, 3>(), field.Required("rotation").Vector<double, 4>()};
    }

    /// @brief 按投影种类读取不同字段, 仅透视 far 的 null 表示无限远.
    static Scene::Camera ReadCamera(const Field &field)
    {
        const auto type = field.Required("type").Text();
        if (type == "perspective")
        {
            field.Object({"type", "yfov", "near", "far", "aspectRatio"});
            Asset::ModelPerspective result;
            result.yfov = field.Required("yfov").Number();
            result.znear = field.Required("near").Number();
            const auto far = field.Required("far");
            if (!far.IsNull())
            {
                result.zfar = far.Number();
            }
            if (const auto aspect = field.Optional("aspectRatio"))
            {
                result.aspectRatio = aspect->Number();
            }
            return result;
        }
        if (type == "orthographic")
        {
            field.Object({"type", "xmag", "ymag", "near", "far"});
            return Asset::ModelOrthographic{field.Required("xmag").Number(), field.Required("ymag").Number(),
                                             field.Required("near").Number(), field.Required("far").Number()};
        }
        field.Error("Unsupported camera type");
    }

    /// @brief 依据灯类型限制成员集合, range 缺席保留无截断语义.
    static Scene::Light ReadLight(const Field &field)
    {
        const auto type = field.Required("type").Text();
        Scene::Light value;
        if (type == "directional")
        {
            field.Object({"type", "color", "intensity"});
        }
        else if (type == "point")
        {
            field.Object({"type", "color", "intensity", "range"});
            value.type = Asset::ModelLightKind::Point;
        }
        else if (type == "spot")
        {
            field.Object({"type", "color", "intensity", "range", "innerConeAngle", "outerConeAngle"});
            value.type = Asset::ModelLightKind::Spot;
            value.innerConeAngle = field.Required("innerConeAngle").Number();
            value.outerConeAngle = field.Required("outerConeAngle").Number();
        }
        else
        {
            field.Error("Unsupported light type");
        }
        value.color = field.Required("color").Vector<float, 3>();
        value.intensity = field.Required("intensity").Number();
        if (const auto range = field.Optional("range"))
        {
            value.range = range->Number();
        }
        return value;
    }

    /// @brief 缺席表示继承, 显式 null 仍通过数值类型检查被拒绝.
    static std::optional<float> OptionalFloat(const Field &field, std::string_view key)
    {
        const auto value = field.Optional(key);
        return value ? std::optional(value->Number<float>()) : std::nullopt;
    }

    /// @brief 在窄化前检查材料参数的文档范围. 源材质约束由 Scene 在恢复时检查.
    static float MaterialFactor(const Field &field, double low, double high)
    {
        const auto number = field.Number();
        if (number < low || number > high)
        {
            field.Error("Number outside the material field range");
        }
        return static_cast<float>(number);
    }

    /// @brief 读取已修改的材质字段, 不在文件层展开源材质的缺省值.
    static Scene::MaterialOverride ReadMaterial(const Field &field)
    {
        field.Object({"baseColor", "metallic", "roughness", "emissive", "emissiveStrength", "normalScale",
                      "occlusionStrength", "alphaMode", "alphaCutoff", "doubleSided", "ior", "specularFactor",
                      "specularColorFactor", "clearcoatFactor", "clearcoatRoughnessFactor", "clearcoatNormalScale",
                      "sheenColorFactor", "sheenRoughnessFactor", "anisotropyStrength", "anisotropyRotation",
                      "iridescenceFactor", "iridescenceIor", "iridescenceThicknessMinimum",
                      "iridescenceThicknessMaximum", "transmissionFactor", "thicknessFactor",
                      "attenuationColor", "attenuationDistance", "dispersion"});
        Scene::MaterialOverride value;
        if (const auto color = field.Optional("baseColor"))
        {
            value.baseColor = color->Vector<float, 4>();
        }
        if (const auto color = field.Optional("emissive"))
        {
            value.emissive = color->Vector<float, 3>();
        }
        value.metallic = OptionalFloat(field, "metallic");
        value.roughness = OptionalFloat(field, "roughness");
        value.normalScale = OptionalFloat(field, "normalScale");
        value.occlusionStrength = OptionalFloat(field, "occlusionStrength");
        value.emissiveStrength = OptionalFloat(field, "emissiveStrength");
        value.alphaCutoff = OptionalFloat(field, "alphaCutoff");
        value.clearcoatNormalScale = OptionalFloat(field, "clearcoatNormalScale");
        value.anisotropyRotation = OptionalFloat(field, "anisotropyRotation");
        if (const auto strength = field.Optional("anisotropyStrength"))
        {
            value.anisotropyStrength = MaterialFactor(*strength, 0, 1);
        }
        if (const auto strength = field.Optional("clearcoatFactor"))
        {
            value.clearcoatFactor = MaterialFactor(*strength, 0, 1);
        }
        if (const auto roughness = field.Optional("clearcoatRoughnessFactor"))
        {
            value.clearcoatRoughnessFactor = MaterialFactor(*roughness, 0, 1);
        }
        if (const auto color = field.Optional("sheenColorFactor"))
        {
            if (color->Size() != 3)
            {
                color->Error("Expected three sheen color components");
            }
            value.sheenColorFactor = std::array{MaterialFactor(color->Item(0), 0, 1),
                                                MaterialFactor(color->Item(1), 0, 1),
                                                MaterialFactor(color->Item(2), 0, 1)};
        }
        if (const auto roughness = field.Optional("sheenRoughnessFactor"))
        {
            value.sheenRoughnessFactor = MaterialFactor(*roughness, 0, 1);
        }
        constexpr auto FloatMax = std::numeric_limits<float>::max();
        if (const auto factor = field.Optional("iridescenceFactor"))
        {
            value.iridescenceFactor = MaterialFactor(*factor, 0, 1);
        }
        if (const auto filmIor = field.Optional("iridescenceIor"))
        {
            value.iridescenceIor = MaterialFactor(*filmIor, 1, FloatMax);
        }
        // 两端各自以 nm 保存, 反向插值也合法. 缺席端点留给 Scene 继承源值.
        if (const auto thickness = field.Optional("iridescenceThicknessMinimum"))
        {
            value.iridescenceThicknessMinimum = MaterialFactor(*thickness, 0, FloatMax);
        }
        if (const auto thickness = field.Optional("iridescenceThicknessMaximum"))
        {
            value.iridescenceThicknessMaximum = MaterialFactor(*thickness, 0, FloatMax);
        }
        if (const auto factor = field.Optional("transmissionFactor"))
        {
            value.transmissionFactor = MaterialFactor(*factor, 0, 1);
        }
        if (const auto thickness = field.Optional("thicknessFactor"))
        {
            value.thicknessFactor = Asset::NarrowNonnegativeFloat(thickness->Number());
            if (!value.thicknessFactor)
            {
                thickness->Error("Expected a representable nonnegative mesh thickness");
            }
        }
        if (const auto color = field.Optional("attenuationColor"))
        {
            auto &rgb = value.attenuationColor.emplace();
            if (color->Size() != rgb.size())
            {
                color->Error("Expected three attenuation color components");
            }
            for (std::size_t i = 0; i < rgb.size(); ++i)
            {
                rgb[i] = MaterialFactor(color->Item(i), 0, 1);
            }
        }
        // 字段存在即建立实例覆盖. JSON null 保留 VolumeDistance 的无限值, 数字须为可交付的正米数.
        if (const auto distance = field.Optional("attenuationDistance"))
        {
            value.attenuationDistance.emplace();
            if (!distance->IsNull())
            {
                auto &meters = value.attenuationDistance->meters;
                meters = Asset::NarrowNonnegativeFloat(distance->Number());
                if (!meters || *meters == 0)
                {
                    distance->Error("Expected a representable positive attenuation distance in meters");
                }
            }
        }
        if (const auto dispersion = field.Optional("dispersion"))
        {
            value.dispersion = Asset::NarrowNonnegativeFloat(dispersion->Number());
            if (!value.dispersion)
            {
                dispersion->Error(Asset::DispersionValueReason);
            }
        }
        if (const auto ior = field.Optional("ior"))
        {
            value.ior = MaterialFactor(*ior, 1, FloatMax);
        }
        if (const auto specular = field.Optional("specularFactor"))
        {
            value.specularFactor = MaterialFactor(*specular, 0, 1);
        }
        if (const auto color = field.Optional("specularColorFactor"))
        {
            std::array<float, 3> rgb;
            if (color->Size() != rgb.size())
            {
                color->Error("Expected three specular color components");
            }
            for (std::size_t i = 0; i < rgb.size(); ++i)
            {
                rgb[i] = MaterialFactor(color->Item(i), 0, FloatMax);
            }
            value.specularColorFactor = rgb;
        }
        if (const auto mode = field.Optional("alphaMode"))
        {
            const auto text = mode->Text();
            if (text == "OPAQUE")
            {
                value.alphaMode = Asset::ModelAlpha::Opaque;
            }
            else if (text == "MASK")
            {
                value.alphaMode = Asset::ModelAlpha::Mask;
            }
            else if (text == "BLEND")
            {
                value.alphaMode = Asset::ModelAlpha::Blend;
            }
            else
            {
                mode->Error("Invalid alphaMode");
            }
        }
        if (const auto sided = field.Optional("doubleSided"))
        {
            value.doubleSided = sided->Flag();
        }
        return value;
    }

    /// @brief 将 v1 的纹理用途名映射为 Asset 语义, 不接受编辑器专用或任意数据用途.
    static Asset::ImageUse ReadUse(const Field &field)
    {
        const auto name = field.Text();
        const auto found = std::ranges::find(DocumentTextureUses, name, [](const auto &value) { return value.first; });
        if (found == DocumentTextureUses.end())
        {
            field.Error("Unsupported scene texture use");
        }
        return found->second;
    }

    /// @brief 读取可省略的下标或采样枚举, 有值时仍须满足整数表示约束.
    static std::optional<std::uint32_t> OptionalIndex(const Field &field, std::string_view key)
    {
        const auto value = field.Optional(key);
        return value ? std::optional(value->Index()) : std::nullopt;
    }

    /// @brief 将外置图片加入未绑定引用表, 其余采样修改保留稀疏值供 Scene 校验.
    static Scene::TextureOverride ReadTexture(const Field &field, ParsedSceneDocument &document,
                                              std::uint32_t primitive, std::size_t slot)
    {
        field.Object({"path", "use", "texCoord", "sampler", "offset", "scale", "rotation"});
        Scene::TextureOverride value;
        if (const auto path = field.Optional("path"))
        {
            value.use = ReadUse(field.Required("use"));
            document.images.push_back({document.entities.size(), primitive, slot, path->Resource(L"Textures")});
        }
        else if (const auto use = field.Optional("use"))
        {
            use->Error("External texture use requires a path");
        }
        value.texCoord = OptionalIndex(field, "texCoord");
        if (const auto sampler = field.Optional("sampler"))
        {
            sampler->Object({"minFilter", "magFilter", "wrapS", "wrapT"});
            value.sampler = {OptionalIndex(*sampler, "minFilter"), OptionalIndex(*sampler, "magFilter"),
                             OptionalIndex(*sampler, "wrapS"), OptionalIndex(*sampler, "wrapT")};
        }
        if (const auto offset = field.Optional("offset"))
        {
            value.offset = offset->Vector<float, 2>();
        }
        if (const auto scale = field.Optional("scale"))
        {
            value.scale = scale->Vector<float, 2>();
        }
        value.rotationRadians = OptionalFloat(field, "rotation");
        return value;
    }

    /// @brief 一个覆盖按源 Primitive 槽定位, 仅保留当前格式支持的材质和纹理成员.
    static Scene::PrimitiveOverride ReadPrimitive(const Field &field, ParsedSceneDocument &document)
    {
        field.Object({"primitiveSlot", "material", "textures"});
        Scene::PrimitiveOverride value{.primitiveSlot = field.Required("primitiveSlot").Index()};
        if (const auto material = field.Optional("material"))
        {
            value.material = ReadMaterial(*material);
        }
        if (const auto textures = field.Optional("textures"))
        {
            textures->Object(DocumentTextureSlots);
            for (std::size_t i = 0; i < DocumentTextureSlots.size(); ++i)
            {
                if (const auto texture = textures->Optional(DocumentTextureSlots[i]))
                {
                    value.textures[i] = ReadTexture(*texture, document, value.primitiveSlot, i);
                }
            }
        }
        return value;
    }

    /// @brief 读取显式实体终态并建立资产引用位置, 不按模型源层级自动补回被删节点.
    static Scene::EntityRecord ReadEntity(const Field &field, ParsedSceneDocument &document)
    {
        field.Object({"id", "name", "parent", "local", "visible", "modelInstance", "sourceRef", "meshRenderer",
                      "camera", "light", "primitiveOverrides"});
        Scene::EntityRecord record;
        record.id = field.Required("id").Text();
        record.properties.name = field.Required("name").Text();
        record.properties.visible = field.Required("visible").Flag();
        const auto parent = field.Required("parent");
        if (!parent.IsNull())
        {
            record.parent = parent.Text();
        }
        const auto local = field.Required("local");
        local.Object({"translation", "rotation", "scale"});
        record.properties.local = {ReadPose(local), local.Required("scale").Vector<double, 3>()};
        if (!Scene::IsValidPose(record.properties.local))
        {
            local.Error("Invalid local pose");
        }
        if (const auto model = field.Optional("modelInstance"))
        {
            model->Object({"path", "scene", "sourceVersion"});
            document.models.push_back({document.entities.size(), model->Required("path").Resource(L"Models"),
                model->Required("scene").Index(), ReadVersion(model->Required("sourceVersion"))});
        }
        if (const auto source = field.Optional("sourceRef"))
        {
            source->Object({"instanceEntityId", "node"});
            record.source = Scene::SourceRef{source->Required("instanceEntityId").Text(),
                                             source->Required("node").Index()};
        }
        if (const auto mesh = field.Optional("meshRenderer"))
        {
            mesh->Object({"castsShadow"});
            record.properties.castsShadow = mesh->Required("castsShadow").Flag();
        }
        if (const auto light = field.Optional("light"))
        {
            record.properties.light = ReadLight(*light);
        }
        if (const auto camera = field.Optional("camera"))
        {
            record.properties.camera = ReadCamera(*camera);
        }
        if (const auto overrides = field.Optional("primitiveOverrides"))
        {
            const auto count = overrides->Size();
            record.overrides.reserve(count);
            for (std::size_t i = 0; i < count; ++i)
            {
                record.overrides.push_back(ReadPrimitive(overrides->Item(i), document));
            }
            std::ranges::sort(record.overrides, {}, &Scene::PrimitiveOverride::primitiveSlot);
            const auto repeated = std::ranges::adjacent_find(record.overrides, {},
                                                             &Scene::PrimitiveOverride::primitiveSlot);
            if (repeated != record.overrides.end())
            {
                overrides->Error("Repeated Primitive slot");
            }
        }
        return record;
    }

    /// @brief 读取明确存在的物理对象. 七项参数完整且使用领域单位, 值域由 View 统一检查.
    static Renderer::PhysicalCameraRequest ReadPhysicalCamera(const Field &field)
    {
        field.Object({"fNumber", "shutterSeconds", "iso", "exposureCompensationEv", "sensorHeightMeters",
                      "navigationFocalLengthMeters", "focusDistanceMeters"});
        return {.fNumber = field.Required("fNumber").Number<double>(),
                .shutterSeconds = field.Required("shutterSeconds").Number<double>(),
                .iso = field.Required("iso").Number<double>(),
                .exposureCompensationEv = field.Required("exposureCompensationEv").Number<double>(),
                .sensorHeightMeters = field.Required("sensorHeightMeters").Number<double>(),
                .navigationFocalLengthMeters = field.Required("navigationFocalLengthMeters").Number<double>(),
                .focusDistanceMeters = field.Required("focusDistanceMeters").Number<double>()};
    }

    /// @brief 先读取完整 AO 对象的原数值, 后续交给 View 校验半径和 bias 的联合值域.
    static Renderer::AmbientOcclusionSettings ReadAmbientOcclusion(const Field &field)
    {
        field.Object({"enabled", "quality", "radiusMeters", "biasMeters", "intensity"});
        const auto quality = field.Required("quality");
        const auto name = quality.Text();
        const auto value = std::ranges::find(DocumentAoQualities, name);
        if (value == DocumentAoQualities.end())
        {
            quality.Error("Expected low, medium or high");
        }
        return {.enabled = field.Required("enabled").Flag(),
                .quality = static_cast<Renderer::AmbientOcclusionQuality>(value - DocumentAoQualities.begin()),
                .radiusMeters = field.Required("radiusMeters").Number(),
                .biasMeters = field.Required("biasMeters").Number(),
                .intensity = field.Required("intensity").Number()};
    }

    /// @brief 解码出现的完整 Bloom 对象, 把数字诊断保留在具体 JSON 字段.
    static Renderer::BloomSettings ReadBloom(const Field &field)
    {
        field.Object({"quality", "threshold", "intensity"});
        const auto quality = field.Required("quality");
        const auto value = std::ranges::find(DocumentBloomQualities, quality.Text());
        if (value == DocumentBloomQualities.end())
        {
            quality.Error("Expected off, low or high");
        }
        const auto threshold = field.Required("threshold");
        const auto intensity = field.Required("intensity");
        const auto thresholdValue = threshold.Number();
        const auto intensityValue = intensity.Number();
        if (thresholdValue < 0.0 || thresholdValue > Renderer::MaxBloomThreshold)
        {
            threshold.Error("Expected a finite value in [0, FP32_MAX]");
        }
        if (intensityValue < 0.0 || intensityValue > 1.0)
        {
            intensity.Error("Expected a finite value in [0, 1]");
        }
        return {.quality = static_cast<Renderer::BloomQuality>(value - DocumentBloomQualities.begin()),
                .threshold = thresholdValue, .intensity = intensityValue};
    }

    /// @brief 对象存在时完整读取普通阴影请求, 关闭也不能跳过. 档位和比例范围由 View 统一校验.
    static Renderer::ShadowSettings ReadShadows(const Field &field)
    {
        field.Object({"enabled", "filter", "edge", "shadowDistanceMeters", "directionalCascades", "splitLambda",
                      "transitionFraction", "byteBudget"});
        const auto filter = field.Required("filter");
        const auto value = std::ranges::find(DocumentShadowFilters, filter.Text());
        if (value == DocumentShadowFilters.end())
        {
            filter.Error("Expected hard or pcf");
        }
        // v1 预算以字节为单位, 所有合法档位均在 Index 校验的无符号 32 位范围内.
        return {.enabled = field.Required("enabled").Flag(),
                .edge = field.Required("edge").Index(),
                .shadowDistanceMeters = field.Required("shadowDistanceMeters").Number(),
                .directionalCascades = field.Required("directionalCascades").Index(),
                .splitLambda = field.Required("splitLambda").Number(),
                .transitionFraction = field.Required("transitionFraction").Number(),
                .filter = static_cast<Renderer::ShadowFilter>(value - DocumentShadowFilters.begin()),
                .byteBudget = field.Required("byteBudget").Index()};
    }

    /// @brief 解码完整 SDR 调色请求, 领域值域使用 View 的同一校验.
    static Renderer::ColorGradingSettings ReadColorGrading(const Field &field)
    {
        field.Object({"temperature", "tint", "contrast", "saturation"});
        const Renderer::ColorGradingSettings settings{
            .temperature = field.Required("temperature").Number(),
            .tint = field.Required("tint").Number(),
            .contrast = field.Required("contrast").Number(),
            .saturation = field.Required("saturation").Number()};
        if (const auto invalid = Renderer::InvalidColorGradingField(settings); !invalid.empty())
        {
            field.Required(invalid).Error("Outside the supported color grading range");
        }
        return settings;
    }

    /// @brief 恢复主 View 的持久请求并复用值域校验, 实体相机的存在性稍后统一检查.
    static Renderer::ViewDocumentRequests ReadView(const Field &field)
    {
        field.Object({"cameraPose", "cameraEntityId", "requested"});
        const auto pose = field.Required("cameraPose");
        pose.Object({"translation", "rotation"});
        const auto requested = field.Required("requested");
        requested.Object({"renderScale", "physicalCamera", "antiAliasing", "opaquePath", "dispersionQuality",
                          "ambientOcclusion", "shadows", "contactShadows", "screenSpaceReflections", "heightFog",
                          "depthOfField", "bloom", "colorGrading"});
        // 在窄化前核对原数值范围, 防止端点附近的非法值舍入成合法比例.
        const auto scale = requested.Required("renderScale");
        const auto renderScale = scale.Number();
        if (renderScale < Renderer::MinRenderScale || renderScale > Renderer::MaxRenderScale)
        {
            scale.Error("Outside the supported render scale range");
        }
        const auto camera = field.Required("cameraEntityId");
        Renderer::ViewDocumentRequests view{.cameraPose = ReadPose(pose),
                                            .renderScale = static_cast<float>(renderScale)};
        if (!camera.IsNull())
        {
            view.cameraEntityId = camera.Text();
        }
        if (const auto physical = requested.Optional("physicalCamera"))
        {
            // 仅整个对象缺席时沿用 View 缺省; 显式 null, 缺字段和未知字段都交给严格读取拒绝.
            view.physicalCamera = ReadPhysicalCamera(*physical);
        }
        // 缺席和显式 none 都保留 View 缺省. 显式 null 走 Text 的字段错误, 不是缺席.
        if (const auto aa = requested.Optional("antiAliasing"))
        {
            const auto value = aa->Text();
            if (value == "fxaa")
            {
                view.antiAliasing = Renderer::AntiAliasing::Fxaa;
            }
            else if (value == "taa")
            {
                view.antiAliasing = Renderer::AntiAliasing::Taa;
            }
            else if (value != "none")
            {
                aa->Error("Expected none, fxaa or taa");
            }
        }
        // 旧 v1 的缺省值来自 ViewDocumentRequests. 显式字段的类型和值在原 JSON 路径上报错.
        if (const auto path = requested.Optional("opaquePath"))
        {
            const auto value = path->Text();
            if (value == "forward-plus")
            {
                view.opaquePath = Renderer::OpaquePath::ForwardPlus;
            }
            else if (value == "deferred")
            {
                view.opaquePath = Renderer::OpaquePath::Deferred;
            }
            else if (value != "forward")
            {
                path->Error("Expected forward, forward-plus or deferred");
            }
        }
        if (const auto quality = requested.Optional("dispersionQuality"))
        {
            const auto value = quality->Text();
            if (value == "single-ior")
            {
                view.dispersionQuality = Renderer::DispersionQuality::SingleIor;
            }
            else if (value != "rgb")
            {
                quality->Error("Expected rgb or single-ior");
            }
        }
        if (const auto ao = requested.Optional("ambientOcclusion"))
        {
            view.ambientOcclusion = ReadAmbientOcclusion(*ao);
        }
        // view 从缺省构造, 旧 v1 不继承当前视口的阴影配置. 平级的接触档位按自身字段恢复.
        if (const auto shadows = requested.Optional("shadows"))
        {
            view.shadows = ReadShadows(*shadows);
        }
        if (const auto contact = requested.Optional("contactShadows"))
        {
            const auto quality = std::ranges::find(DocumentContactShadowQualities, contact->Text());
            if (quality == DocumentContactShadowQualities.end())
            {
                contact->Error("Expected off, low or high");
            }
            view.contactShadows = static_cast<Renderer::ContactShadowQuality>(
                quality - DocumentContactShadowQualities.begin());
        }
        if (const auto reflections = requested.Optional("screenSpaceReflections"))
        {
            const auto quality = std::ranges::find(DocumentReflectionQualities, reflections->Text());
            if (quality == DocumentReflectionQualities.end())
            {
                reflections->Error("Expected off, low or high");
            }
            view.screenSpaceReflections = static_cast<Renderer::ReflectionQuality>(
                quality - DocumentReflectionQualities.begin());
        }
        if (const auto fog = requested.Optional("heightFog"))
        {
            const auto quality = fog->Text();
            if (quality == "analytic")
            {
                view.heightFog = Renderer::HeightFogQuality::Analytic;
            }
            else if (quality != "off")
            {
                fog->Error("Expected off or analytic");
            }
        }
        if (const auto dof = requested.Optional("depthOfField"))
        {
            const auto value = dof->Text();
            if (value == "physical")
            {
                view.depthOfField = Renderer::DepthOfFieldQuality::Physical;
            }
            else if (value != "off")
            {
                dof->Error("Expected off or physical");
            }
        }
        if (const auto bloom = requested.Optional("bloom"))
        {
            view.bloom = ReadBloom(*bloom);
        }
        if (const auto grading = requested.Optional("colorGrading"))
        {
            view.colorGrading = ReadColorGrading(*grading);
        }
        if (auto error = Renderer::View::ValidateDocumentRequests(view))
        {
            field.Error(error->View());
        }
        return view;
    }

    /// @brief 解码可共存的雾介质和环境源字段. 纯介质文档可跳过源解析.
    /// 此处取得介质的类型化数值, Scene::Create 在候选发布前检查其领域值域.
    static void ReadEnvironment(const Field &field, ParsedSceneDocument &doc)
    {
        field.Object({"path", "rotation", "intensity", "lighting", "sky", "heightFog"});
        if (const auto fog = field.Optional("heightFog"))
        {
            fog->Object(HeightFogFields);
            doc.heightFog = Scene::HeightFogMedium{
                fog->Required("baseHeightMeters").Number(),
                fog->Required("densityPerMeter").Number(),
                fog->Required("heightFalloffPerMeter").Number(),
                fog->Required("maxDistanceMeters").Number(),
                fog->Required(ScatterRadianceField).Vector<double, 3>()};
        }
        if (doc.heightFog && !field.Optional("path") && !field.Optional("rotation") &&
            !field.Optional("intensity") && !field.Optional("lighting") && !field.Optional("sky"))
        {
            return;
        }
        const auto rotation = field.Required("rotation").Vector<double, 4>();
        if (!Scene::IsValidPose(Scene::Pose{{}, rotation}))
        {
            field.Required("rotation").Error("Expected a unit xyzw rotation");
        }
        const auto intensity = field.Required("intensity").Number();
        if (intensity < 0)
        {
            field.Required("intensity").Error("Expected nonnegative environment intensity");
        }
        const bool lighting = field.Required("lighting").Flag();
        const bool sky = field.Required("sky").Flag();
        if (!lighting && !sky)
        {
            field.Error("Enable at least one environment role");
        }
        doc.environment = EnvironmentFileReference{field.Required("path").Resource(L"Environments"),
                                                   {rotation, intensity, lighting, sky}};
    }

    /// @brief 在资产准入之前检查文档自己的 ID, 引用及环. GPU/Asset 状态无需参与这些判断.
    static void ValidateLinks(const ParsedSceneDocument &doc, const Field &entities, const Field &view)
    {
        const auto count = doc.entities.size();
        std::unordered_map<std::string_view, std::size_t> ids;
        ids.reserve(count);
        std::vector<bool> isModel(count, false);
        for (const auto &model : doc.models)
        {
            isModel[model.entity] = true;
        }
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto &id = doc.entities[i].id;
            if (id.empty() || !ids.try_emplace(id, i).second)
            {
                entities.Item(i).Required("id").Error("Empty or repeated entity ID");
            }
        }
        if (doc.view.cameraEntityId)
        {
            const auto camera = ids.find(*doc.view.cameraEntityId);
            if (camera == ids.end() || !doc.entities[camera->second].properties.camera)
            {
                view.Required("cameraEntityId").Error("Expected an entity with a camera");
            }
        }
        std::vector<std::size_t> parents(count, count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto &record = doc.entities[i];
            if (record.parent)
            {
                const auto parent = ids.find(*record.parent);
                if (parent == ids.end())
                {
                    entities.Item(i).Required("parent").Error("Missing parent entity");
                }
                parents[i] = parent->second;
            }
            if (record.source)
            {
                const auto root = ids.find(record.source->instanceEntityId);
                if (root == ids.end() || !isModel[root->second] || isModel[i])
                {
                    entities.Item(i).Required("sourceRef").Error("Invalid instance root");
                }
            }
        }
        std::vector<std::size_t> visited(count, count);
        for (std::size_t i = 0; i < count; ++i)
        {
            if (visited[i] != count)
            {
                continue;
            }
            auto node = i;
            while (node != count && visited[node] == count)
            {
                visited[node] = i;
                node = parents[node];
            }
            if (node != count && visited[node] == i)
            {
                entities.Item(node).Required("parent").Error("Hierarchy contains a cycle");
            }
        }
    }

    // 有界解析, 类型解码和引用检查全部成功后才返回拥有型候选, 不在此访问活动 Scene/View.
    ParsedSceneDocument DecodeSceneDocument(std::span<const std::byte> bytes, std::stop_token stop)
    {
        if (bytes.empty() || bytes.size() > DocumentByteLimit)
        {
            throw Core::BoundedText("Empty scene document or document byte limit exceeded");
        }
        std::vector<std::unordered_set<std::string>> keys;
        std::size_t nodes = 0;
        SceneJsonNumberLocation number;
        // 在建树过程中拒绝重复键和超预算输入, 不能等 DOM 覆盖同名字段后再判重.
        auto event = [&](int depth, Json::parse_event_t type, Json &value)
        {
            if (stop.stop_requested())
            {
                throw Core::BoundedText("Document parsing was cancelled");
            }
            const bool node = type == Json::parse_event_t::object_start || type == Json::parse_event_t::array_start ||
                type == Json::parse_event_t::value;
            if (depth > DocumentDepthLimit || (node && ++nodes > DocumentNodeLimit))
            {
                throw Core::BoundedText("Scene document structure budget exceeded");
            }
            if (type == Json::parse_event_t::object_start)
            {
                keys.emplace_back();
            }
            else if (type == Json::parse_event_t::object_end)
            {
                keys.pop_back();
            }
            else if (type == Json::parse_event_t::key)
            {
                const auto &key = value.get_ref<const std::string &>();
                if (!keys.back().insert(key).second)
                {
                    Core::BoundedText error("Repeated JSON object key: ");
                    if (!number.ViewOptionPath().empty())
                    {
                        error.Append(number.ViewOptionPath());
                        error.Append("/");
                    }
                    error.Append(DiagnosticKey(key));
                    throw error;
                }
            }
            number.Observe(depth, type, value);
            return true;
        };
        const auto *first = reinterpret_cast<const char *>(bytes.data());
        Json json;
        SceneJsonSax sax(json, event, number);
        [[maybe_unused]] const bool parsed = Json::sax_parse(first, first + bytes.size(), &sax);
        assert(parsed); // SAX 回调不中途停止, 错误由异常交还文件事务.
        // JSON 结构通过后按 v1 类型解码, 再在资产请求之前检查跨实体引用与环.
        const Field root(json, "");
        root.Object({"version", "entities", "mainView", "environment"});
        const auto version = root.Required("version");
        if (version.Index() != 1)
        {
            version.Error("Unsupported scene document version");
        }
        ParsedSceneDocument doc;
        if (const auto field = root.Optional("environment"))
        {
            ReadEnvironment(*field, doc);
        }
        const auto view = root.Required("mainView");
        doc.view = ReadView(view);
        const auto list = root.Required("entities");
        const auto count = list.Size();
        doc.entities.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            if (stop.stop_requested())
            {
                throw Core::BoundedText("Document decoding was cancelled");
            }
            doc.entities.push_back(ReadEntity(list.Item(i), doc));
        }
        ValidateLinks(doc, list, view);
        return doc;
    }
}
