#include "Interface.hpp"

/// @file
/// @brief 从同一份已校验的声明推导 CPU 数据, RHI 绑定和分阶段 GLSL.
/// 展开 IO 变体后确定 ABI. 各阶段可只使用其中一部分, 实际活动接口由编译后的 SPIR-V 反射确认.
/// 生成物逐份替换, 最后发布的清单用于检查调用方读到的文件是否属于同一代.

#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>

#include "ShaderSchema.hpp"

namespace Physara::Shader
{
    /// @brief 只为非零间隙生成字节占位, index 保证同一作用域内的字段名唯一.
    static void EmitPadding(std::ostringstream &output, std::uint32_t size, std::uint32_t &index,
                            std::string_view indent)
    {
        if (size != 0)
        {
            output << indent << "std::array<std::byte, " << size << "> physaraPadding" << index++ << "{};\n";
        }
    }

    /// @brief 生成带步长的矩阵列和数组元素类型, 返回字段声明可直接使用的 CPU 类型名.
    /// 矩阵数组先补齐每列, 再以完整矩阵为一个数组元素计算尾部间隙.
    static std::string EmitFieldType(std::ostringstream &output, const FieldLayout &field)
    {
        const auto data = ParseDataType(field.type);
        std::string name = field.name;
        name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
        auto type = data.components == 1
                        ? data.cppScalar
                        : "std::array<" + data.cppScalar + ", " + std::to_string(data.components) + ">";
        std::uint32_t elementBytes = data.components * 4;
        if (data.columns > 1)
        {
            // 列与数组元素以明确 padding 保持 stride, 外层 block 的 alignas 保证实际地址对齐.
            const auto column = name + "Column";
            output << "        struct " << column << "\n        {\n            " << type << " value{};\n";
            std::uint32_t padding = 0;
            EmitPadding(output, field.matrixStrideBytes - elementBytes, padding, "            ");
            output << "        };\n        static_assert(sizeof(" << column << ") == " << field.matrixStrideBytes
                   << ");\n";
            type = "std::array<" + column + ", " + std::to_string(data.columns) + ">";
            elementBytes = field.matrixStrideBytes * data.columns;
        }
        if (field.arrayStrideBytes != 0)
        {
            const auto element = name + "Element";
            output << "        struct " << element << "\n        {\n            " << type << " value{};\n";
            std::uint32_t padding = 0;
            EmitPadding(output, field.arrayStrideBytes - elementBytes, padding, "            ");
            output << "        };\n        static_assert(sizeof(" << element << ") == " << field.arrayStrideBytes
                   << ");\n";
            type = "std::array<" + element + ", " + std::to_string(field.arrayCount) + ">";
        }
        return type;
    }

    /// @brief 生成共享常量, 数据块和定长记录表. 用编译期断言将 CPU 布局与计算出的 ABI 逐项核对.
    static std::string GenerateDataHeader(const InterfaceSchema &schema)
    {
        std::ostringstream output;
        output << "#pragma once\n\n// 自动生成的 CPU Shader 数据合同. 修改权威 schema 后重新生成.\n\n"
                  "#include <array>\n#include <cstddef>\n#include <cstdint>\n#include <limits>\n"
                  "#include <string_view>\n#include <type_traits>\n\n"
                  "namespace Physara::Shader::Generated::"
               << schema.name
               << "\n{\n"
                  "    inline constexpr std::string_view AbiHash = \""
               << schema.abiHash
               << "\";\n"
                  "    static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559);\n";
        for (const auto &[name, value] : schema.uintConstants)
        {
            output << "    inline constexpr std::uint32_t " << name << " = " << value << "u;\n";
        }
        for (const auto &block : schema.blocks)
        {
            output << "\n    // " << block.layout << ": 实际字段 extent 与分配尾 padding 分别表达.\n"
                   << "    struct alignas(" << block.alignmentBytes << ") " << block.name << "\n    {\n";
            std::vector<std::string> types;
            for (const auto &field : block.fields)
            {
                types.push_back(EmitFieldType(output, field));
            }
            // 字段占用到 extent 末端. 下一字段可紧随其后, 只有块末尾才按整个块的分配大小补齐.
            std::uint32_t cursor = 0;
            std::uint32_t padding = 0;
            for (std::size_t index = 0; index < block.fields.size(); ++index)
            {
                const auto &field = block.fields[index];
                EmitPadding(output, field.offsetBytes - cursor, padding, "        ");
                output << "        " << types[index] << " " << field.name << "{};\n";
                cursor = field.offsetBytes + field.extentBytes;
            }
            EmitPadding(output, block.sizeBytes - cursor, padding, "        ");
            output << "    };\n    static_assert(std::is_standard_layout_v<" << block.name << "> &&\n"
                   << "                  std::is_trivially_copyable_v<" << block.name << ">);\n"
                   << "    static_assert(sizeof(" << block.name << ") == " << block.sizeBytes << ");\n"
                   << "    static_assert(alignof(" << block.name << ") == " << block.alignmentBytes << ");\n";
            for (const auto &field : block.fields)
            {
                output << "    static_assert(offsetof(" << block.name << ", " << field.name
                       << ") == " << field.offsetBytes << ");\n"
                       << "    static_assert(sizeof(" << block.name << "::" << field.name
                       << ") == " << field.extentBytes << ");\n";
            }
        }
        for (const auto &binding : schema.bindings)
        {
            if (IsStructured(binding.resource.kind))
            {
                auto name = binding.resource.name;
                name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
                output << "\n    inline constexpr std::size_t " << name << "Capacity = " << binding.resource.capacity
                       << ";\n    using " << name << "Data = std::array<" << binding.resource.buffer.name << ", "
                       << name << "Capacity>;\n";
            }
        }
        output << "}\n";
        return output.str();
    }

