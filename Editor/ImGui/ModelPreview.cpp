#include "ModelPreview.hpp"

/// @file
/// @brief 从已发布的 glTF 源场景取景, 在固定正交视角下计算深度和材质覆盖. 无逐卡场景和 GPU 资源.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <Asset/ModelAsset.hpp>

namespace Physara::Editor::Detail::ModelPreview
{
    using Work = ModelPreviewWork;
    using Point = glm::dvec3;
    using Color = glm::dvec4;

    // 按平铺的父先子后顺序保存每次引用. 线性部分与平移分开, 先减去公共原点再加局部顶点.
    struct Node
    {
        std::uint32_t index;
        glm::dmat4 world;
        Point residual; ///< 父级很远时, 保存相加损失的低位位移.
        glm::dmat3 area{1.}; ///< 局部有向面积向量到世界的变换. 无需可逆, 不含平移.
    };

    // 深度沿观察方向指向眼点, 较大者胜出. 未覆盖的子样本保留线性灰底, 与表面一起参与最终平均.
    struct Sample
    {
        double depth = -std::numeric_limits<double>::infinity();
        static constexpr float Background = .105f;
        std::array<float, 3> rgb{Background, Background, Background};
    };

    // 两块按已准入数量精确分配的数组是全部变长工作区. 无递归, 不按顶点数分配临时容器.
    static_assert(sizeof(Node) * Work::NodeLimit + sizeof(Sample) * 256 * 256 * 4 < Work::WorkspaceLimit);

    static bool Finite(Point p) noexcept
    {
        return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
    }

    // 先在最大分量上归一, 避免极小或极大尺度在求长度时损失方向.
    static Point Unit(Point v) noexcept
    {
        const double scale = std::max({std::abs(v.x), std::abs(v.y), std::abs(v.z)});
        return scale > 0 ? glm::normalize(v / scale) : Point(0.);
    }

    // 源矩阵按列存储. TRS 路径把 xyzw 改排为 GLM 构造顺序, 缩放施加到旋转基列, 平移保持原单位.
    static glm::dmat4 Local(const Asset::ModelTransform &source) noexcept
    {
        if (source.matrix)
        {
            return glm::make_mat4(source.matrix->data());
        }
        const auto &r = source.rotation;
        auto local = glm::mat4_cast(glm::normalize(glm::dquat(r[3], r[0], r[1], r[2])));
        for (int i = 0; i < 3; ++i)
        {
            local[i] *= source.scale[i];
            local[3][i] = source.translation[i];
        }
        return local;
    }

    static constexpr auto TransformFailure = "3D preview cannot represent this transform";

    // 索引和树形约束已由导入器验证. 容量按引用而非去重后的 mesh 计算, 空槽也计访问次数.
    static bool Gather(const Asset::ModelRecord &model, Node *nodes, Work &work, std::stop_token stop)
    {
        const auto append = [&](const auto &indices, const Node &parent)
        {
            if (indices.size() > model.nodes.size() - work.nodes)
            {
                work.failure = "3D preview node limit";
                return false;
            }
            for (auto index : indices)
            {
                if (stop.stop_requested())
                {
                    return false;
                }
                const auto local = Local(model.nodes[index].local);
                auto world = parent.world * local;
                // 父级平移可能远大于子级间距. 用实际加回的增量估计舍入余量, 交给子节点和相对定位.
                const auto offset = glm::dmat3(parent.world) * Point(local[3]) + parent.residual;
                const Point base(parent.world[3]);
                const Point sum = base + offset;
                const Point delta = sum - base;
                world[3] = glm::dvec4(sum, 1.);
                if (!Finite(sum) || !Finite(Point(world[0])) || !Finite(Point(world[1])) || !Finite(Point(world[2])))
                {
                    work.failure = TransformFailure;
                    return false;
                }
                // 余子式矩阵直接变换两条边的叉积. 按层组合让压成线的父级在子级旋转后仍保持零面积.
                const glm::dmat3 axes(local);
                const glm::dmat3 area(glm::cross(axes[1], axes[2]), glm::cross(axes[2], axes[0]),
                                      glm::cross(axes[0], axes[1]));
                nodes[work.nodes++] = {index, world, (base - (sum - delta)) + (offset - delta), parent.area * area};
            }
            return true;
        };
        if (!append(model.roots, Node{0, glm::dmat4(1.), Point(0.)}))
        {
            return false;
        }
        for (std::size_t i = 0; i < work.nodes; ++i)
        {
            const auto &source = model.nodes[nodes[i].index];
            if (stop.stop_requested() || !append(source.children, nodes[i]))
            {
                return false;
            }
            if (!source.mesh)
            {
                continue;
            }
            for (const auto &primitive : model.meshes[*source.mesh].primitives)
            {
                if (stop.stop_requested())
                {
                    return false;
                }
                if (work.primitives == Work::PrimitiveLimit)
                {
                    work.failure = "3D preview primitive limit";
                    return false;
                }
                ++work.primitives;
                const auto count = primitive.indices.size() / 3;
                if (count > Work::TriangleLimit - work.triangles)
                {
                    work.failure = "3D preview triangle limit";
                    return false;
                }
                work.triangles += count;
            }
        }
        return true;
    }

