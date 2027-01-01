#include "GltfRefresh.hpp"

/// @file
/// @brief 从单次导入生成只读比较依据. 解析, 访问器范围和支持性仍由正式导入决定.

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace Physara::Asset::Gltf
{
    // 任何失败都不能用全零摘要冒充匹配的证据.
    static Core::Sha256Digest Digest(std::span<const std::byte> data)
    {
        const auto result = Core::ComputeSha256(data);
        if (const auto *value = std::get_if<Core::Sha256Digest>(&result))
        {
            return *value;
        }
        Reject(AssetError::HashFailed, "/", "Cannot fingerprint model refresh inputs");
    }

    // 保留完整原文, 包括解析时可忽略的扩展和 extras. 只移除字符串外的 JSON 空白.
    static std::string Compact(std::span<const std::byte> json, std::stop_token stop)
    {
        std::string result;
        result.reserve(json.size());
        bool quoted = false;
        bool escaped = false;
        for (std::size_t i = 0; i < json.size(); ++i)
        {
            if (i % 16384 == 0)
            {
                CheckStop(stop);
            }
            const char c = static_cast<char>(json[i]);
            if (!quoted && (c == ' ' || c == '\t' || c == '\n' || c == '\r'))
            {
                continue;
            }
            if (!escaped && c == '"')
            {
                quoted = !quoted;
            }
            escaped = quoted && !escaped && c == '\\';
            result.push_back(c);
        }
        return result;
    }

    // 在已经校验过的紧凑文本中切出一层直接成员. 不解析数值或重排字段.
    // 字符串整体跳过, 防止名称, URI 或扩展正文中的同名文本进入允许变化的路径.
    template <typename Visitor>
    static void Members(std::string_view container, Visitor visit)
    {
        if (container.size() < 3 || (container.front() != '{' && container.front() != '['))
        {
            return;
        }
        std::string_view key;
        std::size_t begin = 1;
        std::size_t index = 0;
        std::size_t depth = 0;
        for (std::size_t i = 1; i < container.size(); ++i)
        {
            const char c = container[i];
            if (c == '"')
            {
                while (++i < container.size() && container[i] != '"')
                {
                    if (container[i] == '\\')
                    {
                        ++i;
                    }
                }
            }
            else if (c == '[' || c == '{')
            {
                ++depth;
            }
            else if (depth != 0)
            {
                if (c == ']' || c == '}')
                {
                    --depth;
                }
            }
            else if (c == ':')
            {
                key = container.substr(begin, i - begin);
                begin = i + 1;
            }
            else if (c == ',' || i + 1 == container.size())
            {
                visit(key, container.substr(begin, i - begin), index++);
                begin = i + 1;
                key = {};
            }
        }
    }

    // 导入器已经校验这些字段的值域. 这里只识别指定长度的扁平数值数组, 其它写法留在描述中.
    static bool NumericArray(std::string_view value, std::size_t count)
    {
        return value.size() >= 3 && value.front() == '[' && value.back() == ']' &&
               value.find_first_not_of("-+0123456789.eE,", 1) == value.size() - 1 &&
               std::size_t(std::ranges::count(value, ',')) + 1 == count;
    }

    // key 和 value 借用同一个 json. 先标记成员及相邻的一个逗号, 延后收缩以保留遍历中的视图.
    static void MaskField(std::string &json, std::string_view key, std::string_view value)
    {
        auto first = key.data() - json.data();
        auto end = value.data() + value.size() - json.data();
        if (json[first - 1] == ',')
        {
            --first;
        }
        else if (json[end] == ',')
        {
            ++end;
        }
        std::fill(json.data() + first, json.data() + end, '\0');
    }

    // 比较键借用本次导入的非基色参数和各用途的纹理关联. 名称, 键序和源表下标都不足以排除互换.
    // 纹理下标仅在本次解码的紧凑表内有意义. 跨版本仍要核对完整有序描述.
    static auto MaterialRole(const ModelMaterial &m) noexcept
    {
        return std::tie(m.slots, m.unlit, m.doubleSided, m.alphaMode, m.alphaCutoff, m.metallic, m.roughness,
                        m.normalScale, m.occlusionStrength, m.emissive, m.emissiveStrength, m.ior,
                        m.specularFactor, m.specularColorFactor, m.clearcoatFactor, m.clearcoatRoughnessFactor,
                        m.clearcoatNormalScale, m.sheenColorFactor, m.sheenRoughnessFactor, m.anisotropyStrength,
                        m.anisotropyRotation, m.iridescenceFactor, m.iridescenceIor, m.iridescenceThicknessMinimum,
                        m.iridescenceThicknessMaximum, m.transmissionFactor, m.thicknessFactor, m.attenuationColor,
                        m.attenuationDistance.meters, m.dispersion);
    }

    // 按角色排序已选材质, 按源表下标返回可屏蔽基色的标记. 重合项保留基色, 不影响位置范围比较.
    static std::vector<bool> UniqueColors(const ModelRecord &record, std::size_t count)
    {
        std::vector<bool> allow(count);
        std::vector<const ModelMaterial *> roles;
        roles.reserve(count);
        for (const auto &material : record.materials)
        {
            if (material.sourceIndex)
            {
                roles.push_back(&material);
            }
        }
        const auto less = [](const auto *a, const auto *b) { return MaterialRole(*a) < MaterialRole(*b); };
        std::ranges::sort(roles, less);
        for (std::size_t i = 0; i < roles.size(); ++i)
        {
            allow[*roles[i]->sourceIndex] = (i == 0 || less(roles[i - 1], roles[i])) &&
                                            (i + 1 == roles.size() || less(roles[i], roles[i + 1]));
        }
        return allow;
    }

    // 以原表下标从已解码的槽追溯 POSITION 和材质. 在紧凑副本上屏蔽允许单独比较的值,
    // 保留父子次序, 属性索引和 URI. 返回空值只撤掉这条比较途径, 不拒绝已经通过的导入.
    static std::optional<Core::Sha256Digest> Mapping(std::string &json, const Json &root, const ModelRecord &record,
                                                      std::size_t available, std::stop_token stop)
    {
        if (record.meshes.empty() || json.find('\0') != std::string::npos)
        {
            return {};
        }
        const auto accessors = root.Field("accessors").Size();
        const auto hasMaterial = std::ranges::any_of(record.materials,
            [](const auto &m) { return m.sourceIndex.has_value(); });
        const auto count = hasMaterial ? root.Field("materials").Size() : 0;
        if (accessors > available || count > (available - accessors) / (sizeof(const ModelMaterial *) + 1))
        {
            return {};
        }
        // 标记按每项一字节估算, 材质还需为借用已解码记录的指针保留空间.
        const auto allowColor = UniqueColors(record, count);
        std::vector<bool> position(accessors);
        const auto meshes = root.Field("meshes");
        for (const auto &mesh : record.meshes)
        {
            CheckStop(stop);
            const auto slots = meshes.At(mesh.sourceIndex).Field("primitives");
            for (const auto &primitive : mesh.primitives)
            {
                const auto attributes = slots.At(primitive.sourceSlot).Field("attributes");
                position[attributes.Field("POSITION").Index()] = true;
            }
        }
        Members(json, [&](auto key, auto table, std::size_t)
        {
            if (key == "\"accessors\"")
            {
                Members(table, [&](auto, auto accessor, std::size_t i)
                {
                    if (i < position.size() && position[i])
                    {
                        Members(accessor, [&](auto field, auto value, std::size_t)
                        {
                            if ((field == "\"min\"" || field == "\"max\"") && NumericArray(value, 3))
                            {
                                const auto offset = value.data() - json.data();
                                std::fill_n(json.data() + offset + 1, value.size() - 2, '\0');
                            }
                        });
                    }
                });
            }
            if (key == "\"materials\"")
            {
                Members(table, [&](auto, auto material, std::size_t i)
                {
                    if (i < allowColor.size() && allowColor[i])
                    {
                        Members(material, [&](auto field, auto pbr, std::size_t)
                        {
                            if (field == "\"pbrMetallicRoughness\"")
                            {
                                Members(pbr, [&](auto name, auto value, std::size_t)
                                {
                                    if (name == "\"baseColorFactor\"" && NumericArray(value, 4))
                                    {
                                        MaskField(json, name, value);
                                    }
                                });
                                // 仅为给出基色而添加的对象在屏蔽后为空, 对应未写此对象时的缺省值.
                                if (pbr.size() >= 2 && pbr.front() == '{' &&
                                    pbr.find_first_not_of('\0', 1) == pbr.size() - 1)
                                {
                                    MaskField(json, field, pbr);
                                }
                            }
                        });
                    }
                });
            }
        });
        std::erase(json, '\0');
        // 收缩后不再借用原文本中的视图, 最终摘要仍按原数组顺序计算.
        CheckStop(stop);
        return Digest(std::as_bytes(std::span(json)));
    }

    // GLB 主块头已由 Document::Parse 检查. JSON 长度变化只移动后续块, 块头和载荷仍逐字计入.
    void CollectRefreshEvidence(ModelRecord &record, const Core::ResourceBytes &source, const Json &root,
                                std::size_t limit, std::stop_token stop)
    {
        constexpr std::array magic{std::byte{'g'}, std::byte{'l'}, std::byte{'T'}, std::byte{'F'}};
        const std::span bytes(source.bytes);
        const bool binary = bytes.size() >= magic.size() && std::ranges::equal(bytes.first(magic.size()), magic);
        auto json = bytes;
        std::span<const std::byte> payload;
        if (binary)
        {
            static_assert(std::endian::native == std::endian::little);
            std::uint32_t length{};
            std::memcpy(&length, bytes.data() + 12, sizeof(length));
            json = bytes.subspan(20, length);
            payload = bytes.subspan(20 + std::size_t(length));
        }
        record.descriptionFingerprint = binary ? Digest(json) : source.fingerprint;
        if (json.size() <= limit)
        {
            auto compact = Compact(json, stop);
            // Mapping 会就地改写副本. 先保存完整标记的摘要, 避免把数值更新误报为排版变化.
            const auto tokens = Digest(std::as_bytes(std::span(compact)));
            const auto mapping = Mapping(compact, root, record, limit - json.size(), stop);
            record.refresh = ModelRefreshEvidence{tokens, Digest(payload), mapping, binary};
        }
        // 只在导入时扫描解码结果. 顶点全部由紧密的浮点数组组成, 不散列容器或指针.
        static_assert(sizeof(ModelVertex) == 18 * sizeof(float));
        for (auto &mesh : record.meshes)
        {
            for (auto &primitive : mesh.primitives)
            {
                CheckStop(stop);
                const std::array parts{Digest(std::as_bytes(std::span(primitive.vertices))),
                                       Digest(std::as_bytes(std::span(primitive.indices)))};
                primitive.geometryFingerprint = Digest(std::as_bytes(std::span(parts)));
            }
        }
        for (auto &image : record.images)
        {
            CheckStop(stop);
            image.pixelFingerprint = Digest(std::as_bytes(image.pixels.Pixels()));
        }
    }
}

