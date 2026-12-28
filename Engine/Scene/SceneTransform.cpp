#include "SceneState.hpp"

/// @file
/// @brief 求解局部 TRS 并合成世界矩阵和包围盒. 几何沿完整仿射链传播, 刚体朝向沿单位四元数链传播.
/// KeepWorld 在此生成候选, 由场景事务沿实际父链检查目标和后代.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <type_traits>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Physara::Scene
{
    // 用于单位四元数和局部轴拟合. 世界位置及图元位移另由事务按米和自身尺度约束.
    static constexpr double TransformTolerance = 1.e-5;

    /// @brief 拒绝不适合保存或矩阵表示的数值.
    static bool Finite(auto &&values) noexcept
    {
        return std::ranges::all_of(values, [](auto x) { return std::isfinite(x); });
    }

    bool IsValidPose(const Pose &pose) noexcept
    {
        const auto &q = pose.rotation;
        const double length = std::hypot(std::hypot(q[0], q[1]), std::hypot(q[2], q[3]));
        return Finite(pose.translation) && std::isfinite(length) && std::abs(length - 1) <= TransformTolerance;
    }

    bool ValidLocal(const LocalTransform &value) noexcept
    {
        return IsValidPose(value) && Finite(value.scale);
    }

    bool ValidCamera(const Camera &camera) noexcept
    {
        return std::visit([](const auto &v)
        {
            if constexpr (std::is_same_v<std::decay_t<decltype(v)>, Asset::ModelPerspective>)
            {
                return v.yfov > 0 && v.yfov < std::numbers::pi && std::isfinite(v.znear) && v.znear > 0 &&
                    (!v.zfar || (std::isfinite(*v.zfar) && *v.zfar > v.znear)) &&
                    (!v.aspectRatio || (std::isfinite(*v.aspectRatio) && *v.aspectRatio > 0));
            }
            else
            {
                return std::isfinite(v.xmag) && v.xmag > 0 && std::isfinite(v.ymag) && v.ymag > 0 &&
                    v.znear >= 0 && std::isfinite(v.zfar) && v.zfar > v.znear;
            }
        }, camera);
    }

    const char *LightError(const Light &light) noexcept
    {
        using Kind = Asset::ModelLightKind;
        if (!std::ranges::all_of(light.color, [](float x) { return x >= 0 && x <= 1; }))
        {
            return "Light color must be linear RGB in [0, 1]";
        }
        if (!std::isfinite(light.intensity) || light.intensity < 0)
        {
            return "Light intensity must be finite and nonnegative";
        }
        if (light.range && (!std::isfinite(*light.range) || *light.range <= 0 || light.type == Kind::Directional))
        {
            return "Light range must be absent or a positive finite distance on a local light";
        }
        if (light.type == Kind::Spot)
        {
            // Scene 和 v1 均存弧度. 内外锥须留有过渡区, 外锥的合法上界包含直角.
            return light.innerConeAngle >= 0 && light.outerConeAngle > light.innerConeAngle &&
                light.outerConeAngle <= std::numbers::pi / 2 ? nullptr :
                "Spot angles must satisfy 0 <= inner < outer <= 90 degrees";
        }
        if (light.type != Kind::Directional && light.type != Kind::Point)
        {
            return "Unsupported punctual light type";
        }
        return light.innerConeAngle == 0 && light.outerConeAngle == 0 ? nullptr :
            "Cone angles apply to Spot lights";
    }

    /// @brief 将 Scene 的 xyzw 值交给 GLM 的 wxyz 构造入口.
    static glm::dquat Quaternion(const Pose &pose) noexcept
    {
        const auto &q = pose.rotation;
        return {q[3], q[0], q[1], q[2]};
    }

    /// @brief 四元数的两种符号编码归并为同一世界朝向, 避免仅编码改变就推进相机版本.
    static std::array<double, 4> RotationComponents(const glm::dquat &rotation) noexcept
    {
        for (const double component : {rotation.w, rotation.x, rotation.y, rotation.z})
        {
            if (component < 0)
            {
                return {-rotation.x, -rotation.y, -rotation.z, -rotation.w};
            }
            if (component > 0)
            {
                break;
            }
        }
        return {rotation.x, rotation.y, rotation.z, rotation.w};
    }

    std::array<double, 3> WorldState::Forward() const noexcept
    {
        const auto direction = Quaternion(pose) * glm::dvec3(0.0, 0.0, -1.0);
        return {direction.x, direction.y, direction.z};
    }

    /// @brief 几何矩阵继续按列应用有符号缩放, 旋转可同时用于求刚体朝向.
    static glm::dmat4 Compose(const LocalTransform &local, const glm::dquat &rotation) noexcept
    {
        auto out = glm::mat4_cast(rotation);
        for (glm::length_t axis = 0; axis < 3; ++axis)
        {
            out[axis] *= local.scale[static_cast<std::size_t>(axis)];
        }
        out[3] = glm::dvec4(glm::make_vec3(local.translation.data()), 1.0);
        return out;
    }

    /// @brief 取与给定轴夹角最大的坐标轴, 使补齐零缩放列时投影有有效长度.
    static glm::dvec3 Perpendicular(const glm::dvec3 &direction) noexcept
    {
        const auto a = glm::abs(direction);
        const auto axis = a.x <= a.y && a.x <= a.z ? 0 : (a.y <= a.z ? 1 : 2);
        glm::dvec3 basis(0.0);
        basis[axis] = 1;
        return glm::normalize(basis - glm::dot(basis, direction) * direction);
    }

    /// @brief 用指定旋转重组各列. 共线时保存对应的有符号缩放, 零列保留该旋转的轴信息.
    static std::optional<LocalTransform> FitRotation(LocalTransform local, const std::array<glm::dvec3, 3> &columns,
                                                      const glm::dquat &rotation) noexcept
    {
        local.rotation = {rotation.x, rotation.y, rotation.z, rotation.w};
        const auto recomposed = glm::mat3_cast(rotation);
        for (glm::length_t axis = 0; axis < 3; ++axis)
        {
            const auto index = static_cast<std::size_t>(axis);
            if (local.scale[index] == 0)
            {
                continue;
            }
            const double sign = glm::dot(recomposed[axis], columns[index]) < 0 ? -1.0 : 1.0;
            if (glm::length(sign * recomposed[axis] - columns[index]) > TransformTolerance)
            {
                return std::nullopt;
            }
            local.scale[index] *= sign;
        }
        return local;
    }

    /// @brief 从仿射列提取 TRS. 有指定朝向时直接验证重组, 其余情况从非零列恢复正交基.
    static std::optional<LocalTransform> Decompose(const glm::dmat4 &matrix,
                                                   const glm::dquat *requiredRotation = nullptr) noexcept
    {
        if (!Finite(std::span(glm::value_ptr(matrix), 16)) || matrix[0][3] != 0 ||
            matrix[1][3] != 0 || matrix[2][3] != 0 || matrix[3][3] != 1)
        {
            return std::nullopt;
        }
        LocalTransform local;
        std::copy_n(glm::value_ptr(matrix[3]), 3, local.translation.begin());
        std::array<glm::dvec3, 3> columns{};
        std::array<glm::dvec3, 3> basis{};
        std::size_t nonzero = 0;
        std::size_t last = 0;
        std::size_t missing = 0;
        for (glm::length_t index = 0; index < 3; ++index)
        {
            const auto i = static_cast<std::size_t>(index);
            const glm::dvec3 column(matrix[index]);
            const auto length = std::hypot(column.x, column.y, column.z);
            if (!std::isfinite(length))
            {
                return std::nullopt;
            }
            // 先用列长作为缩放幅值. FitRotation 按所选旋转补符号, 列长的舍入会保留在候选里.
            local.scale[i] = length;
            if (length == 0.0)
            {
                missing = i;
                continue;
            }
            // 分量分别除以长度, 亚正规缩放也不必先求可能溢出的倒数.
            columns[i] = {column.x / length, column.y / length, column.z / length};
            basis[i] = columns[i];
            ++nonzero;
            last = i;
        }
        if (requiredRotation)
        {
            return FitRotation(local, columns, *requiredRotation);
        }
        if (nonzero == 0)
        {
            return local;
        }
        if (nonzero == 1)
        {
            basis[(last + 1) % 3] = Perpendicular(basis[last]);
            basis[(last + 2) % 3] = glm::cross(basis[last], basis[(last + 1) % 3]);
        }
        else
        {
            const auto c = nonzero == 3 ? 2 : missing;
            const auto a = (c + 1) % 3;
            const auto b = (c + 2) % 3;
            const auto cross = glm::cross(basis[a], basis[b]);
            if (glm::length(cross) < 1 - TransformTolerance)
            {
                return std::nullopt;
            }
            basis[c] = glm::normalize(cross);
            basis[b] = glm::cross(basis[c], basis[a]);
        }
        const auto rotation = glm::normalize(glm::quat_cast(glm::dmat3(basis[0], basis[1], basis[2])));
        return FitRotation(local, columns, rotation);
    }

    std::optional<LocalTransform> ImportLocal(const Asset::ModelTransform &value) noexcept
    {
        if (value.matrix)
        {
            return Decompose(glm::make_mat4(value.matrix->data()));
        }
        LocalTransform local{{value.translation, value.rotation}, value.scale};
        return ValidLocal(local) ? std::optional(local) : std::nullopt;
    }

    /// @brief 父级逆矩阵按单位列和尺度分开, 可对位置增量或仿射列使用同一解算.
    struct ParentInverse
    {
        // 正向矩阵用于扣除父平移, 也供手柄把局部轴变换到世界空间.
        glm::dmat4 world{1.0};
        glm::dmat3 inverseBasis{1.0};
        glm::dvec3 lengths{1.0};

        // 父级线性部分等于单位列矩阵乘对角尺度. 先解出沿各列的分量, 再分别除以列长.
        // 输入是向量. 换算点时由调用方先减去父级世界原点.
        [[nodiscard]] glm::dvec3 Apply(glm::dvec3 vector) const noexcept
        {
            const auto value = inverseBasis * vector;
            return {value.x / lengths.x, value.y / lengths.y, value.z / lengths.z};
        }
    };

    /// @brief 根使用单位矩阵. 真实父链中已有零轴时, 不可用舍入后看似可逆的矩阵代替.
    static std::optional<ParentInverse> InvertParent(const WorldState *parent) noexcept
    {
        if (!parent)
        {
            return ParentInverse{};
        }
        if (parent->orientation == 0)
        {
            return std::nullopt;
        }
        // 按列分离长度与方向, 避免原尺度直接参与行列式运算.
        ParentInverse inverse;
        inverse.world = glm::make_mat4(parent->worldFromLocal.data());
        glm::dmat3 basis(inverse.world);
        for (glm::length_t i = 0; i < 3; ++i)
        {
            const auto column = basis[i];
            const auto length = std::hypot(column.x, column.y, column.z);
            if (length == 0 || !std::isfinite(length))
            {
                return std::nullopt;
            }
            inverse.lengths[i] = length;
            basis[i] = {column.x / length, column.y / length, column.z / length};
        }
        if (glm::determinant(basis) == 0)
        {
            return std::nullopt;
        }
        // 近乎共线的父轴即使行列式非零, 求逆也可能溢出. 重挂和手柄都需要有限的逆基.
        inverse.inverseBasis = glm::inverse(basis);
        if (!Finite(std::span(glm::value_ptr(inverse.inverseBasis), 9)))
        {
            return std::nullopt;
        }
        return inverse;
    }

    bool CanInvertParent(const WorldState &parent) noexcept
    {
        return InvertParent(&parent).has_value();
    }

    std::optional<LocalTransform> RelativeLocal(const WorldState &world, const WorldState *parent,
                                                bool preservePose) noexcept
    {
        auto local = glm::make_mat4(world.worldFromLocal.data());
        if (parent)
        {
            const auto inverse = InvertParent(parent);
            if (!inverse)
            {
                return std::nullopt;
            }
            // 只有原点要扣除父平移, 三个基列均按向量反解. 保留仿射矩阵的末行.
            local[3] -= inverse->world[3];
            for (glm::length_t i = 0; i < 4; ++i)
            {
                local[i] = {inverse->Apply(glm::dvec3(local[i])), i == 3 ? 1.0 : 0.0};
            }
        }
        // 移回根级时仍须分解. 原父链的旋转和非均匀缩放叠加后, 世界矩阵可能含剪切.
        if (!preservePose)
        {
            return Decompose(local);
        }
        // 先按朝向链求唯一要求的 local 旋转, 再检验它能否重组几何各列, 不让镜像分解改变视线.
        const auto rotation = parent ? glm::normalize(glm::conjugate(Quaternion(parent->pose)) *
                                                       Quaternion(world.pose)) : Quaternion(world.pose);
        return Decompose(local, &rotation);
    }

    /// @brief 在世界增量作用后反解单位局部轴. 原先的零列不约束拟合, 有符号尺度单独保留.
    static glm::dvec3 ApplyToLocalAxis(const ParentInverse &parent, const glm::dmat3 &worldDelta,
                                     glm::dvec3 axis) noexcept
    {
        return parent.Apply(worldDelta * (glm::dmat3(parent.world) * axis));
    }

    /// @brief 核对所得旋转在保留原缩放时, 能否在局部轴容差内重组各非零列.
    static bool MatchesRotation(const glm::dmat4 &axes, const glm::dquat &rotation) noexcept
    {
        const auto basis = glm::mat3_cast(rotation);
        for (glm::length_t i = 0; i < 3; ++i)
        {
            const auto column = glm::dvec3(axes[i]);
            if (column != glm::dvec3(0) && !(glm::length(column - basis[i]) <= TransformTolerance))
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 先用刚体解拟合, 只在没有朝向消费者时允许从几何轴反解旋转.
    static std::optional<glm::dquat> SolveRotation(const LocalTransform &start, const ParentInverse &inverse,
        const WorldState *parent, const glm::dquat &rotation, bool preservePose) noexcept
    {
        // 与 ComputeWorld 使用相同的单位基. 首值可以保留 Scene 允许的模长偏差.
        const auto local = glm::normalize(Quaternion(start));
        const auto parentRotation = parent ? Quaternion(parent->pose) : glm::dquat(1, 0, 0, 0);
        auto preferred = glm::normalize(glm::conjugate(parentRotation) * rotation * parentRotation * local);
        const auto axes = glm::mat3_cast(local);
        const auto worldDelta = glm::mat3_cast(rotation);
        glm::dmat4 transformed(1.0);
        for (glm::length_t i = 0; i < 3; ++i)
        {
            const bool zero = start.scale[static_cast<std::size_t>(i)] == 0;
            const auto column = zero ? glm::dvec3(0) : ApplyToLocalAxis(inverse, worldDelta, axes[i]);
            if (!zero && column == glm::dvec3(0))
            {
                return std::nullopt;
            }
            transformed[i] = {column, 0};
        }
        if (!MatchesRotation(transformed, preferred))
        {
            const auto fitted = preservePose ? std::nullopt : Decompose(transformed);
            if (!fitted || !MatchesRotation(transformed, Quaternion(*fitted)))
            {
                return std::nullopt;
            }
            preferred = Quaternion(*fitted);
        }
        return glm::dot(preferred, local) < 0 ? -preferred : preferred;
    }

    /// @brief 保持轴朝向不变时, 每个变换后的非零列必须仍沿原轴正向缩放.
    static bool SolveScale(LocalTransform &result, const ParentInverse &inverse, const WorldScale &delta) noexcept
    {
        const auto basis = glm::mat3_cast(glm::normalize(Quaternion(Pose{{}, delta.axes})));
        const glm::dmat3 scales(delta.factors[0], 0, 0, 0, delta.factors[1], 0, 0, 0, delta.factors[2]);
        const auto worldDelta = basis * scales * glm::transpose(basis);
        // 只用归一化的朝向拟合尺度, 存储的四元数字段仍由原事务保留.
        const auto local = glm::mat3_cast(glm::normalize(Quaternion(result)));
        for (glm::length_t i = 0; i < 3; ++i)
        {
            auto &scale = result.scale[static_cast<std::size_t>(i)];
            if (scale == 0)
            {
                continue;
            }
            const auto axis = ApplyToLocalAxis(inverse, worldDelta, local[i]);
            const double factor = glm::dot(axis, local[i]);
            if (!(factor > 0) || !std::isfinite(factor) ||
                !(glm::length(glm::dvec3(axis.x / factor, axis.y / factor, axis.z / factor) - local[i]) <=
                    TransformTolerance))
            {
                return false;
            }
            scale *= factor;
            if (scale == 0 || !std::isfinite(scale))
            {
                return false;
            }
        }
        return true;
    }

    // 首值贯穿整个手势. 平移只反解向量, 旋转和缩放分别检验其它字段固定时能否重组各非零列.
    LocalTransformResult SolveLocalDelta(const LocalTransform &start, const WorldState *parent,
        const WorldTransformDelta &delta, bool preservePose) noexcept
    {
        if (!ValidLocal(start))
        {
            return Core::BoundedText("Invalid gizmo start transform");
        }
        const auto inverse = InvertParent(parent);
        if (!inverse)
        {
            return Core::BoundedText("Gizmo parent transform is singular");
        }
        auto result = start;
        if (const auto *move = std::get_if<WorldTranslation>(&delta))
        {
            // 使用增量反解, 避免世界位置很大时先加到原点再减掉父平移.
            const auto local = glm::make_vec3(start.translation.data()) +
                inverse->Apply(glm::make_vec3(move->meters.data()));
            result.translation = {local.x, local.y, local.z};
        }
        else if (const auto *turn = std::get_if<WorldRotation>(&delta))
        {
            const Pose rotation{{}, turn->rotation};
            if (!IsValidPose(rotation))
            {
                return Core::BoundedText("Invalid gizmo rotation delta");
            }
            if (turn->rotation[0] == 0 && turn->rotation[1] == 0 && turn->rotation[2] == 0)
            {
                return start;
            }
            const auto fitted = SolveRotation(start, *inverse, parent, glm::normalize(Quaternion(rotation)),
                                               preservePose);
            if (!fitted)
            {
                return Core::BoundedText("Gizmo rotation requires shear or changes a fixed local field");
            }
            result.rotation = {fitted->x, fitted->y, fitted->z, fitted->w};
        }
        else
        {
            const auto &scale = std::get<WorldScale>(delta);
            if (!IsValidPose(Pose{{}, scale.axes}) || !std::ranges::all_of(scale.factors, [](double factor)
            {
                return factor > 0 && std::isfinite(factor);
            }))
            {
                return Core::BoundedText("Invalid gizmo scale delta");
            }
            if (scale.factors == std::array{1.0, 1.0, 1.0})
            {
                return start;
            }
            if (!SolveScale(result, *inverse, scale))
            {
                return Core::BoundedText("Gizmo scale requires shear or changes a fixed local field");
            }
        }
        if (!ValidLocal(result))
        {
            return Core::BoundedText("Gizmo local transform is not finite");
        }
        return result;
    }

    /// @brief 完整变换局部盒, 保留父子合成产生的 shear 与零缩放.
    static std::optional<Bounds> TransformBounds(const glm::dmat4 &matrix, const Asset::ModelBounds &local) noexcept
    {
        const auto limit = std::numeric_limits<double>::infinity();
        Bounds result{{limit, limit, limit}, {-limit, -limit, -limit}};
        for (unsigned corner = 0; corner < 8; ++corner)
        {
            glm::dvec4 point(0.0, 0.0, 0.0, 1.0);
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                point[static_cast<glm::length_t>(axis)] =
                    (corner & (1U << axis)) ? local.maximum[axis] : local.minimum[axis];
            }
            const auto world = matrix * point;
            if (!Finite(std::span(glm::value_ptr(world), 3)))
            {
                return std::nullopt;
            }
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                const auto value = world[static_cast<glm::length_t>(axis)];
                result.minimum[axis] = std::min(result.minimum[axis], value);
                result.maximum[axis] = std::max(result.maximum[axis], value);
            }
        }
        return result;
    }

    std::optional<WorldState> ComputeWorld(const LocalTransform &local, const WorldState *parent,
                                            const Asset::ModelMesh *mesh)
    {
        auto rotation = glm::normalize(Quaternion(local));
        auto matrix = Compose(local, rotation);
        WorldState result;
        if (parent)
        {
            // 父级缩放影响矩阵和子节点位置, 不进入相机/灯的正交朝向基.
            matrix = glm::make_mat4(parent->worldFromLocal.data()) * matrix;
            rotation = glm::normalize(Quaternion(parent->pose) * rotation);
            result.orientation = parent->orientation;
        }
        if (!Finite(std::span(glm::value_ptr(matrix), 16)))
        {
            return std::nullopt;
        }
        std::copy_n(glm::value_ptr(matrix), 16, result.worldFromLocal.begin());
        std::copy_n(glm::value_ptr(matrix[3]), 3, result.pose.translation.begin());
        result.pose.rotation = RotationComponents(rotation);
        for (const double scale : local.scale)
        {
            result.orientation *= (scale > 0) - (scale < 0);
        }
        if (mesh)
        {
            result.primitives.reserve(mesh->primitives.size());
            for (const auto &primitive : mesh->primitives)
            {
                std::optional<Bounds> world;
                if (primitive.bounds)
                {
                    world = TransformBounds(matrix, *primitive.bounds);
                    if (!world)
                    {
                        return std::nullopt;
                    }
                    if (!result.bounds)
                    {
                        result.bounds = world;
                    }
                    for (std::size_t axis = 0; axis < 3; ++axis)
                    {
                        result.bounds->minimum[axis] = std::min(result.bounds->minimum[axis], world->minimum[axis]);
                        result.bounds->maximum[axis] = std::max(result.bounds->maximum[axis], world->maximum[axis]);
                    }
                }
                result.primitives.emplace_back(world);
            }
        }
        return result;
    }
}