    // 在窄化为整数前消除大坐标中的整周期. 双线性过滤的两个相邻纹素分别寻址, 跨缝时保留两侧.
    struct Axis
    {
        int first;
        double weight;
        int size;
        std::uint32_t wrap;

        Axis(double value, std::uint32_t extent, std::uint32_t mode, bool nearest) noexcept
            : size(int(extent)), wrap(mode)
        {
            const double uv = wrap == 33071 ? std::clamp(value, 0., 1.) : std::fmod(value, 2.);
            const double texel = uv * size - (nearest ? 0. : .5);
            first = int(std::floor(texel));
            weight = texel - first;
        }

        // glTF 的 33071 钳位到边缘, 33648 按双倍周期折返, 其余已验证的重复模式按单周期回绕.
        int Index(int offset) const noexcept
        {
            const int i = first + offset;
            if (wrap == 33071)
            {
                return std::clamp(i, 0, size - 1);
            }
            const int period = wrap == 33648 ? size * 2 : size;
            const int k = (i % period + period) % period;
            return k < size ? k : period - k - 1;
        }
    };

    // 一次访问只借用当前 Primitive 的三个角及其材质. positions 已扣除共同平移, normal 朝向源正面.
    struct Face
    {
        const Asset::ModelRecord &model;
        const Asset::ModelMaterial &material;
        std::array<const Asset::ModelVertex *, 3> vertices;
        std::array<Point, 3> positions;
        Point normal;
        glm::dmat3 normals;
        bool mirrored;

        // glTF 的 UV 原点对应图像首行. 基色 RGB 在纹素间插值前解码, 覆盖 A 与粗糙度 G, 金属度 B 保持线性.
        Color Texture(Asset::MaterialSlot kind, Point weights) const noexcept
        {
            const auto &slot = material.slots[std::size_t(kind)];
            if (!slot)
            {
                return Color(1.);
            }
            const auto coord = [&](int i)
            {
                return glm::dvec2(glm::make_vec2(vertices[i]->uv[slot->texCoord].data()));
            };
            auto uv = coord(0) + (coord(1) - coord(0)) * weights.y + (coord(2) - coord(0)) * weights.z;
            uv *= glm::dvec2(glm::make_vec2(slot->scale.data()));
            const double c = std::cos(double(slot->rotationRadians)), s = std::sin(double(slot->rotationRadians));
            uv = glm::dmat2(c, s, -s, c) * uv + glm::dvec2(glm::make_vec2(slot->offset.data()));
            const auto &texture = model.textures[slot->texture];
            const auto &image = model.images[texture.image].pixels;
            const auto &sampler = model.samplers[texture.sampler];
            // 卡片只采源图第零层, 以放大过滤方式选择最近点或双线性, 不估算屏幕导数和 mip.
            const bool nearest = sampler.magFilter == 9728;
            const Axis x(uv.x, image.width, sampler.wrapS, nearest);
            const Axis y(uv.y, image.height, sampler.wrapT, nearest);
            const auto read = [&](int u, int v)
            {
                const auto *p = image.Pixels().data() + (std::size_t(y.Index(v)) * image.width + x.Index(u)) * 4;
                if (kind == Asset::MaterialSlot::BaseColor)
                {
                    return Color(PreviewLinear(p[0]), PreviewLinear(p[1]), PreviewLinear(p[2]), p[3] / 255.);
                }
                return Color(0., p[1] / 255., p[2] / 255., 1.);
            };
            if (nearest)
            {
                return read(0, 0);
            }
            return glm::mix(glm::mix(read(0, 0), read(1, 0), x.weight),
                            glm::mix(read(0, 1), read(1, 1), x.weight), y.weight);
        }

