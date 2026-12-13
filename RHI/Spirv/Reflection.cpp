#include "Reflection.hpp"

/// @file
/// @brief 先核对模块及声明, 再提取入口使用的资源与阶段接口, 最后分析采样对.
/// SPIRV-Cross 的改写仅作用于临时副本. 后端创建原生对象或重新翻译时仍读原始模块.

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <spirv_cross.hpp>

namespace Physara::RHI::Spirv
{
    /// @brief 将非法模块交还给各后端入口报告, 不在这里持有设备或回调.
    static void RequirePreparation(bool condition, const char *reason)
    {
        if (!condition)
        {
            throw std::runtime_error(reason);
        }
    }

    /// @brief 将当前 profile 的 32 位数值类型转为不依赖 SPIRV-Cross 的标量身份.
    static Numeric Scalar(const spirv_cross::SPIRType &type)
    {
        RequirePreparation(type.width == 32, "Unsupported: shader scalar width");
        switch (type.basetype)
        {
        case spirv_cross::SPIRType::Float:
            return Numeric::Float;
        case spirv_cross::SPIRType::Int:
            return Numeric::Int;
        case spirv_cross::SPIRType::UInt:
            return Numeric::UInt;
        default:
            throw std::runtime_error("Unsupported: shader scalar type");
        }
    }

    /// @brief 将常量块或一条结构化记录的成员按声明顺序追加到签名.
    /// 成员数量界定签名边界. 同样的总长度也可能有不同的标量类别, 成员位置, 数组或矩阵步长.
    static void BlockLayout(const spirv_cross::Compiler &compiler, const spirv_cross::SPIRType &type,
                            std::vector<std::uint32_t> &signature)
    {
        RequirePreparation(type.basetype == spirv_cross::SPIRType::Struct && !type.member_types.empty() &&
                               compiler.get_declared_struct_size(type) <= 1024 * 1024,
                           "Unsupported: shader block shape or size");
        signature.push_back(static_cast<std::uint32_t>(type.member_types.size()));
        for (std::uint32_t index = 0; index < type.member_types.size(); ++index)
        {
            const auto &field = compiler.get_type(type.member_types[index]);
            const auto scalar = Scalar(field);
            RequirePreparation(field.vecsize >= 1 && field.vecsize <= 4 &&
                                   (field.columns == 1 || (scalar == Numeric::Float && field.columns == field.vecsize &&
                                                           field.columns >= 2 && field.columns <= 4)) &&
                                   (field.array.empty() ||
                                    (field.array.size() == 1 && field.array_size_literal[0] && field.array[0] > 0)) &&
                                   !compiler.has_member_decoration(type.self, index, spv::DecorationRowMajor),
                               "Unsupported: shader block field shape");
            signature.insert(signature.end(),
                             {static_cast<std::uint32_t>(scalar), field.vecsize, field.columns,
                              field.array.empty() ? 0u : field.array[0],
                              compiler.type_struct_member_offset(type, index),
                              static_cast<std::uint32_t>(compiler.get_declared_struct_member_size(type, index)),
                              field.array.empty() ? 0u : compiler.type_struct_member_array_stride(type, index),
                              field.columns == 1 ? 0u : compiler.type_struct_member_matrix_stride(type, index)});
        }
    }

