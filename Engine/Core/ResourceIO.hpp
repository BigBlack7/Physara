#pragma once

/// @file
/// @brief 规范化项目相对资源路径, 在实际文件句柄上校验读取, 并在受控目录安全替换文件.

#include <array>
#include <atomic>
#include <chrono>
#include <compare>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <Core/ContentHash.hpp>
#include <Core/Error.hpp>

namespace Physara::Core
{
    enum class ResourceError
    {
        InvalidPath,
        CannotOpen,
        IncompleteRead,
        IncompleteWrite,
        ByteLimit,
        HashFailed,
        Cancelled
    };

    /// @brief 文件边界的自持失败原因, 不携带打开句柄或对外部路径的借用.
    struct ResourceFailure
    {
        ResourceError reason;
        BoundedText description;
    };

    /// @brief 仅用于比较的目录身份. 从个人记录恢复的值不能构造 ProjectRoot 或授权读写.
    /// @note 持久化顺序为项目根在前, Assets 在后. 每级先存文件索引, 再存创建时间的原始 FILETIME 值.
    struct ProjectIdentity
    {
        std::wstring physical; ///< 以卷 GUID 开头并以目录分隔符结束.
        std::array<std::uint64_t, 4> directories{}; ///< 根及 Assets 的文件索引与创建时间.
        bool operator==(const ProjectIdentity &) const noexcept = default;
    };

    /// @brief 已核实的本机项目根. 工作线程复制此值, 每次访问再比对实际目录身份.
    class ProjectRoot final
    {
    public:
        /// @brief 只校验本地绝对盘符路径的语法, 启动帮助阶段不访问文件系统.
        [[nodiscard]] static bool ValidPath(const std::filesystem::path &path);
        /// @brief 核实项目及直属 Assets 的实际目录, 返回可跨作业复制的身份快照或拒因.
        /// @param path 本机绝对路径. 只需读取目录, 不要求已有场景或写权限.
        /// @param selection 命令行与系统选择器传 true, 允许直接选 Assets. 默认根和最近项目传 false.
        [[nodiscard]] static std::variant<ProjectRoot, ResourceFailure>
            Open(const std::filesystem::path &path, bool selection);
        /// @brief 借用已解析的盘符路径, 供显示或重新打开. 只保存路径会丢失当次目录身份.
        [[nodiscard]] const std::filesystem::path &Path() const noexcept { return m_Path; }
        /// @brief 借用选择时核实的两级身份. 跨项目切换保留记录时须复制, 不能继续引用原根的成员.
        [[nodiscard]] const ProjectIdentity &Identity() const noexcept { return m_Identity; }
        /// @brief 比较卷路径与两级目录记录. 重新打开同名路径时仍须辨认被换掉的目录.
        [[nodiscard]] bool operator==(const ProjectRoot &other) const noexcept
        {
            return m_Identity == other.m_Identity;
        }

    private:
        friend struct ProjectDirectories;
        ProjectRoot() = default;
        std::filesystem::path m_Path; ///< 真实盘符路径, 用于显示和再次选择.
        ProjectIdentity m_Identity;
    };

    /// @brief 借用项目相对文件名及各组件的查找规则. 仅对经实际目录确认的组件忽略大小写.
    /// 未知规则按精确拼写处理. 持久化仍写文件名本身.
    struct ResourceNameView
    {
        const std::filesystem::path &source;
        std::span<const std::uint8_t> insensitive;

        /// @note 排序同时使用两侧采集的规则, 可核对准入和读取时的证据是否一致.
        [[nodiscard]] std::strong_ordering operator<=>(const ResourceNameView &other) const noexcept;
        [[nodiscard]] bool operator==(const ResourceNameView &other) const noexcept { return (*this <=> other) == 0; }

        /// @brief 按已观察目录的规则查找另一个项目相对拼写. 不打开文件.
        [[nodiscard]] bool Matches(const std::filesystem::path &reference) const noexcept;

