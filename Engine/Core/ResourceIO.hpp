#pragma once

/// @file
/// @brief 规范化项目相对资源路径, 在实际文件句柄上校验读取, 并在受控目录安全替换文件.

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
        /// @return 成功值拥有规范路径; 拒绝绝对路径、流及规范化后不在允许目录内的引用.
        /// @note 这里只做词法校验, 不打开文件; 分配失败交调用方边界处理.
        [[nodiscard]] static std::variant<ResourcePath, ResourceFailure>
        Parse(const std::filesystem::path &reference, std::span<const std::wstring_view> allowedDirectories);

        /// @brief 在受控根下核对实际文件, 取得大小写拼写和所在目录的查找规则. 此入口只打开元数据.
        /// @note 只在拼写差异限于大小写时采用实际名称, 其余受控重定向保留原 URI 基准.
        [[nodiscard]] std::variant<ResourcePath, ResourceFailure> ResolveFile(const std::filesystem::path &root) const;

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

    /// @brief 从绝对的本地盘符资源根打开普通文件, 校验打开对象后再读正文.
    /// @return 完整字节和其摘要, 或有界错误. 返回前关闭文件, 不交付部分字节.
    /// @note 同步 I/O 由 CPU worker 调用, 支持读块与摘要前的合作取消. 分配失败可传播.
    /// 文件只共享读取, 不允许并发写入或删除; 共享冲突作为 CannotOpen 交回, 此入口不重试.
    [[nodiscard]] std::variant<ResourceBytes, ResourceFailure>
    ReadResourceFile(const std::filesystem::path &root, const ResourcePath &source, std::size_t maxBytes,
                     std::stop_token stop = {}, ResourceNameMode name = ResourceNameMode::Spelling);

    /// @brief 目录枚举观察到的文件拼写与逐组件查找规则, 供模型, 纹理和环境条目匹配浏览来源.
    struct ListedResourceFile
    {
        std::filesystem::path source;
        std::vector<std::uint8_t> insensitive;
    };

    /// @brief 只包含已观察到的相对普通文件路径. issue 表示部分结果, 不能据此断定其他文件缺失.
    struct ResourceListing
    {
        std::vector<ListedResourceFile> files;
        std::optional<ResourceFailure> issue;
    };

    /// @brief 在项目根下枚举允许目录, 固定祖先目录, 跳过重解析项. 不读取文件正文.
    /// @note 同步 worker 入口. entries、访问次数及路径存储分别受限, 取消返回部分结果.
    /// @pre allowedDirectories 是 Assets 下由调用方选定的直接分类目录名.
    [[nodiscard]] ResourceListing ListResourceFiles(const std::filesystem::path &root,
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

    /// @brief 写入已校验目录的独占临时文件, 刷新并关闭写入句柄后按同目录替换.
    /// @note 同步 worker 入口. 失败或提交前取消保留目标, 清理只作用于本次取得的临时句柄.
    /// 目标父目录须已存在; data 仅在调用中借用, 编码与大小预算由调用方确定.
    /// @return 空值表示实际替换成功. commit 只用于这一次写入, 取得资格后不再接受取消.
    [[nodiscard]] std::optional<ResourceFailure>
    WriteResourceFile(const std::filesystem::path &root, const ResourcePath &target, std::span<const std::byte> data,
                      ResourceCommit &commit, std::stop_token stop = {});

    /// @brief 在调用方选定的本地绝对目录发布独立文件, 保留同名文件. leaf 只接受单个文件名.
    /// @note 同步 worker 入口. 目录须存在. 取消或失败通过独占句柄清理本次临时文件.
    /// @return 空值表示新文件已发布. Begin 取得资格后, 同名冲突等重命名错误仍作为写入失败交回.
    [[nodiscard]] std::optional<ResourceFailure>
    WriteNewLocalFile(const std::filesystem::path &directory, const std::filesystem::path &leaf,
                      std::span<const std::byte> data, ResourceCommit &commit, std::stop_token stop = {});
}