    /// @brief 先拒绝模块级扩展, 再检查基线允许的内建变量和资源类别.
    static void CheckProfile(spirv_cross::Compiler &compiler, ShaderType stage)
    {
        for (auto capability : compiler.get_declared_capabilities())
        {
            RequirePreparation(capability == spv::CapabilityShader || capability == spv::CapabilityMatrix ||
                    (stage == ShaderType::Compute && capability == spv::CapabilityStorageImageExtendedFormats),
                               "Unsupported: canonical capability");
        }
        RequirePreparation(compiler.get_declared_extensions().empty() &&
                               compiler.get_specialization_constants().empty(),
                           "Unsupported: shader extension");
        compiler.get_execution_mode_bitset().for_each_bit([stage](std::uint32_t mode) {
            RequirePreparation((stage == ShaderType::Pixel && (mode == spv::ExecutionModeOriginUpperLeft ||
                                                               mode == spv::ExecutionModeDepthReplacing)) ||
                                   (stage == ShaderType::Compute && mode == spv::ExecutionModeLocalSize),
                               "Unsupported: shader execution mode");
        });
        const auto all = compiler.get_shader_resources();
        RequirePreparation(all.subpass_inputs.empty() && (stage == ShaderType::Compute || all.storage_images.empty()) &&
                               all.sampled_images.empty() &&
                               all.atomic_counters.empty() && all.acceleration_structures.empty() &&
                               all.gl_plain_uniforms.empty() && all.push_constant_buffers.size() <= 1 &&
                               all.shader_record_buffers.empty() && all.tensors.empty(),
                           "Unsupported: resource class or push constant count outside the canonical shader profile");
        compiler.update_active_builtins();
        for (const auto &builtins : {all.builtin_inputs, all.builtin_outputs})
        {
            for (const auto &item : builtins)
            {
                if (!compiler.has_active_builtin(item.builtin, compiler.get_type(item.resource.type_id).storage))
                {
                    continue;
                }
                const auto value = item.builtin;
                const bool compute = value == spv::BuiltInNumWorkgroups || value == spv::BuiltInWorkgroupSize ||
                    value == spv::BuiltInWorkgroupId || value == spv::BuiltInLocalInvocationId ||
                    value == spv::BuiltInGlobalInvocationId || value == spv::BuiltInLocalInvocationIndex;
                const bool allowed = stage == ShaderType::Compute ? compute : stage == ShaderType::Vertex
                                         ? value == spv::BuiltInPosition || value == spv::BuiltInPointSize ||
                                               value == spv::BuiltInVertexIndex || value == spv::BuiltInInstanceIndex
                                         : value == spv::BuiltInFragCoord || value == spv::BuiltInPointCoord ||
                                               value == spv::BuiltInFrontFacing || value == spv::BuiltInFragDepth;
                RequirePreparation(allowed, "Unsupported: shader builtin");
            }
        }
    }

    /// @brief 按块或图像的访问修饰推导所需权限. 无单向修饰时保守地要求读写两种权限.
    static StorageAccess ReflectStorageAccess(const spirv_cross::Bitset &flags)
    {
        const bool noRead = flags.get(spv::DecorationNonReadable);
        const bool noWrite = flags.get(spv::DecorationNonWritable);
        RequirePreparation(!(noRead && noWrite), "InvalidArgument: conflicting storage access decorations");
        return noWrite ? StorageAccess::Read : (noRead ? StorageAccess::Write : StorageAccess::ReadWrite);
    }

    /// @brief 仅接受基线二维存储图像的标量与显式格式组合. 数组维度由调用方记录.
    static Format ReflectImageFormat(const spirv_cross::Compiler &compiler, const spirv_cross::SPIRType &type)
    {
        const auto scalar = Scalar(compiler.get_type(type.image.type));
        RequirePreparation(type.image.dim == spv::Dim2D && !type.image.ms && !type.image.depth &&
                               type.image.sampled == 2, "Unsupported: storage image shape");
        if (scalar == Numeric::UInt && type.image.format == spv::ImageFormatR32ui)
        {
            return Format::R32_UINT;
        }
        if (scalar == Numeric::Float)
        {
            switch (type.image.format)
            {
            case spv::ImageFormatR32f: return Format::R32_FLOAT;
            case spv::ImageFormatRgba8: return Format::RGBA8_UNORM;
            case spv::ImageFormatRgba16f: return Format::RGBA16_FLOAT;
            default: break;
            }
        }
        throw std::runtime_error("Unsupported: storage image format");
    }