        // 只表达核心表面. MASK 未命中和 BLEND 未覆盖的子样本都不能写深度.
        bool Shade(Point weights, Point eye, bool back, int sub, Sample &sample) const noexcept
        {
            // 从首顶点插值差量. 常量 A 精确落在 cutoff 时, 三个舍入后的权重之和不能造成误丢弃.
            const auto color = [&](int i) { return Color(glm::make_vec4(vertices[i]->color.data())); };
            const Color vertex = color(0) + (color(1) - color(0)) * weights.y + (color(2) - color(0)) * weights.z;
            const Color texel = Texture(Asset::MaterialSlot::BaseColor, weights);
            const Color base = vertex * Color(glm::make_vec4(material.baseColor.data())) * texel;
            // 先把插值后的 A 转回 float, 再按材质, 顶点, 纹素的顺序相乘. 204/255 恰好命中 0.8f.
            const float coverage = material.baseColor[3] * float(vertex.a) * float(texel.a);
            // BLEND 用四个固定阈值把透明度近似成覆盖数. 每个子样本只存最近表面, 不混合多层颜色.
            constexpr double Thresholds[]{.125, .625, .875, .375};
            if ((material.alphaMode == Asset::ModelAlpha::Mask && coverage < material.alphaCutoff) ||
                (material.alphaMode == Asset::ModelAlpha::Blend && coverage <= Thresholds[sub]))
            {
                return false;
            }
            Point rgb(base);
            if (!material.unlit)
            {
                Point n(0.);
                for (int i = 0; i < 3; ++i)
                {
                    n += Point(glm::make_vec3(vertices[i]->normal.data())) * weights[i];
                }
                n = Unit(normals * n);
                if (n == Point(0.))
                {
                    n = normal;
                }
                if (back)
                {
                    n = -n;
                }
                const auto mr = Texture(Asset::MaterialSlot::MetallicRoughness, weights);
                const double metal = material.metallic * mr.b, rough = material.roughness * mr.g;
                // 固定主光与视向补光便于横向比较. 粗糙度调节高光宽度, 金属度在漫反射与有色反射间分配亮度.
                const Point key = glm::normalize(Point(-.35, .85, .55));
                const double diffuse = .28 + .10 * n.y + .65 * std::max(0., glm::dot(n, key))
                                       + .16 * std::max(0., glm::dot(n, eye));
                const double highlight = std::max(0., glm::dot(n, Unit(key + eye)));
                const double gloss = 1. - rough;
                const double specular = (.25 + gloss) * std::pow(highlight, 4. + 76. * gloss * gloss);
                rgb = rgb * diffuse * (1. - .66 * metal) + glm::mix(Point(.06), rgb, metal) *
                      (specular + .18 * metal) + Point(.025 * diffuse);
            }
            sample.rgb = {float(rgb.r), float(rgb.g), float(rgb.b)};
            return true;
        }
    };

    // 正交投影保持重心坐标. 正 Z 朝眼, Y 向下, 第零行直接交给 UI.
    struct Camera
    {
        Point eye, right, up;
        Point minimum{std::numeric_limits<double>::max()};
        Point maximum{std::numeric_limits<double>::lowest()};
        Point fallback{};
        double largest{};

        explicit Camera(Point direction) noexcept : eye(Unit(direction))
        {
            const Point axis = std::abs(eye.y) < .999 ? Point(0, 1, 0) : Point(0, 0, 1);
            right = Unit(glm::cross(axis, eye));
            up = glm::cross(eye, right);
        }

        Point Project(Point p) const noexcept
        {
            return {glm::dot(p, right), -glm::dot(p, up), glm::dot(p, eye)};
        }
    };

