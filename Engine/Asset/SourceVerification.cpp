#include "SourceVerification.hpp"

/// @file
/// @brief 逐个读取同一固定版本的源. 只保留当前文件的字节, 上界来自已接受的快照.

#include <array>
#include <map>
#include <vector>

#include <Core/ResourceIO.hpp>

#include "GltfResources.hpp"

namespace Physara::Asset
{
    /// @brief 将失败归因到实际参与导入的文件, 返回自持诊断供文档操作组合.
    static SourceVerification Failure(const std::filesystem::path &path, SourceMatch match,
                                      std::string_view description)
    {
        const auto name = path.generic_u8string();
        Core::BoundedText text(std::string_view(reinterpret_cast<const char *>(name.data()), name.size()));
        text.Append(": ");
        text.Append(description);
        return {match, text};
    }

    // 以旧快照长度限制本次读取. 变长即可判为 Changed, 其余读取错误不能证明内容已变.
    static SourceVerification VerifyFile(const Core::ProjectRoot &root, const std::filesystem::path &source,
                                         Core::Sha256Digest fingerprint, std::size_t limit,
                                         std::span<const std::wstring_view> allowed, std::stop_token stop)
    {
        const auto path = Core::ResourcePath::Parse(source, allowed);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&path))
        {
            return Failure(source, SourceMatch::Unavailable, error->description.View());
        }
        const auto read = Core::ReadResourceFile(root, std::get<Core::ResourcePath>(path), limit, stop);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&read))
        {
            if (error->reason == Core::ResourceError::ByteLimit)
            {
                // 此处的上限是固定快照本身的长度. 用户需要核对新版, 不是调整导入额度.
                return Failure(source, SourceMatch::Changed, "Source is larger than the fixed version");
            }
            return Failure(source, SourceMatch::Unavailable, error->description.View());
        }
        if (std::get<Core::ResourceBytes>(read).fingerprint != fingerprint)
        {
            return Failure(source, SourceMatch::Changed, "Source bytes differ from the fixed version");
        }
        return {SourceMatch::Unchanged, {}};
    }

    SourceVerification VerifySource(const Core::ProjectRoot &root, const ModelRecord &model, std::stop_token stop)
    {
        if (model.inputFiles.empty())
        {
            return Failure(model.source, SourceMatch::Unavailable, "Model source evidence is missing");
        }
        // 依次复读主文件和实际依赖, 返回首个不匹配项. 成功也不锁定之后的磁盘内容.
        constexpr std::array<std::wstring_view, 1> Allowed{L"Models"};
        for (const auto &file : model.inputFiles)
        {
            auto status = VerifyFile(root, file.source, file.fingerprint, file.byteCount, Allowed, stop);
            if (status.result != SourceMatch::Unchanged)
            {
                return status;
            }
        }
        return {SourceMatch::Unchanged, {}};
    }

    SourceVerification VerifySource(const Core::ProjectRoot &root, const ImageRecord &image, std::stop_token stop)
    {
        constexpr std::array<std::wstring_view, 2> Allowed{L"Textures", L"Editor"};
        return VerifyFile(root, image.source, image.sourceFingerprint, image.sourceByteCount, Allowed, stop);
    }

    SourceVerification VerifySource(const Core::ProjectRoot &root, const EnvironmentRecord &image,
                                    std::stop_token stop)
    {
        constexpr std::array<std::wstring_view, 1> Allowed{L"Environments"};
        return VerifyFile(root, image.source, image.sourceFingerprint, image.sourceByteCount, Allowed, stop);
    }

    // 先核对文件引用和现有记录的来源, 再匹配当前或旧 v1 摘要. 调用方独立判断磁盘内容的新旧.
    bool MatchesModelReference(const Core::ProjectRoot &root, const ModelRecord &model,
        const std::filesystem::path &reference, const Core::Sha256Digest &version, std::stop_token stop)
    {
        if (reference == model.source)
        {
            return version == model.sourceVersion;
        }
        constexpr std::array<std::wstring_view, 1> Allowed{L"Models"};
        const auto supplied = Core::ResourcePath::Parse(reference, Allowed);
        const auto *parsed = std::get_if<Core::ResourcePath>(&supplied);
        if (!parsed || stop.stop_requested())
        {
            return false;
        }
        const auto resolved = parsed->ResolveFile(root);
        const auto *source = std::get_if<Core::ResourcePath>(&resolved);
        // 旧摘要复算之前, 用当前文件所在目录核对固定记录的拼写.
        if (!source || !source->Name().Matches(model.source))
        {
            return false;
        }
        if (version == model.sourceVersion)
        {
            return true;
        }

        // 旧版以请求拼写的父目录解析 URI, 即使 .. 归并出同一实际文件, 当时的排序键仍可能不同.
        const auto parent = parsed->Relative().parent_path();
        if (parent == model.source.parent_path() || model.inputFiles.empty())
        {
            return false;
        }
        std::map<std::filesystem::path, Core::Sha256Digest> dependencies;
        for (const auto &external : model.externalReferences)
        {
            if (stop.stop_requested())
            {
                return false;
            }
            auto dependency = Core::ResourcePath::Parse(parent / external.relative, Allowed);
            const auto *input = std::get_if<Core::ResourcePath>(&dependency);
            if (!input)
            {
                return false;
            }
            dependencies.try_emplace(input->Relative(), external.fingerprint);
        }
        std::vector<ModelInputFile> files;
        files.reserve(dependencies.size() + 1);
        files.push_back(model.inputFiles.front());
        for (const auto &[path, fingerprint] : dependencies)
        {
            files.push_back({path, fingerprint});
        }
        return Gltf::FingerprintSource(files, model.sourceScene, stop) == version;
    }
}