    /// @brief 反射一项资源的数值布局, 逻辑 binding 不在此展开为 GL 单元.
    static ShaderResource ReflectResource(const spirv_cross::Compiler &compiler, const spirv_cross::Resource &item,
                                          ResourceType kind, ShaderType stage)
    {
        ShaderResource result;
        result.id = item.id;
        result.type = kind;
        const auto &type = compiler.get_type(item.base_type_id);
        // 描述符数组, 图像的数组层和块内的记录数组处于三个不同层次. 这里只排除第一种.
        RequirePreparation(compiler.get_type(item.type_id).array.empty(), "InvalidArgument: block or descriptor array");
        if (kind == ResourceType::PushConstants)
        {
            // 合并阶段时使用 push 专用键. 字段形状和偏移仍走与常量块相同的签名比较.
            RequirePreparation(!compiler.has_decoration(item.id, spv::DecorationDescriptorSet) &&
                                   !compiler.has_decoration(item.id, spv::DecorationBinding),
                               "InvalidArgument: descriptor decoration on push constants");
            result.key = GraphicsPushConstantKey;
        }
        else
        {
            RequirePreparation(compiler.has_decoration(item.id, spv::DecorationDescriptorSet) &&
                                   compiler.has_decoration(item.id, spv::DecorationBinding),
                               "InvalidArgument: missing descriptor set/binding");
            result.key = {compiler.get_decoration(item.id, spv::DecorationDescriptorSet),
                          compiler.get_decoration(item.id, spv::DecorationBinding)};
            RequirePreparation(result.key.set < 4, "Unsupported: logical descriptor set must be in [0, 4)");
        }
        if (kind == ResourceType::ConstantBuffer || kind == ResourceType::PushConstants)
        {
            BlockLayout(compiler, type, result.layout);
            result.extent = static_cast<std::uint32_t>(compiler.get_declared_struct_size(type));
            RequirePreparation(kind != ResourceType::PushConstants || result.extent <= MaxPushConstantSize,
                               "Unsupported: canonical push block exceeds public size limit");
        }
        else if (kind == ResourceType::StructuredBuffer_SRV || kind == ResourceType::StructuredBuffer_UAV)
        {
            result.access = ReflectStorageAccess(compiler.get_buffer_block_flags(item.id));
            RequirePreparation((kind == ResourceType::StructuredBuffer_UAV || result.access == StorageAccess::Read) &&
                                   type.member_types.size() == 1 && compiler.type_struct_member_offset(type, 0) == 0,
                               "Unsupported: storage block access or record array");
            const auto &records = compiler.get_type(type.member_types[0]);
            RequirePreparation(records.array.size() == 1 && records.array_size_literal[0] && records.array[0] > 0,
                               "Unsupported: storage records must have fixed capacity");
            // 块只有从零开始的一组记录. 保留整块长度供绑定时比较, 记录容量和步长另参与跨阶段比较.
            BlockLayout(compiler, records, result.layout);
            const auto extent = compiler.get_declared_struct_size(type);
            RequirePreparation(extent <= 1024 * 1024, "Unsupported: storage block exceeds profile budget");
            result.extent = static_cast<std::uint32_t>(extent);
            result.recordStride = compiler.type_struct_member_array_stride(type, 0);
            result.layout.insert(result.layout.begin(), {records.array[0], result.recordStride});
        }
        else if (kind == ResourceType::Texture_UAV)
        {
            const auto &image = compiler.get_type(item.type_id);
            result.imageFormat = ReflectImageFormat(compiler, image);
            result.dimension = image.image.arrayed ? TextureDimension::Texture2DArray : TextureDimension::Texture2D;
            result.access = ReflectStorageAccess(compiler.get_decoration_bitset(item.id));
        }
        else if (kind == ResourceType::Texture_SRV)
        {
            const auto &image = compiler.get_type(item.type_id);
            const bool cube = image.image.dim == spv::DimCube && !image.image.arrayed;
            const bool plane = image.image.dim == spv::Dim2D && (!image.image.arrayed || stage != ShaderType::Compute);
            result.sampledScalar = Scalar(compiler.get_type(image.image.type));
            const bool unsignedPlane = result.sampledScalar == Numeric::UInt && stage == ShaderType::Pixel &&
                plane && !image.image.arrayed;
            RequirePreparation((cube || plane) && !image.image.ms &&
                                   !image.image.depth && image.image.sampled == 1 &&
                                   (result.sampledScalar == Numeric::Float || unsignedPlane),
                               "Unsupported: sampled texture shape or numeric type");
            result.dimension = TextureDimension::Texture2D;
            if (image.image.arrayed)
            {
                result.dimension = TextureDimension::Texture2DArray;
            }
            else if (cube)
            {
                result.dimension = TextureDimension::TextureCube;
            }
        }
        return result;
    }

    /// @brief 按 std430 估算非显式 Workgroup 存储. bytes 不含下一个成员的前置填充.
    /// alignment 是本类型的起点对齐, 也用于将元素占用向上取整为数组步长. 两者都以字节计.
    struct SharedLayout
    {
        std::uint64_t bytes{};
        std::uint32_t alignment = 4;

