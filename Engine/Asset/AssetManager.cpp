#include "AssetManager.hpp"

/// @file
/// @brief 调度普通图像, HDR 环境和模型导入. worker 交回候选, owner 核对票据后发布.
/// 只读预览复用分类, 受控读取和解码, 直接把结果交还调用者.

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cwctype>
#include <iterator>
#include <limits>
#include <new>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include <Core/Jobs.hpp>
#include <Core/ResourceIO.hpp>

#include "ImageDecode.hpp"
#include "EnvironmentDecode.hpp"
#include "GltfDocument.hpp"
#include "GltfImport.hpp"

namespace Physara::Asset
{
    /// @brief 来源在有效 AssetId 的寿命内固定. 源代表示 owner 已知的失效顺序.
    struct ImportTicket
    {
        AssetRequest request;
        std::uint64_t sourceGeneration;
        ContentRevision baseRevision;
        bool isModel;
    };

    /// @brief worker 独占的请求快照. 不借用 AssetEntry, previousFingerprint 用于免解码确认旧内容.
    struct ImportJob
    {
        ImportTicket ticket;
        Core::ProjectRoot root;
        Core::ResourcePath source;
        std::optional<Core::Sha256Digest> previousFingerprint;
        std::optional<ModelImportOptions> model;
        std::shared_ptr<PixelBudget> pixels;
        std::shared_ptr<ByteBudget> geometry;
        ImportLimits limits;
    };

    /// @brief 已完成解码但尚未发布的拥有型候选, 其像素已占用共享预算.
    struct ImageCandidate
    {
        Core::Sha256Digest fingerprint;
        Rgba8Image image;
        std::size_t sourceByteCount; ///< 与 fingerprint 来自同一次受控读快照.
    };

    /// @brief 输入指纹与准入时的已发布版本相同, 直接复用该版本.
    struct SameContent
    {
    };

    /// @brief worker 在阶段边界观察到取消, owner 不得据此推进内容版本.
    struct CancelledImport
    {
    };

    /// @brief 与输入同票据的完成包, 可在 worker 退出后独立等待 owner 裁决.
    struct ImportCompletion
    {
        ImportTicket ticket;
        std::variant<ImageCandidate, std::shared_ptr<ModelRecord>, std::shared_ptr<EnvironmentRecord>,
                     SameContent, CancelledImport, AssetFailure> result;
        std::filesystem::path source{}; ///< 图像和环境实际读取的文件拼写, 独立于解码结果.
        std::vector<std::uint8_t> lookup{}; ///< 与 source 来自同一次受控读取的目录规则.
    };

    using ImportJobs = Core::JobQueue<ImportJob, ImportCompletion>;

    /// @brief 目录输入固定根和请求号, worker 不接触登记表.
    struct CatalogJob
    {
        RequestId request;
        Core::ProjectRoot root;
    };

    /// @brief 拥有目录快照或扫描失败, 由 owner 按请求身份发布.
    struct CatalogCompletion
    {
        RequestId request;
        std::variant<std::shared_ptr<const CatalogSnapshot>, AssetFailure> result;
    };

    using CatalogJobs = Core::JobQueue<CatalogJob, CatalogCompletion>;

    /// @brief 每个逻辑来源一条登记记录. 当前请求的状态和最后有效内容分开持有.
    struct AssetEntry
    {
        Core::ResourcePath source;
        AssetId id;
        std::optional<ModelImportOptions> model;
        std::uint64_t sourceGeneration = 1;
        AssetState state = AssetState::Unloaded;
        RequestId request{};
        std::variant<std::monostate, ImageVersion, ModelVersion, EnvironmentVersion> published{};
        std::optional<AssetFailure> failure{};
        ImportJobs::Id activeJob{};

        [[nodiscard]] bool IsEnvironment() const noexcept { return source.Directory() == L"Environments"; }

        /// @brief 已核对路径查找规则或已发布固定内容时, 登记拥有独立于请求失败的来源证据.
        [[nodiscard]] bool HasSourceEvidence() const noexcept
        {
            return !source.Name().insensitive.empty() || !std::holds_alternative<std::monostate>(published);
        }

        /// @brief 取得任一已发布种类的内容代, 未发布时统一为零.
        [[nodiscard]] ContentRevision Revision() const noexcept
        {
            if (const auto *image = std::get_if<ImageVersion>(&published))
            {
                return (*image)->revision;
            }
            if (const auto *version = std::get_if<ModelVersion>(&published))
            {
                return (*version)->revision;
            }
            if (const auto *environment = std::get_if<EnvironmentVersion>(&published))
            {
                return (*environment)->revision;
            }
            return {};
        }

        /// @brief 普通图像和环境比较实际文件字节. 模型指纹还包括所选 scene 和外部依赖.
        [[nodiscard]] std::optional<Core::Sha256Digest> Fingerprint() const noexcept
        {
            if (const auto *image = std::get_if<ImageVersion>(&published))
            {
                return (*image)->sourceFingerprint;
            }
            if (const auto *version = std::get_if<ModelVersion>(&published))
            {
                return (*version)->sourceVersion;
            }
            if (const auto *environment = std::get_if<EnvironmentVersion>(&published))
            {
                return (*environment)->sourceFingerprint;
            }
            return {};
        }
    };

    /// @brief 用自持错误描述跨越 worker 和 owner 的寿命边界.
    static AssetFailure Fail(AssetError reason, std::string_view text) noexcept
    {
        return {reason, Core::BoundedText(text)};
    }