namespace Physara::Asset
{
    // 首项为主文件, 其余项以规范路径排序. 依赖的身份和字节都未变才可能只有排版差异.
    static bool SameDependencies(const ModelRecord &a, const ModelRecord &b) noexcept
    {
        if (a.inputFiles.empty() || a.inputFiles.size() != b.inputFiles.size())
        {
            return false;
        }
        for (std::size_t i = 1; i < a.inputFiles.size(); ++i)
        {
            const auto &x = a.inputFiles[i];
            const auto &y = b.inputFiles[i];
            if (x.source != y.source || x.fingerprint != y.fingerprint)
            {
                return false;
            }
        }
        return true;
    }

    // 先按项目内来源和持久指纹判定同版. 指纹不同才区分排版和内容, 任一端的可选依据都可能缺席.
    ModelDifference CompareModelSources(const ModelRecord &left, const ModelRecord &right) noexcept
    {
        if (!SameModelSource(left, right))
        {
            return ModelDifference::Unproven;
        }
        if (left.sourceVersion == right.sourceVersion)
        {
            return ModelDifference::Same;
        }
        const auto &a = left.refresh;
        const auto &b = right.refresh;
        const bool sameText = left.descriptionFingerprint &&
                              left.descriptionFingerprint == right.descriptionFingerprint;
        if (a && b && a->binary == b->binary)
        {
            if (a->tokens == b->tokens)
            {
                return !sameText && a->payload == b->payload && SameDependencies(left, right) ?
                    ModelDifference::Formatting : ModelDifference::Content;
            }
            if (a->mapping && a->mapping == b->mapping)
            {
                return ModelDifference::Content;
            }
        }
        // 保留原描述相同而外部依赖或嵌入载荷发生变化的兼容路径.
        return sameText ? ModelDifference::Content : ModelDifference::Unproven;
    }
}