        /// @brief 累加成员或填充的字节数. 溢出时中止反射, 由模块工厂报告失败.
        void Append(std::uint64_t size)
        {
            RequirePreparation(size <= UINT64_MAX - bytes, "Workgroup byte size overflow");
            bytes += size;
        }

        /// @brief 补齐到下一个合法起点. 当前标量和向量只会产生 4, 8, 16 字节的对齐要求.
        void Align(std::uint32_t boundary)
        {
            Append((boundary - bytes % boundary) % boundary);
        }

        /// @brief 按对齐后的步长展开定长数组或矩阵列. 单个 vec3 占 12 字节, 数组步长为 16.
        void Repeat(std::uint32_t count)
        {
            Align(alignment);
            RequirePreparation(count && bytes <= UINT64_MAX / count, "Workgroup array size overflow");
            bytes *= count;
        }
    };

    /// @brief 基础 profile 的 32 位标量, 向量, 列主序矩阵及定长数组. 共享布尔按 32 位计.
    static SharedLayout SharedType(const spirv_cross::Compiler &compiler, const spirv_cross::SPIRType &type,
                                   bool member = false)
    {
        using Type = spirv_cross::SPIRType;
        SharedLayout layout;
        if (type.basetype == Type::Struct)
        {
            // 与现有记录合同一样, 结构体内只接受数值字段. 显式块和嵌套记录不猜测偏移.
            RequirePreparation(!member && !type.member_types.empty() &&
                                   !compiler.has_decoration(type.self, spv::DecorationBlock),
                               "Unsupported: Workgroup record layout");
            for (auto id : type.member_types)
            {
                const auto field = SharedType(compiler, compiler.get_type(id), true);
                layout.alignment = (std::max)(layout.alignment, field.alignment);
                // 先对齐本成员的起点. vec3 后的标量能放在同一组 16 字节中, 不能逐字段补齐尾部.
                layout.Align(field.alignment);
                layout.Append(field.bytes);
            }
            layout.Align(layout.alignment);
        }
        else
        {
            const bool numeric = type.basetype == Type::UInt || type.basetype == Type::Int ||
                                 type.basetype == Type::Float;
            RequirePreparation(((numeric && type.width == 32) || type.basetype == Type::Boolean) &&
                                   type.vecsize >= 1 && type.vecsize <= 4 && type.columns >= 1 && type.columns <= 4,
                               "Unsupported: Workgroup scalar or vector shape");
            layout.bytes = 4u * type.vecsize;
            layout.alignment = type.vecsize == 3 ? 16u : 4u * type.vecsize;
            if (type.columns > 1)
            {
                layout.Repeat(type.columns);
            }
        }
        for (std::size_t i = 0; i < type.array.size(); ++i)
        {
            RequirePreparation(type.array_size_literal[i] && type.array[i], "Unsupported: Workgroup array length");
            layout.Repeat(type.array[i]);
        }
        return layout;
    }

    /// @brief SPIR-V 1.3 的 Workgroup 变量按整个模块计量, 不能从入口 IO 或活动描述符推断.
    static std::uint64_t SharedBytes(const spirv_cross::Compiler &compiler)
    {
        std::vector<SharedLayout> variables;
        std::uint32_t alignment = 4;
        compiler.get_ir().for_each_typed_id<spirv_cross::SPIRVariable>(
            [&](std::uint32_t, const spirv_cross::SPIRVariable &variable) {
                if (variable.storage == spv::StorageClassWorkgroup)
                {
                    const auto &type = compiler.get_type(variable.basetype);
                    const auto layout = SharedType(compiler, type);
                    variables.push_back(layout);
                    alignment = (std::max)(alignment, layout.alignment);
                }
            });
        // 驱动可重排变量. slots 为每项保留最大对齐的整倍数, 因而任意排列都能放下.
        // padded 利用所有起点和长度均为 4 的倍数, 每次最多补 alignment - 4 字节.
        // 两者各自覆盖任意排列, 取较小上界仍可能高于驱动实际用量.
        SharedLayout slots;
        SharedLayout padded;
        for (const auto &layout : variables)
        {
            slots.Append(layout.bytes);
            slots.Align(alignment);
            padded.Append(layout.bytes);
            padded.Append(layout.alignment - 4);
        }
        return (std::min)(slots.bytes, padded.bytes);
    }