    /// @brief 保留 I/O 的路径, 读入和预算错误分类. 取消由作业结果单独表达.
    static AssetFailure ResourceImportFailure(const Core::ResourceFailure &error) noexcept
    {
        switch (error.reason)
        {
        case Core::ResourceError::InvalidPath:
            return {AssetError::InvalidPath, error.description};
        case Core::ResourceError::CannotOpen:
            return {AssetError::CannotOpen, error.description};
        case Core::ResourceError::IncompleteRead:
            return {AssetError::IncompleteRead, error.description};
        case Core::ResourceError::ByteLimit:
            return {AssetError::SourceByteLimit, error.description};
        case Core::ResourceError::HashFailed:
            return {AssetError::HashFailed, error.description};
        case Core::ResourceError::Cancelled:
        case Core::ResourceError::IncompleteWrite:
            break;
        }
        return {AssetError::UnexpectedFailure, error.description};
    }

    // 列表按实际路径拼写排序. 精确查找保留每个枚举项各自的目录规则.
    const CatalogEntry *CatalogSnapshot::FindExact(const std::filesystem::path &source) const noexcept
    {
        const auto found = std::ranges::lower_bound(entries, source, {}, &CatalogEntry::source);
        return found != entries.end() && found->source == source ? &*found : nullptr;
    }

    const CatalogEntry *CatalogSnapshot::FindModel(const std::filesystem::path &source) const noexcept
    {
        const auto *entry = FindExact(source);
        return entry && entry->kind == CatalogKind::Model ? entry : nullptr;
    }

    bool CatalogSnapshot::Missing(const std::filesystem::path &source, CatalogKind kind) const noexcept
    {
        return !issue && std::ranges::none_of(entries, [&](const CatalogEntry &entry)
        {
            return entry.kind == kind && entry.Name().Matches(source);
        });
    }