        /// @brief 比较无法确定先后的两份观测. 大小写不同的组件须得到两侧目录规则的支持.
        [[nodiscard]] bool Matches(const ResourceNameView &other) const noexcept;

        /// @brief 按忽略大小写的拼写定位待比较集合. 同集合内仍须核对实际查找规则.
        /// @note 此比较供候选集合索引使用. 组身份在集合内按 Matches 单独核对.
        [[nodiscard]] std::strong_ordering CompareSpellingIgnoringCase(const ResourceNameView &other) const noexcept;
    };

    /// @brief 已完成词法校验的 Assets 相对路径, 持有规范拼写与允许的目录前缀.
    /// @note I/O 时仍须校验打开句柄的实际位置.
    class ResourcePath final
    {
    public:
        /// @brief 规范化相对路径. allowedDirectories 是受调用模块控制的 Assets 下一级目录名.
        /// @return 成功值拥有规范路径. 拒绝绝对路径, 流及规范化后不在允许目录内的引用.
        /// @note 这里只做词法校验, 不打开文件; 分配失败交调用方边界处理.
        [[nodiscard]] static std::variant<ResourcePath, ResourceFailure>
        Parse(const std::filesystem::path &reference, std::span<const std::wstring_view> allowedDirectories);

        /// @brief 在受控根下核对实际文件, 取得大小写拼写和所在目录的查找规则. 此入口只打开元数据.
        /// @note 只在拼写差异限于大小写时采用实际名称, 其余受控重定向保留原 URI 基准.
        [[nodiscard]] std::variant<ResourcePath, ResourceFailure> ResolveFile(const ProjectRoot &root) const;

        [[nodiscard]] const std::filesystem::path &Relative() const noexcept { return m_Relative; }
        [[nodiscard]] const std::wstring &Directory() const noexcept { return m_Directory; }
        [[nodiscard]] ResourceNameView Name() const noexcept { return {m_Relative, m_Insensitive}; }

    private:
        ResourcePath(std::filesystem::path relative, std::wstring directory);

        std::filesystem::path m_Relative;
        std::wstring m_Directory;
        std::vector<std::uint8_t> m_Insensitive;
    };

    enum class ResourceNameMode { Spelling, Lookup }; ///< Lookup 随正文采集来源查找需要的目录规则.

    /// @brief 同一打开对象的完整字节及其 SHA-256, 解码和内容身份共同使用此快照.
    struct ResourceBytes
    {
        std::vector<std::byte> bytes;
        Sha256Digest fingerprint;
        std::filesystem::path source; ///< 读正文的句柄所核实的项目相对路径拼写.
        std::vector<std::uint8_t> insensitive;
        std::chrono::steady_clock::time_point nameObservedAt{}; ///< Lookup 模式下记录目录规则的进程内时点.

        [[nodiscard]] ResourceNameView Name() const noexcept { return {source, insensitive}; }
    };

    /// @brief 从已确认的项目根打开普通文件, 校验打开对象后再读正文.
    /// @return 完整字节和其摘要, 或有界错误. 返回前关闭文件, 不交付部分字节.
    /// @note 同步 I/O 由 CPU worker 调用, 支持读块与摘要前的合作取消. 分配失败可传播.
    /// 文件只共享读取, 不允许并发写入或删除; 共享冲突作为 CannotOpen 交回, 此入口不重试.
    [[nodiscard]] std::variant<ResourceBytes, ResourceFailure>
    ReadResourceFile(const ProjectRoot &root, const ResourcePath &source, std::size_t maxBytes,
                     std::stop_token stop = {}, ResourceNameMode name = ResourceNameMode::Spelling);

    /// @brief 枚举取得的项目相对拼写和逐组件查找规则. 列出名称不保证正文可读或格式受支持.
    struct ListedResourceFile
    {
        std::filesystem::path source;
        std::vector<std::uint8_t> insensitive;
    };