    /// @brief 提取所选 IO 的 location/类型/插值, 不保留指向编译器临时结构的借用.
    static std::vector<ShaderIo> ReflectIo(const spirv_cross::Compiler &compiler,
                                           const spirv_cross::SmallVector<spirv_cross::Resource> &items,
                                           bool interStage)
    {
        std::vector<ShaderIo> result;
        for (const auto &item : items)
        {
            const auto &type = compiler.get_type(item.type_id);
            RequirePreparation(type.columns == 1 && type.array.empty() && type.vecsize >= 1 && type.vecsize <= 4 &&
                                   compiler.has_decoration(item.id, spv::DecorationLocation) &&
                                   !compiler.has_decoration(item.id, spv::DecorationComponent) &&
                                   !compiler.has_decoration(item.id, spv::DecorationIndex) &&
                                   !compiler.has_decoration(item.id, spv::DecorationCentroid) &&
                                   !compiler.has_decoration(item.id, spv::DecorationSample),
                               "Unsupported: shader IO shape/decoration");
            const auto interpolation = (compiler.has_decoration(item.id, spv::DecorationFlat) ? 1u : 0u) |
                                       (compiler.has_decoration(item.id, spv::DecorationNoPerspective) ? 2u : 0u);
            const auto scalar = Scalar(type);
            RequirePreparation(interpolation != 3 && (interStage || interpolation == 0) &&
                                   (!interStage || scalar == Numeric::Float || interpolation == 1),
                               "InvalidArgument: IO interpolation");
            result.push_back(
                {compiler.get_decoration(item.id, spv::DecorationLocation), scalar, type.vecsize, interpolation});
        }
        std::ranges::sort(result, {}, &ShaderIo::location);
        RequirePreparation(std::adjacent_find(result.begin(), result.end(),
                                              [](auto &a, auto &b) { return a.location == b.location; }) ==
                               result.end(),
                           "InvalidArgument: duplicate IO location");
        return result;
    }