    /// @brief 映射到 RHI 布局项. 普通结构化缓冲用 SRV, 存储缓冲和存储图像用 UAV.
    static std::string_view RhiKind(ResourceKind kind) noexcept
    {
        switch (kind)
        {
        case ResourceKind::ConstantBuffer:
            return "ConstantBuffer";
        case ResourceKind::StructuredBuffer:
            return "StructuredBuffer_SRV";
        case ResourceKind::StructuredUav:
            return "StructuredBuffer_UAV";
        case ResourceKind::Image2D:
        case ResourceKind::Image2DArray:
            return "Texture_UAV";
        case ResourceKind::Texture2DUInt:
        case ResourceKind::Texture2D:
        case ResourceKind::TextureCube:
        case ResourceKind::Texture2DArray:
            return "Texture_SRV";
        case ResourceKind::Sampler:
            return "Sampler";
        }
        return "invalid";
    }

    /// @brief 每个已声明的集合生成一份布局. 数组下标是紧凑序号, 原 set 号保留在描述中.
    static std::string GenerateBindingHeader(const InterfaceSchema &schema)
    {
        // RHI 的 visibility 属于整个集合. 此处取并集, 每项各自的可见阶段仍由 schema 和分阶段 GLSL 表达.
        std::map<std::uint32_t, std::uint32_t> sets;
        for (const auto &binding : schema.bindings)
        {
            sets[binding.resource.set] |= binding.stageMask;
        }
        std::ostringstream output;
        output << "#pragma once\n\n// 自动生成的逻辑集合描述. visibility 为集合内实际声明可见性的并集.\n\n"
                  "#include \"Data.hpp\"\n\n#include <array>\n\n#include <RHI.hpp>\n\n"
                  "namespace Physara::Shader::Generated::"
               << schema.name << "\n{\n"
               << "    inline std::array<::Physara::RHI::BindingLayoutDesc, " << sets.size()
               << "> MakeBindingLayouts()\n"
                  "    {\n        std::array<::Physara::RHI::BindingLayoutDesc, "
               << sets.size() << "> result{};\n";
        std::size_t index = 0;
        for (const auto &[set, visibility] : sets)
        {
            output << "        result[" << index << "].SetRegisterSpaceAndDescriptorSet(" << set << ");\n"
                   << "        result[" << index << "].SetVisibility(";
            if (visibility == 1)
            {
                output << "::Physara::RHI::ShaderType::Vertex";
            }
            else if (visibility == 4)
            {
                output << "::Physara::RHI::ShaderType::Compute";
            }
            else if (visibility == 2)
            {
                output << "::Physara::RHI::ShaderType::Pixel";
            }
            else
            {
                output << "::Physara::RHI::ShaderType::Vertex | ::Physara::RHI::ShaderType::Pixel";
            }
            output << ");\n";
            // RHI 接收分类内的逻辑槽号. 这里若传入 GLSL 中带类别偏移的 binding, 后端会重复加偏移.
            for (const auto &binding : schema.bindings)
            {
                if (binding.resource.set == set)
                {
                    output << "        result[" << index
                           << "].AddItem(::Physara::RHI::BindingLayoutItem::" << RhiKind(binding.resource.kind) << "("
                           << binding.resource.slot << "));\n";
                }
            }
            ++index;
        }
        output << "        return result;\n    }\n}\n";
        return output.str();
    }