    /// @brief 文件和可进入的目录分别限额. issue 表示文件扫描不完整, 不能据此断定其他文件缺失.
    struct ResourceListing
    {
        std::vector<ListedResourceFile> files;
        std::optional<ResourceFailure> issue;
        std::vector<std::filesystem::path> directories; ///< 已核实的项目相对目录, 包含空目录.
        bool directoriesTruncated{}; ///< 只影响导航展示, 不改变文件枚举的完整性.
    };

    /// @brief 在项目根下枚举允许目录, 固定祖先目录, 跳过重解析项. 不读取文件正文.
    /// @note 同步 worker 入口. 本次调用内各分类共用访问额度, 文件和目录分别限制数量及路径总长.
    /// 缺少分类按空目录处理. 取消可返回已观察到的条目, 调用方仍须核对发布资格.
    /// @pre allowedDirectories 是 Assets 下由调用方选定的直接分类目录名.
    [[nodiscard]] ResourceListing ListResourceFiles(const ProjectRoot &root,
        std::span<const std::wstring_view> allowedDirectories, std::stop_token stop);

    /// @brief 文件替换与取消的一次性裁决. 取得提交资格后只能报告实际文件结果.
    class ResourceCommit final
    {
    public:
        /// @brief 撤销尚未取得的提交资格. 已取消时仍返回 true, 已进入提交时返回 false.
        [[nodiscard]] bool Cancel() noexcept;
        [[nodiscard]] bool IsCancelled() const noexcept;
        /// @brief writer 在最后可取消点竞争一次提交资格, 失败时不得替换目标.
        [[nodiscard]] bool Begin() noexcept;

    private:
        enum class Phase { Pending, Cancelled, Committing };
        std::atomic<Phase> m_Phase{Phase::Pending};
    };

    /// @brief 同卷内观察到的普通文件. 识别确认期间的替换和常规改写, 不代表内容锁.
    struct ResourceFileStamp
    {
        std::uint64_t index, created, written, bytes;
        bool operator==(const ResourceFileStamp &) const noexcept = default;
    };

    /// @brief Create 只新建. Update 更新当前文件, 若已消失则尝试以不覆盖的方式重建.
    enum class ResourceWriteMode { Create, Update };
    /// @brief 传入文件观察值表示确认替换该原件. 原件缺失或信息变化时拒绝, 不转为新建.
    using ResourceWritePolicy = std::variant<ResourceWriteMode, ResourceFileStamp>;
    /// @brief 发布时采用的写入方式. 上层据此识别普通保存重建文件后所需的目录刷新.
    enum class ResourcePublication { Created, Replaced };
    /// @brief 在已存在的受控目录内独占写入临时文件, 刷新并关闭写入句柄后同目录发布.
    /// @return 仅 ResourcePublication 表示成功. Create 遇到可替换文件时交回其身份供单独确认.
    /// @note 同步 worker 入口. data 仅在调用期间借用. 失败及提交前取消保留原件并清理临时文件.
    [[nodiscard]] std::variant<ResourcePublication, ResourceFileStamp, ResourceFailure>
    WriteResourceFile(const ProjectRoot &root, const ResourcePath &target, std::span<const std::byte> data,
                      ResourceWritePolicy policy, ResourceCommit &commit, std::stop_token stop = {});

    /// @brief 在调用方选定的本地绝对目录发布独立文件, 保留同名文件. leaf 只接受单个文件名.
    /// @note 同步 worker 入口. 目录须存在. 取消或失败通过独占句柄清理本次临时文件.
    /// @return 空值表示新文件已发布. Begin 取得资格后, 同名冲突等重命名错误仍作为写入失败交回.
    [[nodiscard]] std::optional<ResourceFailure>
    WriteNewLocalFile(const std::filesystem::path &directory, const std::filesystem::path &leaf,
                      std::span<const std::byte> data, ResourceCommit &commit, std::stop_token stop = {});
}