    // 每轮复用只读索引. 取景与绘制执行相同的退化判定, 未引用的顶点和无网格节点不参与范围.
    template<class Visit>
    static bool Walk(const Asset::ModelRecord &model, const Node *nodes, Work &work, std::stop_token stop,
                     Visit visit)
    {
        Point origin(0.), low(0.);
        bool first = true;
        for (std::size_t i = 0; i < work.nodes; ++i)
        {
            if (stop.stop_requested())
            {
                return false;
            }
            const auto &node = nodes[i];
            const auto mesh = model.nodes[node.index].mesh;
            if (!mesh)
            {
                continue;
            }
            const glm::dmat3 basis(node.world);
            const double determinant = glm::determinant(basis);
            // 只有一个轴压扁时仍可能存在有面积的面. 无逆矩阵时让 Shade 用变换后的面法线.
            const auto normals = determinant == 0 ? glm::dmat3(0.) : glm::transpose(glm::inverse(basis));
            for (const auto &primitive : model.meshes[*mesh].primitives)
            {
                if (primitive.indices.empty())
                {
                    continue;
                }
                if (!std::isfinite(determinant) || !Finite(normals[0]) || !Finite(normals[1]) || !Finite(normals[2]))
                {
                    work.failure = TransformFailure;
                    return false;
                }
                const Point translation(node.world[3]);
                if (first)
                {
                    origin = translation;
                    low = node.residual;
                }
                const auto relative = (translation - origin) + (node.residual - low);
                Face face{model, model.materials[primitive.material], {}, {}, {}, normals, determinant < 0};
                for (std::size_t j = 0; j < primitive.indices.size(); j += 3)
                {
                    if (stop.stop_requested())
                    {
                        return false;
                    }
                    std::array<Point, 3> local;
                    for (int k = 0; k < 3; ++k)
                    {
                        const auto &vertex = primitive.vertices[primitive.indices[j + k]];
                        face.vertices[k] = &vertex;
                        local[k] = Point(glm::make_vec3(vertex.position.data()));
                    }
                    // 先判定有向面积, 再计算位置. 从远处的两个已平移顶点作差可能给线段引入虚假面积.
                    const Point cross = node.area * glm::cross(local[1] - local[0], local[2] - local[0]);
                    if (!Finite(cross))
                    {
                        work.failure = TransformFailure;
                        return false;
                    }
                    if (cross == Point(0.))
                    {
                        continue;
                    }
                    // 直到首个非零面积的面才固定原点及低位余量. 跳过整段退化几何时下个节点会重选.
                    first = false;
                    for (int k = 0; k < 3; ++k)
                    {
                        face.positions[k] = relative + basis * local[k];
                    }
                    face.normal = Unit(face.mirrored ? -cross : cross);
                    if (!visit(face, std::max({std::abs(cross.x), std::abs(cross.y), std::abs(cross.z)})))
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    // 256 分之一像素网格, 顶行朝下. 正向边函数采用左上包含规则, 避免相邻面同时写入共享边.
    using Pixel = glm::i64vec2;
    static std::int64_t Area(Pixel a, Pixel b, Pixel p) noexcept
    {
        return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
    }

    static bool Inclusive(Pixel a, Pixel b) noexcept
    {
        return b.y < a.y || (b.y == a.y && b.x > a.x);
    }

    struct Raster
    {
        int edge;
        const Camera &camera;
        double scale;
        Sample *samples;
        Work &work;
        std::stop_token stop;
        bool covered{};

        // 仅在当前面内调整角顺序以统一边函数符号. 返回 false 时整轮作废, 先前写过的样本不能交付.
        bool Draw(Face &face) noexcept
        {
            std::array<Pixel, 3> points;
            Point depth;
            int x0 = edge, y0 = edge, x1 = 0, y1 = 0;
            for (int i = 0; i < 3; ++i)
            {
                const auto p = camera.Project(face.positions[i]);
                const Point center = camera.minimum * .5 + camera.maximum * .5;
                const double x = (p.x - center.x) * scale + edge * .5;
                const double y = (p.y - center.y) * scale + edge * .5;
                if (!(x >= 0 && y >= 0 && x <= edge && y <= edge))
                {
                    work.failure = TransformFailure;
                    return false;
                }
                points[i] = {std::llround(x * 256), std::llround(y * 256)};
                depth[i] = p.z;
                x0 = std::min(x0, int(x));
                y0 = std::min(y0, int(y));
                x1 = std::max(x1, int(std::ceil(x)));
                y1 = std::max(y1, int(std::ceil(y)));
            }
            auto area = Area(points[0], points[1], points[2]);
            // 投影的 Y 轴已反向. 先用原绕序和实例镜像判背面, 再同步交换深度与材质插值的角索引.
            const bool back = (area > 0) != face.mirrored;
            if (!area || (back && !face.material.doubleSided))
            {
                return true;
            }
            if (area < 0)
            {
                std::swap(points[1], points[2]);
                std::swap(depth[1], depth[2]);
                std::swap(face.vertices[1], face.vertices[2]);
                area = -area;
            }
            // 先为整个裁剪矩形扣费, 包含未命中与被遮挡的子样本. 换观察方向不退还已用额度.
            const auto tests = std::size_t(x1 - x0) * (y1 - y0) * 4;
            if (tests > Work::SampleLimit - work.samples)
            {
                work.failure = "3D preview sample limit. Try a smaller grid.";
                return false;
            }
            work.samples += tests;
            const auto &[a, b, c] = points;
            const int minU = Inclusive(b, c) ? 0 : 1;
            const int minV = Inclusive(c, a) ? 0 : 1;
            const int minW = Inclusive(a, b) ? 0 : 1;
            for (int y = y0; y < y1; ++y)
            {
                if (stop.stop_requested())
                {
                    return false;
                }
                for (int x = x0; x < x1; ++x)
                {
                    for (int sub = 0; sub < 4; ++sub)
                    {
                        const Pixel p(x * 256 + 64 + (sub % 2) * 128, y * 256 + 64 + (sub / 2) * 128);
                        const auto u = Area(b, c, p), v = Area(c, a, p), w = Area(a, b, p);
                        if (u < minU || v < minV || w < minW)
                        {
                            continue;
                        }
                        const Point weights = Point(double(u), double(v), double(w)) / double(area);
                        const double z = depth.x + (depth.y - depth.x) * weights.y +
                                         (depth.z - depth.x) * weights.z;
                        auto &sample = samples[(y * edge + x) * 4 + sub];
                        // 等深保留第一次写入. 被丢弃的覆盖不改变颜色或深度.
                        if (z > sample.depth && face.Shade(weights, camera.eye, back, sub, sample))
                        {
                            sample.depth = z;
                            covered = true;
                        }
                    }
                }
            }
            return true;
        }
    };

    // 只在低对比表面的内沿加一像素中性描边. 沿相同子样本位置查相邻像素, 不改内部材质,
    // 不向背景, 透明区或 MASK 孔洞写色. 无覆盖的深度哨兵始终保留原底色.
    static bool NeedsOutline(const Sample *sample, int pixel, int edge) noexcept
    {
        if (!std::isfinite(sample->depth) || std::ranges::any_of(sample->rgb, [](float channel)
            {
                return std::abs(channel - Sample::Background) > .04f;
            }))
        {
            return false;
        }
        const int x = pixel % edge, y = pixel / edge;
        // 每个像素连续存四个样本. 先短路画布边界, 再按相同子样本编号比较四邻的覆盖.
        return x == 0 || x == edge - 1 || y == 0 || y == edge - 1 ||
               !std::isfinite(sample[-4].depth) || !std::isfinite(sample[4].depth) ||
               !std::isfinite(sample[-4 * edge].depth) || !std::isfinite(sample[4 * edge].depth);
    }

    // 四个子样本在线性域等权合成, 每个通道只编码一次. 背景已计入 RGB, UI 不再按覆盖率混合.
    static PreviewPixels Resolve(const Sample *samples, int edge, Work &work, std::stop_token stop)
    {
        PreviewPixels result{std::uint32_t(edge), std::uint32_t(edge), {}, edge, edge};
        result.rgba.resize(std::size_t(edge) * edge * 4);
        const auto background = DisplayByte(Sample::Background);
        bool visible = false;
        for (int i = 0; i < edge * edge; ++i)
        {
            if (stop.stop_requested())
            {
                return {};
            }
            Point sum(0.);
            for (int sub = 0; sub < 4; ++sub)
            {
                const auto &sample = samples[i * 4 + sub];
                sum += NeedsOutline(&sample, i, edge) ? Point(.62) : Point(glm::make_vec3(sample.rgb.data()));
            }
            for (int k = 0; k < 3; ++k)
            {
                const auto value = DisplayByte(sum[k] * .25);
                result.rgba[i * 4 + k] = value;
                visible |= value != background;
            }
            result.rgba[i * 4 + 3] = 255;
        }
        // 写过深度只证明有覆盖. 解析后若所有字节都与灰底相同, 让目录保留类型图标和原因.
        if (!visible)
        {
            work.failure = "No visible contrast. Try a larger grid.";
            return {};
        }
        return result;
    }
}

namespace Physara::Editor::Detail
{
    // 先按实例核算源工作量. 每个方向先遍历取景, 再沿相同层级绘制, 仅在整轮完成后解析像素.
    PreviewPixels RenderModelPreview(const Asset::ModelRecord &model, int edge, ModelPreviewWork &work,
                                     std::stop_token stop)
    {
        using namespace ModelPreview;
        work = {};
        if (edge != 64 && edge != 128 && edge != 256)
        {
            work.failure = "Unsupported 3D preview size";
            return {};
        }
        if (model.nodes.size() > Work::NodeLimit)
        {
            work.failure = "3D preview node limit";
            return {};
        }
        auto nodes = std::make_unique<Node[]>(model.nodes.size());
        work.bytes = model.nodes.size() * sizeof(Node);
        if (!Gather(model, nodes.get(), work, stop))
        {
            return {};
        }
        std::unique_ptr<Sample[]> samples;
        const Point eye(.85, .65, 1.3);
        Point fallback{};
        for (int pass = 0; pass < 3; ++pass)
        {
            // 首选固定斜视. 无覆盖时依次试反面及最大有效面的正面, 不为每个零件单独取景.
            Camera camera(pass == 0 ? eye : pass == 1 ? -eye : fallback);
            const auto fit = [&](const Face &face, double area)
            {
                // 叉积分量的最大绝对值给出轴面对齐投影中的最大二倍面积, 仅用于选择备用观察方向.
                if (area > camera.largest)
                {
                    camera.largest = area;
                    camera.fallback = face.normal;
                }
                for (const auto p : face.positions)
                {
                    const Point projected = camera.Project(p);
                    if (!Finite(projected))
                    {
                        work.failure = TransformFailure;
                        return false;
                    }
                    camera.minimum = glm::min(camera.minimum, projected);
                    camera.maximum = glm::max(camera.maximum, projected);
                }
                return true;
            };
            if (!Walk(model, nodes.get(), work, stop, fit))
            {
                return {};
            }
            if (!camera.largest)
            {
                work.failure = "No drawable triangles in this source scene";
                return {};
            }
            fallback = camera.fallback;
            const auto extent = camera.maximum - camera.minimum;
            const double span = std::max(extent.x, extent.y);
            if (span == 0.)
            {
                continue;
            }
            // 以较长投影轴占画布的 84% 为准, 另一轴沿用同一比例, 每侧至少留约 8% 的空白.
            const double scale = .84 * edge / span;
            if (!(scale > 0) || !std::isfinite(scale))
            {
                work.failure = TransformFailure;
                return {};
            }
            if (!samples)
            {
                const auto count = std::size_t(edge) * edge * 4;
                samples = std::make_unique<Sample[]>(count);
                work.bytes += count * sizeof(Sample);
            }
            // 仅在此前完全没有样本写入时进入下一轮, 仍然是初始背景和空深度.
            Raster raster{edge, camera, scale, samples.get(), work, stop};
            if (!Walk(model, nodes.get(), work, stop, [&](Face &face, double) { return raster.Draw(face); }))
            {
                return {};
            }
            if (raster.covered)
            {
                return Resolve(samples.get(), edge, work, stop);
            }
        }
        work.failure = "No visible samples. Check opacity or try a larger grid.";
        return {};
    }
}