    /// @brief 枚举和只读预览使用同一组目录和扩展名. 调用前已证明存在分类组件.
    static std::optional<CatalogKind> CatalogType(const std::filesystem::path &source)
    {
        auto extension = source.extension().native();
        std::ranges::transform(extension, extension.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        const auto directory = *std::next(source.begin());
        if (directory == L"Models" && (extension == L".gltf" || extension == L".glb"))
        {
            return CatalogKind::Model;
        }
        if (directory == L"Textures" && (extension == L".png" || extension == L".jpg" || extension == L".jpeg"))
        {
            return CatalogKind::Image;
        }
        if (directory == L"Environments" && extension == L".exr")
        {
            return CatalogKind::Environment;
        }
        return std::nullopt;
    }

    // 与正式模型共用受控主文件快照和解析器. 只提取列表, 未选层级不进入几何或材质准备.
    SceneListResult PreviewReader::Scenes(const std::filesystem::path &path, std::stop_token stop) const noexcept
    try
    {
        Gltf::CheckStop(stop);
        constexpr std::array<std::wstring_view, 1> models{L"Models"};
        auto result = Core::ResourcePath::Parse(path, models);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&result))
        {
            return ResourceImportFailure(*error);
        }
        const auto &resource = std::get<Core::ResourcePath>(result);
        if (CatalogType(resource.Relative()) != CatalogKind::Model)
        {
            return Fail(AssetError::InvalidPath, "Choose a glTF or GLB under Assets/Models");
        }
        auto input = Core::ReadResourceFile(m_Root, resource, std::min(m_SourceBytes, m_ModelInputBytes),
                                            stop, Core::ResourceNameMode::Lookup);
        Gltf::CheckStop(stop);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&input))
        {
            return ResourceImportFailure(*error);
        }
        const auto &bytes = std::get<Core::ResourceBytes>(input);
        Gltf::Document document;
        document.Parse(bytes.bytes, m_ModelParseBytes, stop);
        const auto scenes = document.Root().Field("scenes");
        const auto count = scenes.Size();
        if (!count)
        {
            scenes.Error("No scene is declared");
        }
        // 列表独立限额, 含所有字符串对象和名称. 不截短成可误选的部分结果.
        constexpr std::size_t limit = 1024 * 1024;
        if (count > limit / sizeof(std::string))
        {
            scenes.Error("Too many source scenes to list", AssetError::ModelByteLimit);
        }
        ModelScenes list{bytes.fingerprint};
        if (const auto selected = document.Root().Field("scene"))
        {
            list.defaultScene = selected.Index();
            if (*list.defaultScene >= count)
            {
                selected.Error("Invalid default scene");
            }
        }
        auto remaining = limit - count * sizeof(std::string);
        list.names.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            Gltf::CheckStop(stop);
            const auto name = scenes.At(i).Field("name");
            const auto value = name ? name.Text() : std::string_view{};
            if (value.size() >= remaining)
            {
                scenes.Error("Source scene names exceed the list budget", AssetError::ModelByteLimit);
            }
            remaining -= value.size() + 1;
            list.names.emplace_back(value);
        }
        return list;
    }
    catch (const Gltf::ImportCancelled &)
    {
        return {};
    }
    catch (const Gltf::ImportFailure &failure)
    {
        return failure.error;
    }
    catch (const std::bad_alloc &)
    {
        return Fail(AssetError::OutOfMemory, "Cannot allocate the source scene list");
    }
    catch (...)
    {
        return Fail(AssetError::UnexpectedFailure, "Cannot inspect the model");
    }

    // 先按项目目录的白名单核对类型, 再用实际打开的文件复核枚举时的查找规则.
    // 正式图像请求还允许程序图片, 不能据此扩大项目浏览范围.
    std::variant<std::monostate, PreviewImage, AssetFailure>
        PreviewReader::Read(const CatalogEntry &entry, std::stop_token stop) const noexcept
    try
    {
        if (stop.stop_requested())
        {
            return std::monostate{};
        }
        constexpr std::array<std::wstring_view, 2> directories{L"Textures", L"Environments"};
        auto path = Core::ResourcePath::Parse(entry.source, directories);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&path))
        {
            return ResourceImportFailure(*error);
        }
        const auto &resource = std::get<Core::ResourcePath>(path);
        if (resource.Relative() != entry.source || CatalogType(resource.Relative()) != entry.kind)
        {
            return Fail(AssetError::InvalidPath, "Preview requires a project texture or environment");
        }
        auto input = Core::ReadResourceFile(m_Root, resource, m_SourceBytes, stop, Core::ResourceNameMode::Lookup);
        if (stop.stop_requested())
        {
            return std::monostate{};
        }
        if (const auto *error = std::get_if<Core::ResourceFailure>(&input))
        {
            return ResourceImportFailure(*error);
        }
        const auto &snapshot = std::get<Core::ResourceBytes>(input);
        if (snapshot.Name() != entry.Name())
        {
            return Fail(AssetError::CannotOpen, "Preview source changed. Refresh the directory.");
        }
        // 单次解码只持有一个完整源. 共享项目解码器, 不向正式发布池申请额外像素.
        const auto budget = std::make_shared<PixelBudget>(m_ImageBytes);
        // 库内解码不能中途撤销. 返回后优先处理取消, 让局部结果随本次调用释放.
        const auto finish = [&](auto result) -> std::variant<std::monostate, PreviewImage, AssetFailure>
        {
            if (stop.stop_requested())
            {
                return std::monostate{};
            }
            if (const auto *failure = std::get_if<AssetFailure>(&result))
            {
                return *failure;
            }
            return PreviewImage{snapshot.fingerprint, std::get<0>(std::move(result))};
        };
        return entry.kind == CatalogKind::Image ? finish(DecodeImage(snapshot.bytes, m_ImageBytes, budget)) :
                                                 finish(DecodeEnvironment(snapshot.bytes, m_ImageBytes, budget));
    }
    catch (const std::bad_alloc &)
    {
        return Fail(AssetError::OutOfMemory, "Not enough memory to read the preview");
    }
    catch (...)
    {
        return Fail(AssetError::UnexpectedFailure, "Preview read failed");
    }

    // 原三类按扩展名筛选并保持文件顺序. Scenes 保留普通文件名, 场景后缀由文档层解释.
    static CatalogCompletion ScanCatalog(const CatalogJob &job, std::stop_token stop) noexcept
    {
        try
        {
            constexpr std::array<std::wstring_view, 3> directories{L"Models", L"Textures", L"Environments"};
            auto listing = Core::ListResourceFiles(job.root, directories, stop);
            auto snapshot = std::make_shared<CatalogSnapshot>();
            if (listing.issue)
            {
                snapshot->issue = ResourceImportFailure(*listing.issue);
            }
            snapshot->directories = std::move(listing.directories);
            snapshot->directoriesTruncated = listing.directoriesTruncated;
            snapshot->entries.reserve(listing.files.size());
            for (auto &[source, insensitive] : listing.files)
            {
                if (stop.stop_requested())
                {
                    break;
                }
                if (const auto kind = CatalogType(source))
                {
                    snapshot->entries.push_back({std::move(source), *kind, std::move(insensitive)});
                }
            }
            // 同一服务和请求号, 各自核对根和 Assets 身份. 场景数量不会挤占模型等资产的枚举额度.
            if (!stop.stop_requested())
            {
                constexpr std::array<std::wstring_view, 1> scenes{L"Scenes"};
                snapshot->scenes = Core::ListResourceFiles(job.root, scenes, stop);
            }
            return {job.request, std::shared_ptr<const CatalogSnapshot>(std::move(snapshot))};
        }
        catch (const std::bad_alloc &)
        {
            return {job.request, Fail(AssetError::OutOfMemory, "Cannot allocate the asset catalog")};
        }
        catch (...)
        {
            return {job.request, Fail(AssetError::UnexpectedFailure, "Cannot enumerate the asset catalog")};
        }
    }

    /// @brief 完成读取, 摘要比较和解码. 任何异常都作为拥有型失败值交回.
    static ImportCompletion ImportAsset(const ImportJob &job, std::stop_token stop) noexcept
    {
        try
        {
            // Core 按作业捕获的根取得完整快照. 取消优先于本次读取产生的诊断.
            const auto limit = job.model ? (std::min)(job.limits.sourceBytes, job.limits.modelInputBytes) :
                                          job.limits.sourceBytes;
            auto input = Core::ReadResourceFile(job.root, job.source, limit, stop, Core::ResourceNameMode::Lookup);
            if (stop.stop_requested())
            {
                return {job.ticket, CancelledImport{}};
            }
            if (const auto *error = std::get_if<Core::ResourceFailure>(&input))
            {
                if (job.model && limit == job.limits.modelInputBytes && error->reason == Core::ResourceError::ByteLimit)
                {
                    return {job.ticket, Fail(AssetError::ModelByteLimit, "Model source exceeds the cumulative input budget")};
                }
                return {job.ticket, ResourceImportFailure(*error)};
            }
            auto &snapshot = std::get<Core::ResourceBytes>(input);
            const auto admitted = job.source.Name();
            // 依据目录规则合并的请求须在读取正文时复核该规则. 未取得规则的图像或环境请求由实际打开结果裁决.
            if ((job.model || !admitted.insensitive.empty()) && snapshot.Name() != admitted)
            {
                return {job.ticket, Fail(AssetError::CannotOpen,
                    "Asset source lookup changed during admission. Retry the request.")};
            }
            if (job.model)
            {
                auto model = Gltf::DecodeModel(snapshot, job.root, *job.model, job.limits,
                                               job.previousFingerprint, job.pixels, job.geometry, stop);
                if (model)
                {
                    return {job.ticket, std::move(model)};
                }
                return {job.ticket, SameContent{}};
            }
            // 文件读取已提供别名证据. 即使复用旧像素或解码失败, owner 也要处理期间新增的登记.
            ImportCompletion completion{job.ticket, SameContent{}, std::move(snapshot.source),
                                        std::move(snapshot.insensitive)};
            if (job.previousFingerprint == snapshot.fingerprint)
            {
                return completion;
            }

            if (job.source.Directory() == L"Environments")
            {
                auto decoded = DecodeEnvironment(snapshot.bytes, job.limits.imageBytes, job.pixels);
                if (stop.stop_requested())
                {
                    return {job.ticket, CancelledImport{}};
                }
                if (const auto *error = std::get_if<AssetFailure>(&decoded))
                {
                    completion.result = *error;
                    return completion;
                }
                completion.result = std::make_shared<EnvironmentRecord>(AssetId{}, ContentRevision{},
                    completion.source, snapshot.fingerprint, std::move(std::get<EnvironmentImage>(decoded)),
                    snapshot.bytes.size());
                return completion;
            }

            auto decoded = DecodeImage(snapshot.bytes, job.limits.imageBytes, job.pixels);
            if (stop.stop_requested())
            {
                return {job.ticket, CancelledImport{}};
            }
            if (const auto *error = std::get_if<AssetFailure>(&decoded))
            {
                completion.result = *error;
                return completion;
            }
            completion.result = ImageCandidate{snapshot.fingerprint, std::move(std::get<Rgba8Image>(decoded)),
                                               snapshot.bytes.size()};
            return completion;
        }
        catch (const Gltf::ImportCancelled &)
        {
            return {job.ticket, CancelledImport{}};
        }
        catch (const Gltf::ImportFailure &failure)
        {
            if (stop.stop_requested())
            {
                return {job.ticket, CancelledImport{}};
            }
            return {job.ticket, failure.error};
        }
        catch (const std::bad_alloc &)
        {
            return {job.ticket, Fail(AssetError::OutOfMemory, "Cannot allocate the asset import result")};
        }
        catch (...)
        {
            return {job.ticket, Fail(AssetError::UnexpectedFailure, "Unexpected asset import failure")};
        }
    }

    /// @brief 给新登记条目分配非零 generation, 也避免不同 owner 的同一槽被当作旧目标复用.
    static std::uint64_t AllocateAssetGeneration() noexcept
    {
        static std::atomic<std::uint64_t> last{0};
        auto value = last.load(std::memory_order_relaxed);
        for (;;)
        {
            auto next = value;
            if (!Core::AdvanceGeneration(next))
            {
                return 0;
            }
            if (last.compare_exchange_weak(value, next, std::memory_order_relaxed))
            {
                return next;
            }
        }
    }

    /// @brief owner 专有状态. 作业队列析构前保留输入需要的 CPU 所有权.
    struct AssetManager::Impl
    {
        // 登记和队列从属于同一项目. 更换服务时允许已发布的只读版本由旧帧继续持有.
        const Core::ProjectRoot root;
        const ImportLimits limits;
        const std::shared_ptr<PixelBudget> pixels;
        const std::shared_ptr<ByteBudget> geometry;
        std::vector<std::unique_ptr<AssetEntry>> entries;
        std::unique_ptr<ImportJobs> jobs;
        std::unique_ptr<CatalogJobs> catalogJobs;
        CatalogJobs::Id catalogJob{};
        CatalogStatus catalog;
        // 此序号只在本服务内递增. 跨服务区分同槽记录依靠 AssetId 的进程级代号.
        std::uint64_t lastRequest = 0;
        bool stopping = false;

        /// @brief 固定服务额度并预留登记表, 使作业准入后的 owner 提交步骤不再分配.
        Impl(Core::ProjectRoot resourceRoot, ImportLimits importLimits)
            : root(std::move(resourceRoot)), limits(importLimits),
              pixels(std::make_shared<PixelBudget>(limits.retainedPixels)),
              geometry(std::make_shared<ByteBudget>(limits.retainedGeometry)),
              entries(limits.assetCount)
        {}

        /// @brief 通过槽与 generation 查找, 避免过期身份访问另一条记录.
        [[nodiscard]] AssetEntry *Find(AssetId id) const noexcept
        {
            if (id.IsValid() && id.index < entries.size() && entries[id.index] && entries[id.index]->id == id)
            {
                return entries[id.index].get();
            }
            return nullptr;
        }

        /// @brief 在有界登记表中查找指定导入选项和路径. 查找规则由当前输入所具备的文件证据决定.
        template <typename Match>
        [[nodiscard]] AssetEntry *FindSource(std::optional<ModelImportOptions> model, Match match) const noexcept
        {
            const auto existing = std::ranges::find_if(entries, [&](const auto &entry)
            {
                return entry && entry->model == model && match(entry->source);
            });
            return existing == entries.end() ? nullptr : existing->get();
        }

        /// @brief 已登记精确拼写可直接查找, 供加载中的请求或暖缓存复用.
        [[nodiscard]] AssetEntry *Find(const std::filesystem::path &source, std::optional<ModelImportOptions> model)
            const noexcept
        {
            return FindSource(model, [&](const auto &candidate) { return candidate.Relative() == source; });
        }

        /// @brief 先撤销当前请求资格, 再通知作业. 已发布的旧记录继续可读.
        void CancelCurrent(AssetEntry &entry) noexcept
        {
            assert(jobs && entry.state == AssetState::Loading);
            entry.state = AssetState::Cancelled;
            jobs->Cancel(std::exchange(entry.activeJob, {}));
        }

        /// @brief 归还登记槽. 已取走的完成包和仍被读者固定的资源拥有各自的寿命.
        void RetireRegistration(AssetEntry &entry) noexcept
        {
            if (entry.activeJob.IsValid())
            {
                CancelCurrent(entry);
            }
            entries[entry.id.index].reset();
        }

        /// @brief 用当前文件的查找规则选出非模型登记, 回收已证实同源的其它未核实登记.
        /// 只有拼写信息时沿用精确查找. 完成中的读取可在首次核实来源时保留自己的登记.
        [[nodiscard]] AssetEntry *ReconcileAliases(Core::ResourceNameView observed, AssetId completing = {}) noexcept
        {
            if (observed.insensitive.empty())
            {
                return Find(observed.source, std::nullopt);
            }
            // 有来源证据的登记优先, 多条都有证据时优先实际拼写.
            // 首次核实时先保留交回结果的请求, 再保留在途请求. 其余条件相同时选择实际拼写.
            const auto priority = [&](const AssetEntry &entry)
            {
                const bool verified = entry.HasSourceEvidence();
                const bool exact = entry.source.Relative() == observed.source;
                return std::tuple{verified, verified && exact, entry.id == completing,
                                  entry.state == AssetState::Loading, exact};
            };
            AssetEntry *selected = nullptr;
            for (const auto &entry : entries)
            {
                if (entry && !entry->model && observed.Matches(entry->source.Relative()) &&
                    (!selected || priority(*entry) > priority(*selected)))
                {
                    selected = entry.get();
                }
            }
            if (!selected)
            {
                return nullptr;
            }
            for (const auto &entry : entries)
            {
                if (entry && entry.get() != selected && !entry->model && !entry->HasSourceEvidence() &&
                    observed.Matches(entry->source.Relative()))
                {
                    RetireRegistration(*entry);
                }
            }
            return selected;
        }

        /// @brief 枚举到的条目可以证明失败拼写指向已有来源. 部分快照中实际列出的条目也可用于核对.
        void ReconcileCatalogAliases(const CatalogSnapshot &snapshot) noexcept
        {
            for (const auto &entry : entries)
            {
                if (!entry || entry->model || entry->HasSourceEvidence())
                {
                    continue;
                }
                const auto row = std::ranges::find_if(snapshot.entries, [&](const CatalogEntry &candidate)
                {
                    return candidate.kind != CatalogKind::Model && candidate.Name().Matches(entry->source.Relative());
                });
                if (row != snapshot.entries.end())
                {
                    (void)ReconcileAliases(row->Name());
                }
            }
        }

        /// @brief 先按当前文件证据核对已有登记, 再复用请求或排队. 新请求在队列接纳后生效.
        [[nodiscard]] AssetManager::Submission Submit(Core::ResourcePath source, std::optional<ModelImportOptions> model)
        {
            auto *entry = model ? Find(source.Relative(), model) : ReconcileAliases(source.Name());
            // 模型按导入选项查找, 精确拼写优先. 冷入口可用实际文件证据定位旧登记.
            if (model && !entry)
            {
                entry = FindSource(model, [&](const auto &candidate)
                {
                    return source.Name().Matches(candidate.Relative());
                });
            }
            if (entry && (entry->state == AssetState::Loading || entry->state == AssetState::CpuReady))
            {
                return AssetRequest{entry->id, entry->request};
            }

            std::unique_ptr<AssetEntry> pending;
            if (!entry)
            {
                // 槽号可以复用, generation 仍为新身份, 在途完成不能命中.
                const auto vacant = std::ranges::find_if(entries, [](const auto &slot) { return !slot; });
                if (vacant == entries.end())
                {
                    return Fail(AssetError::AssetCapacity, "CPU asset table is full");
                }
                const auto generation = AllocateAssetGeneration();
                if (generation == 0)
                {
                    return Fail(AssetError::IdentityExhausted, "Asset identity range exhausted");
                }
                const AssetId id{static_cast<std::uint32_t>(vacant - entries.begin()), generation};
                pending = std::make_unique<AssetEntry>(std::move(source), id, model);
                entry = pending.get();
            }
            auto nextRequest = lastRequest;
            if (!Core::AdvanceGeneration(nextRequest))
            {
                return Fail(AssetError::IdentityExhausted, "Asset request identity range exhausted");
            }

            const AssetRequest request{entry->id, RequestId{nextRequest}};
            const ImportTicket ticket{request, entry->sourceGeneration, entry->Revision(), model.has_value()};
            auto job = std::make_unique<ImportJob>(ticket, root, pending ? entry->source : source, entry->Fingerprint(),
                                                   model, pixels, geometry, limits);
            if (!jobs)
            {
                // 只有已校验且确实要排队的请求启动 CPU worker.
                jobs = std::make_unique<ImportJobs>(limits.pendingJobs, limits.workerCount, &ImportAsset);
            }
            const auto submitted = jobs->TrySubmit(std::move(job));
            if (const auto *error = std::get_if<Core::JobRejection>(&submitted))
            {
                switch (*error)
                {
                case Core::JobRejection::Full:
                    return Fail(AssetError::QueueFull, "Asset work is full, retry after completions are taken");
                case Core::JobRejection::Stopped:
                    return Fail(AssetError::Stopped, "Asset work has stopped");
                case Core::JobRejection::Exhausted:
                    return Fail(AssetError::IdentityExhausted, "Asset job identity range exhausted");
                }
            }

            // 这些操作不分配. entries 在创建时已为全部允许记录预留容量.
            lastRequest = nextRequest;
            entry->activeJob = std::get<ImportJobs::Id>(submitted);
            entry->request = request.request;
            entry->state = AssetState::Loading;
            entry->failure.reset();
            if (pending)
            {
                entries[entry->id.index] = std::move(pending);
            }
            else
            {
                // 作业取得容量后再更新登记路径. 已发布的模型, 图像和环境仍保留各自读取时的来源.
                entry->source = std::move(source);
            }
            return request;
        }

        /// @brief 核对完成包并在一个 owner 步骤内替换有效引用. 返回是否发布了新版本.
        [[nodiscard]] bool Publish(ImportCompletion &completion) noexcept
        {
            const auto &ticket = completion.ticket;
            auto *entry = Find(ticket.request.asset);
            // 先检查完整资格, 过期成功和过期失败都不能覆盖新请求的状态或诊断.
            if (!entry || entry->state != AssetState::Loading || entry->model.has_value() != ticket.isModel ||
                entry->request != ticket.request.request ||
                entry->sourceGeneration != ticket.sourceGeneration || entry->Revision() != ticket.baseRevision)
            {
                return false;
            }

            // 完成包已离开作业队列. 先解除作业身份, 此后回收当前登记只需撤销它的发布资格.
            entry->activeJob = {};
            if (!completion.lookup.empty())
            {
                // 目录规则取自实际读到的文件. 同内容复用和解码失败也可用这份证据归并读取期间新增的登记.
                (void)ReconcileAliases({completion.source, completion.lookup}, ticket.request.asset);
                // 上一步可能回收了当前槽. 重新按完整 AssetId 查找后才能沿用本次结果.
                entry = Find(ticket.request.asset);
                if (!entry)
                {
                    return false;
                }
            }
            if (std::holds_alternative<CancelledImport>(completion.result))
            {
                entry->state = AssetState::Cancelled;
                return false;
            }
            if (const auto *error = std::get_if<AssetFailure>(&completion.result))
            {
                entry->state = AssetState::Failed;
                entry->failure = *error;
                return false;
            }
            if (std::holds_alternative<SameContent>(completion.result))
            {
                assert(ticket.baseRevision.value != 0);
                entry->state = AssetState::CpuReady;
                return false;
            }

            auto revision = entry->Revision();
            if (Core::AdvanceGeneration(revision.value))
            {
                if (ticket.isModel)
                {
                    auto &record = std::get<std::shared_ptr<ModelRecord>>(completion.result);
                    record->asset = entry->id;
                    record->revision = revision;
                    entry->published = ModelVersion(std::move(record));
                    entry->state = AssetState::CpuReady;
                    return true;
                }
                if (auto *environment = std::get_if<std::shared_ptr<EnvironmentRecord>>(&completion.result))
                {
                    (*environment)->asset = entry->id;
                    (*environment)->revision = revision;
                    entry->published = EnvironmentVersion(std::move(*environment));
                    entry->state = AssetState::CpuReady;
                    return true;
                }
                auto &candidate = std::get<ImageCandidate>(completion.result);
                try
                {
                    // 新记录构造成功后才替换 owner 的引用. 旧读者继续保活旧像素及其预算.
                    auto record = std::make_shared<const ImageRecord>(entry->id, revision, std::move(completion.source),
                        candidate.fingerprint, std::move(candidate.image), candidate.sourceByteCount);
                    entry->published = std::move(record);
                    entry->state = AssetState::CpuReady;
                    return true;
                }
                catch (const std::bad_alloc &)
                {
                    entry->failure = Fail(AssetError::OutOfMemory, "Cannot allocate the published image");
                }
            }
            else
            {
                entry->failure = Fail(AssetError::IdentityExhausted, "Asset content revision range exhausted");
            }
            entry->state = AssetState::Failed;
            return false;
        }

        /// @brief 共用停止/路径/准入边界, 种类只决定允许目录和 worker 解码入口.
        [[nodiscard]] AssetManager::Submission Request(const std::filesystem::path &source,
                                                        std::optional<ModelImportOptions> model,
                                                        bool environment = false);

        /// @brief 匹配中的目录结果可以带部分条目, 失败时继续持有上次快照.
        void PublishCatalog() noexcept
        {
            if (!catalogJobs)
            {
                return;
            }
            while (auto done = catalogJobs->TakeCompleted())
            {
                if (catalog.state != AssetState::Loading || done->request != catalog.request)
                {
                    continue;
                }
                catalogJob = {};
                if (const auto *failure = std::get_if<AssetFailure>(&done->result))
                {
                    catalog.state = AssetState::Failed;
                    catalog.failure = *failure;
                }
                else
                {
                    auto snapshot = std::get<std::shared_ptr<const CatalogSnapshot>>(std::move(done->result));
                    // 仅可加载条目参与登记核对. 两侧完整性随快照交付, 不用作业成功替代.
                    ReconcileCatalogAliases(*snapshot);
                    catalog.published = std::move(snapshot);
                    catalog.state = AssetState::CpuReady;
                }
            }
        }
    };

    AssetManager::AssetManager(std::unique_ptr<Impl> state) noexcept : m_State(std::move(state))
    {
    }

    AssetManager::~AssetManager()
    {
        Shutdown();
    }

    const Core::ProjectRoot &AssetManager::Root() const noexcept { return m_State->root; }

    PreviewReader AssetManager::PreviewSource() const
    {
        return PreviewReader(m_State->root, m_State->limits);
    }

    AssetManager::Creation AssetManager::Create(Core::ProjectRoot root, ImportLimits limits)
    {
        if (limits.assetCount == 0 || limits.workerCount == 0 ||
            limits.workerCount > limits.pendingJobs || limits.sourceBytes == 0 ||
            limits.sourceBytes > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            limits.imageBytes == 0 || limits.retainedPixels == 0 || limits.modelInputBytes == 0 ||
            limits.modelParseBytes == 0 || limits.modelGeometryBytes == 0 || limits.retainedGeometry == 0)
        {
            return Fail(AssetError::InvalidConfiguration, "Invalid asset resource root or import limits");
        }
        try
        {
            return std::unique_ptr<AssetManager>(new AssetManager(std::make_unique<Impl>(std::move(root), limits)));
        }
        catch (const std::bad_alloc &)
        {
            return Fail(AssetError::OutOfMemory, "Cannot allocate the CPU asset service");
        }
    }

    AssetManager::Submission AssetManager::Impl::Request(const std::filesystem::path &source,
                                                         std::optional<ModelImportOptions> model, bool environment)
    {
        if (stopping)
        {
            return Fail(AssetError::Stopped, "Asset service has stopped");
        }
        try
        {
            constexpr std::array<std::wstring_view, 3> Images{L"Textures", L"Editor", L"Environments"};
            constexpr std::array<std::wstring_view, 1> Models{L"Models"};
            constexpr std::array<std::wstring_view, 1> Environments{L"Environments"};
            const auto directories = model ? std::span<const std::wstring_view>(Models) :
                (environment ? std::span<const std::wstring_view>(Environments) :
                               std::span<const std::wstring_view>(Images));
            auto path = Core::ResourcePath::Parse(source, directories);
            if (const auto *error = std::get_if<Core::ResourceFailure>(&path))
            {
                return ResourceImportFailure(*error);
            }
            auto &resource = std::get<Core::ResourcePath>(path);
            if (!environment && resource.Directory() == L"Environments")
            {
                return Fail(AssetError::UnsupportedEncoding, "Environment images require an HDR environment request");
            }
            const auto *registered = Find(resource.Relative(), model);
            if (!registered || (!model && !registered->HasSourceEvidence()) ||
                (registered->state != AssetState::Loading && registered->state != AssetState::CpuReady))
            {
                // 显式冷请求取得各类文件的实际拼写和规则. 失败由原异步读取报告.
                auto resolved = resource.ResolveFile(root);
                if (auto *canonical = std::get_if<Core::ResourcePath>(&resolved))
                {
                    resource = std::move(*canonical);
                }
            }
            return Submit(std::move(resource), model);
        }
        catch (const std::bad_alloc &)
        {
            return Fail(AssetError::OutOfMemory, "Cannot allocate the asset import request");
        }
        catch (const std::system_error &)
        {
            return Fail(AssetError::WorkerUnavailable, "Cannot start CPU asset work");
        }
    }

    AssetManager::Submission AssetManager::RequestImage(const std::filesystem::path &source)
    {
        return m_State->Request(source, std::nullopt);
    }

    AssetManager::Submission AssetManager::RequestModel(const std::filesystem::path &source, ModelImportOptions options)
    {
        return m_State->Request(source, options);
    }

    AssetManager::Submission AssetManager::RequestEnvironment(const std::filesystem::path &source)
    {
        return m_State->Request(source, std::nullopt, true);
    }

    std::variant<RequestId, AssetFailure> AssetManager::RefreshCatalog()
    {
        auto &state = *m_State;
        if (state.stopping)
        {
            return Fail(AssetError::Stopped, "Asset service has stopped");
        }
        if (state.catalog.state == AssetState::Loading)
        {
            return state.catalog.request;
        }
        auto request = state.catalog.request;
        if (!Core::AdvanceGeneration(request.value))
        {
            return Fail(AssetError::IdentityExhausted, "Asset catalog request range exhausted");
        }
        try
        {
            if (!state.catalogJobs)
            {
                state.catalogJobs = std::make_unique<CatalogJobs>(2, 1, &ScanCatalog);
            }
            const auto submitted = state.catalogJobs->TrySubmit(std::make_unique<CatalogJob>(request, state.root));
            if (const auto *job = std::get_if<CatalogJobs::Id>(&submitted))
            {
                state.catalogJob = *job;
                state.catalog.state = AssetState::Loading;
                state.catalog.request = request;
                state.catalog.failure.reset();
                return request;
            }
            return Fail(AssetError::QueueFull, "Asset catalog work is full");
        }
        catch (const std::bad_alloc &)
        {
            return Fail(AssetError::OutOfMemory, "Cannot allocate the asset catalog request");
        }
        catch (const std::system_error &)
        {
            return Fail(AssetError::WorkerUnavailable, "Cannot start the asset catalog worker");
        }
    }

    void AssetManager::CancelCatalog(RequestId request) noexcept
    {
        auto &state = *m_State;
        if (state.catalog.state == AssetState::Loading && request == state.catalog.request)
        {
            state.catalog.state = AssetState::Cancelled;
            state.catalogJobs->Cancel(std::exchange(state.catalogJob, {}));
        }
    }

    CatalogStatus AssetManager::Catalog() const noexcept
    {
        return m_State->catalog;
    }

    AssetId AssetManager::FindRegistered(const std::filesystem::path &source,
        std::optional<ModelImportOptions> model) const noexcept
    {
        const auto *entry = m_State->Find(source, model);
        if (!entry)
        {
            const auto &catalog = m_State->catalog.published;
            const auto *observed = catalog ? catalog->FindExact(source) : nullptr;
            // 已枚举的文件按本次目录观察查找旧登记. 旧登记保留原固定内容.
            entry = m_State->FindSource(model, [&](const auto &candidate)
            {
                return observed ? observed->Name().Matches(candidate.Relative()) : candidate.Name().Matches(source);
            });
        }
        return entry ? entry->id : AssetId{};
    }

    std::optional<AssetFailure> AssetManager::InvalidateSource(AssetId asset) noexcept
    {
        if (m_State->stopping)
        {
            return Fail(AssetError::Stopped, "Asset service has stopped");
        }
        auto *entry = m_State->Find(asset);
        if (!entry)
        {
            return Fail(AssetError::InvalidAsset, "Cannot invalidate an unknown asset");
        }
        // 源变化立即独立生效, 不以能否接纳后继任务为条件.
        if (!Core::AdvanceGeneration(entry->sourceGeneration))
        {
            return Fail(AssetError::IdentityExhausted, "Asset source generation range exhausted");
        }
        if (entry->state == AssetState::Loading)
        {
            m_State->CancelCurrent(*entry);
        }
        else
        {
            entry->state = AssetState::Unloaded;
            entry->request = {};
            entry->failure.reset();
        }
        return std::nullopt;
    }

    std::optional<AssetFailure> AssetManager::Unload(AssetId asset) noexcept
    {
        if (m_State->stopping)
        {
            return Fail(AssetError::Stopped, "Asset service has stopped");
        }
        auto *entry = m_State->Find(asset);
        if (!entry)
        {
            return Fail(AssetError::InvalidAsset, "Cannot unload an unknown asset");
        }
        m_State->RetireRegistration(*entry);
        return std::nullopt;
    }

    void AssetManager::Cancel(AssetRequest request) noexcept
    {
        auto *entry = m_State->Find(request.asset);
        if (entry && entry->request == request.request && entry->state == AssetState::Loading)
        {
            m_State->CancelCurrent(*entry);
        }
    }

    AssetStatus AssetManager::Status(AssetId asset) const noexcept
    {
        const auto *entry = m_State->Find(asset);
        if (!entry || entry->model || entry->IsEnvironment())
        {
            return {};
        }
        const auto *image = std::get_if<ImageVersion>(&entry->published);
        return {entry->state, entry->request, image ? *image : ImageVersion{}, entry->failure};
    }

    ModelStatus AssetManager::StatusModel(AssetId asset) const noexcept
    {
        const auto *entry = m_State->Find(asset);
        if (!entry || !entry->model)
        {
            return {};
        }
        const auto *version = std::get_if<ModelVersion>(&entry->published);
        return {entry->state, entry->request, version ? *version : ModelVersion{}, entry->failure};
    }

    EnvironmentStatus AssetManager::StatusEnvironment(AssetId asset) const noexcept
    {
        const auto *entry = m_State->Find(asset);
        if (!entry || !entry->IsEnvironment())
        {
            return {};
        }
        const auto *version = std::get_if<EnvironmentVersion>(&entry->published);
        return {entry->state, entry->request, version ? *version : EnvironmentVersion{}, entry->failure};
    }

    std::size_t AssetManager::PublishCompleted() noexcept
    {
        if (m_State->stopping)
        {
            return 0;
        }
        m_State->PublishCatalog();
        if (!m_State->jobs)
        {
            return 0;
        }
        std::size_t published = 0;
        while (auto completion = m_State->jobs->TakeCompleted())
        {
            // owner 在此循环内不提交新任务, 处理量由固定作业槽数限制.
            published += m_State->Publish(*completion) ? 1u : 0u;
        }
        return published;
    }

    void AssetManager::Shutdown() noexcept
    {
        // 先关闭 owner 的发布入口, 再取消并等待队列; join 期间的新完成只能释放, 不能发布.
        if (std::exchange(m_State->stopping, true))
        {
            return;
        }
        for (auto &entry : m_State->entries)
        {
            if (entry && entry->state == AssetState::Loading)
            {
                m_State->CancelCurrent(*entry);
            }
        }
        if (m_State->jobs)
        {
            m_State->jobs->Shutdown();
        }
        if (m_State->catalogJobs)
        {
            CancelCatalog(m_State->catalog.request);
            m_State->catalogJobs->Shutdown();
        }
    }
}