    Reflection::Reflection(const ShaderDesc &desc, std::vector<std::uint32_t> words, GraphicsAPI api)
        : m_Words(std::move(words))
    {
        RequirePreparation(m_Words[0] == 0x07230203 && m_Words[1] == 0x00010300 && m_Words[4] == 0,
                           "InvalidArgument: canonical SPIR-V 1.3 header");
        spirv_cross::Compiler compiler(m_Words);
        const auto entries = compiler.get_entry_points_and_stages();
        const auto model =
            desc.shaderType == ShaderType::Vertex ? spv::ExecutionModelVertex :
            (desc.shaderType == ShaderType::Pixel ? spv::ExecutionModelFragment : spv::ExecutionModelGLCompute);
        RequirePreparation(entries.size() == 1 && entries[0].name == desc.entryName &&
                               entries[0].execution_model == model,
                           "InvalidArgument: shader entry/stage mismatch");
        compiler.set_entry_point(desc.entryName, model);
        CheckProfile(compiler, desc.shaderType);
        for (const auto capability : compiler.get_declared_capabilities())
        {
            m_ExtendedStorageFormats |= capability == spv::CapabilityStorageImageExtendedFormats;
        }
        // 保存模块声明和活动内建量的事实. 原生功能开关由消费阶段决定.
        m_WritesPointSize = compiler.has_active_builtin(spv::BuiltInPointSize, spv::StorageClassOutput);
        // 先取活动变量快照, 再遍历全部资源声明. 未使用的声明也须满足 profile,
        // 但不向管线索取实参. 布局自身占用的设备额度由后端单独核对.
        const auto activeVariables = compiler.get_active_interface_variables();
        const auto active = compiler.get_shader_resources(activeVariables);
        const auto all = compiler.get_shader_resources();
        const auto append = [&](const auto &items, ResourceType kind) {
            for (const auto &item : items)
            {
                auto resource = ReflectResource(compiler, item, kind, desc.shaderType);
                if (activeVariables.contains(item.id))
                {
                    m_Resources.push_back(std::move(resource));
                }
            }
        };
        append(all.uniform_buffers, ResourceType::ConstantBuffer);
        append(all.push_constant_buffers, ResourceType::PushConstants);
        if (desc.shaderType == ShaderType::Compute)
        {
            RequirePreparation(compiler.get_execution_mode_bitset().get(spv::ExecutionModeLocalSize) &&
                                   all.stage_inputs.empty() && all.stage_outputs.empty(),
                               "Unsupported: compute local size or user stage IO");
            if (api == GraphicsAPI::VULKAN)
            {
                m_WorkgroupBytes = SharedBytes(compiler);
            }
            for (std::uint32_t axis = 0; axis < m_LocalSize.size(); ++axis)
            {
                m_LocalSize[axis] = compiler.get_execution_mode_argument(spv::ExecutionModeLocalSize, axis);
                RequirePreparation(m_LocalSize[axis] != 0, "InvalidArgument: zero compute local size");
            }
        }
        // 先验证全部 SSBO 的声明形状, 再把入口实际使用的资源交给 Pipeline 解析逻辑槽.
        for (const auto &item : all.storage_buffers)
        {
            const auto access = ReflectStorageAccess(compiler.get_buffer_block_flags(item.id));
            const auto kind = desc.shaderType == ShaderType::Compute && access != StorageAccess::Read ?
                ResourceType::StructuredBuffer_UAV : ResourceType::StructuredBuffer_SRV;
            auto resource = ReflectResource(compiler, item, kind, desc.shaderType);
            if (activeVariables.contains(item.id))
            {
                m_Resources.push_back(std::move(resource));
            }
        }
        append(all.storage_images, ResourceType::Texture_UAV);
        append(all.separate_images, ResourceType::Texture_SRV);
        append(all.separate_samplers, ResourceType::Sampler);
        // 类型不同也不能复用相同的原生位置. 此处只去除定位歧义, 逻辑槽映射由后端解释.
        std::ranges::sort(m_Resources, {}, &ShaderResource::key);
        RequirePreparation(std::adjacent_find(m_Resources.begin(), m_Resources.end(),
                                              [](const auto &a, const auto &b) { return a.key == b.key; }) ==
                               m_Resources.end(),
                           "InvalidArgument: duplicate descriptor binding");
        // 顶点输入/片元输出只表达数值 location, 插值限定属于 VS 输出到 FS 输入这一条边.
        // Vulkan 静态顶点属性和跨阶段匹配都以 OpEntryPoint 声明为准. GL 只取活动接口.
        const bool vertex = desc.shaderType == ShaderType::Vertex;
        const bool fragment = desc.shaderType == ShaderType::Pixel;
        const auto &interfaceResources = api == GraphicsAPI::VULKAN ? all : active;
        m_Inputs = ReflectIo(compiler, interfaceResources.stage_inputs, fragment);
        m_Outputs = ReflectIo(compiler, interfaceResources.stage_outputs, vertex);
        if (api == GraphicsAPI::VULKAN && fragment && !m_Outputs.empty())
        {
            // 先从完整的有序声明中保存最高位置, 再筛选参与附件匹配和写入预算的活动输出.
            m_MaxFragmentOutputLocation = m_Outputs.back().location;
            // 两次查询使用同一入口, 活动输出是声明的子集. 数量相等时可直接保留上面的反射结果.
            if (active.stage_outputs.size() != m_Outputs.size())
            {
                m_Outputs = ReflectIo(compiler, active.stage_outputs, false);
            }
        }
        // dummy 分析会改变活动集合, 故资源和 IO 先保存, pair 的对象身份仍来自原始 IR.
        const auto dummy = compiler.build_dummy_sampler_for_combined_images();
        compiler.build_combined_image_samplers();
        const auto key = [&](std::uint32_t id) -> ShaderBindingKey {
            return {compiler.get_decoration(id, spv::DecorationDescriptorSet),
                    compiler.get_decoration(id, spv::DecorationBinding)};
        };
        for (const auto &pair : compiler.get_combined_image_samplers())
        {
            // 原始 SPIR-V 可直接进入 RHI. uint 只允许不依赖逻辑采样器的 texelFetch.
            const auto &image = compiler.get_type_from_variable(pair.image_id);
            RequirePreparation(pair.sampler_id == dummy ||
                                   compiler.get_type(image.image.type).basetype != spirv_cross::SPIRType::UInt,
                               "Unsupported: unsigned textures require samplerless texelFetch");
            m_Pairs.push_back({key(pair.image_id), pair.sampler_id == dummy ? ShaderBindingKey{} : key(pair.sampler_id),
                               pair.sampler_id == dummy});
        }
        std::ranges::sort(m_Pairs);
        m_Pairs.erase(std::unique(m_Pairs.begin(), m_Pairs.end()), m_Pairs.end());
    }
}