    /// @brief 按声明顺序写出 GLSL 成员. 非零步长区分只有一个元素的数组和普通字段.
    static void EmitGlslFields(std::ostringstream &output, const BufferLayout &block)
    {
        for (const auto &field : block.fields)
        {
            output << "    " << ParseDataType(field.type).glsl << " " << field.name;
            if (field.arrayStrideBytes != 0)
            {
                output << "[" << field.arrayCount << "]";
            }
            output << ";\n";
        }
    }

    /// @brief 生成与声明权限一致的 GLSL 限定词. 双向存储保留 GLSL 默认的读写资格.
    static std::string_view GlslAccess(StorageAccess access) noexcept
    {
        switch (access)
        {
        case StorageAccess::Read: return "readonly ";
        case StorageAccess::Write: return "writeonly ";
        case StorageAccess::ReadWrite: return "";
        }
        return "";
    }

    /// @brief 按阶段输出工作组尺寸, 记录类型, 可见资源和 IO. 插值限定仅用于 VS 输出和 FS 输入.
    /// @note 共用网格声明的全屏入口可在包含片元接口时定义 PHYSARA_FRAGMENT_NO_VARYINGS.
    /// 该开关只省略用户片元输入, 不改变资源可见性, 片元输出或声明的 ABI.
    static std::string GenerateGlsl(const InterfaceSchema &schema, Stage stage)
    {
        std::ostringstream output;
        output << "// 自动生成的 canonical Vulkan GLSL 接口, 算法由薄入口与共享函数实现.\n";
        for (const auto &[name, value] : schema.uintConstants)
        {
            output << "const uint " << name << " = " << value << "u;\n";
        }
        if (stage == Stage::Compute)
        {
            output << "layout(local_size_x = " << schema.localSize[0] << ", local_size_y = " << schema.localSize[1]
                   << ", local_size_z = " << schema.localSize[2] << ") in;\n";
        }
        for (const auto &block : schema.blocks)
        {
            if (block.layout == "std430")
            {
                output << "struct " << block.name << "\n{\n";
                EmitGlslFields(output, block);
                output << "};\n";
            }
        }
        for (const auto &binding : schema.bindings)
        {
            if ((binding.stageMask & (1u << static_cast<std::uint32_t>(stage))) == 0)
            {
                continue;
            }
            const auto &resource = binding.resource;
            output << "layout(set = " << resource.set << ", binding = " << resource.binding;
            if (resource.kind == ResourceKind::Texture2D || resource.kind == ResourceKind::TextureCube ||
                resource.kind == ResourceKind::Texture2DArray || resource.kind == ResourceKind::Texture2DUInt ||
                resource.kind == ResourceKind::Sampler)
            {
                const char *type = "texture2D";
                switch (resource.kind)
                {
                case ResourceKind::Sampler: type = "sampler"; break;
                case ResourceKind::Texture2DUInt: type = "utexture2D"; break;
                case ResourceKind::TextureCube: type = "textureCube"; break;
                case ResourceKind::Texture2DArray: type = "texture2DArray"; break;
                default: break;
                }
                output << ") uniform " << type << " " << resource.name << ";\n";
                continue;
            }
            if (IsStorageImage(resource.kind))
            {
                output << ", " << resource.imageFormat << ") " << GlslAccess(resource.access) << "uniform "
                       << (resource.imageFormat == "r32ui" ? "u" : "")
                       << (resource.kind == ResourceKind::Image2DArray ? "image2DArray " : "image2D ")
                       << resource.name << ";\n";
                continue;
            }
            auto blockName = resource.name;
            blockName.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(blockName.front())));
            output << ", " << resource.buffer.layout << ") ";
            if (IsStructured(resource.kind))
            {
                output << GlslAccess(resource.access) << "buffer " << blockName << "Block\n{\n    " << resource.buffer.name << " records["
                       << resource.capacity << "];\n";
            }
            else
            {
                output << "uniform " << blockName << "Block\n{\n";
                EmitGlslFields(output, resource.buffer);
            }
            output << "} " << resource.name << ";\n";
        }
        for (const auto &io : schema.io)
        {
            if (io.stage != stage)
            {
                continue;
            }
            // Vulkan 按 SPIR-V 入口匹配插值量, 函数体未读取的输入也需要顶点输出.
            // 逐条保护输入, 避免同时屏蔽声明中穿插的片元输出.
            const bool fragmentInput = stage == Stage::Fragment && io.input;
            if (fragmentInput)
            {
                output << "#ifndef PHYSARA_FRAGMENT_NO_VARYINGS\n";
            }
            output << "layout(location = " << io.value.location << ") ";
            if ((stage == Stage::Vertex && !io.input) || fragmentInput)
            {
                output << io.value.interpolation << " ";
            }
            output << (io.input ? "in " : "out ") << ParseDataType(io.value.type).glsl << " " << io.value.name << ";\n";
            if (fragmentInput)
            {
                output << "#endif\n";
            }
        }
        return output.str();
    }

    /// @brief 先验证基础声明, 再展开并验证所选图形 IO 变体.
    static InterfaceSchema ResolveInterface(Json document, std::string_view variant)
    {
        Json variants;
        if (const auto declaration = document.find("ioVariants"); declaration != document.end())
        {
            if (!declaration->is_object())
            {
                throw BuildError(ErrorCode::InvalidInput, "Shader interface ioVariants must be an object.");
            }
            variants = std::move(*declaration);
            document.erase(declaration);
        }

        // 先校验原名称和原片元出口, 避免变体替换掩盖基础声明的错误.
        auto base = ParseInterfaceSchema(document);
        if (variant.empty())
        {
            return base;
        }
        if (variants.is_null())
        {
            throw BuildError(ErrorCode::InvalidInput, "Shader interface is missing ioVariants for the requested variant.");
        }
        const auto &extra = variants.at(variant);
        if (!extra.is_array() || base.localSize[0] != 0)
        {
            throw BuildError(ErrorCode::InvalidInput, "Shader interface IO variants require graphics IO arrays.");
        }
        // 只移除原片元出口. 追加的 IO 仍需与保留的顶点和片元声明一起通过名称及位置校验.
        auto &originalIo = document.at("io");
        auto io = Json::array();
        for (auto &entry : originalIo)
        {
            if (entry.at("stage") != "fragment" || entry.at("direction") != "out")
            {
                io.push_back(std::move(entry));
            }
        }
        for (const auto &entry : extra)
        {
            io.push_back(entry);
        }
        originalIo = std::move(io);
        document["name"] = variant;
        return ParseInterfaceSchema(document);
    }

    Result<GeneratedInterface> GenerateInterface(const InterfaceRequest &request) noexcept
    {
        return GuardBuild<GeneratedInterface>(
            [&]
            {
                const auto source = ReadText(CanonicalInputPath(request.schemaPath), MaxDeclarationBytes);
                const auto schema = ResolveInterface(ParseJson(source, PathText(request.schemaPath)), request.ioVariant);
                Json bindings = Json::array();
                for (const auto &binding : schema.bindings)
                {
                    bindings.push_back({{"resource", binding.resource}, {"stages", binding.stageMask}});
                }
                const Json expected{{"schema", schema.canonical},
                                    {"abiHash", schema.abiHash},
                                    {"blocks", schema.blocks},
                                    {"bindings", bindings}};
                std::map<std::string, std::string> artifacts{
                    {"Data.hpp", GenerateDataHeader(schema)},
                    {"Bindings.hpp", GenerateBindingHeader(schema)},
                    {"Vertex.glsl", GenerateGlsl(schema, Stage::Vertex)},
                    {"Fragment.glsl", GenerateGlsl(schema, Stage::Fragment)},
                    {"Expected.json", expected.dump(2) + "\n"}};
                if (schema.localSize[0] != 0)
                {
                    artifacts.emplace("Compute.glsl", GenerateGlsl(schema, Stage::Compute));
                }
                Json hashes = Json::object();
                GeneratedInterface result{schema.name, schema.abiHash, {}};
                // 每份内容先完成计算. 文件逐一替换后最后发布 manifest, 旧 manifest 的摘要会拒绝混合代.
                for (const auto &[name, content] : artifacts)
                {
                    hashes[name] = HashText(content);
                    const auto path = request.outputDirectory / name;
                    (void)WriteTextAtomically(path, content);
                    result.outputs.push_back(path);
                }
                // 原文件摘要追踪声明输入, ABI 摘要追踪选定变体的语义. 两者都不能替代每份产物的字节摘要.
                const Json manifest{{"version", 1},
                                    {"name", schema.name},
                                    {"abiHash", schema.abiHash},
                                    {"schemaHash", HashText(source)},
                                    {"artifacts", hashes}};
                const auto manifestPath = request.outputDirectory / "Manifest.json";
                (void)WriteTextAtomically(manifestPath, manifest.dump(2) + "\n");
                result.outputs.push_back(manifestPath);
                return result;
            });
    }
}
