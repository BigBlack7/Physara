#pragma once

/// @file
/// @brief 在文件操作边界核对固定 CPU 版本的真实输入, 无需请求, 发布或重新解码.

#include <stop_token>

#include <Asset/ModelAsset.hpp>

namespace Physara::Asset
{
    /// @brief Changed 表示字节或长度已变化, Unavailable 表示本次未取得可比较的完整读快照.
    enum class SourceMatch : std::uint8_t
    {
        Unchanged,
        Changed,
        Unavailable
    };

    /// @brief 源核对结果及首个失败定位, 不改变被核对的 CPU 版本或 AssetManager 状态.
    struct SourceVerification
    {
        SourceMatch result;
        Core::BoundedText detail;
    };

    /// @brief 同步 worker 入口. 用传入的项目身份复读固定记录的来源, 返回首个不匹配文件的定位.
    /// @pre 调用期间保有根和固定记录. 要验证原项目时须传原先确认的根, 不能按路径重新选择.
    /// @note 模型依次核对主文件和实际依赖, 普通图像和环境分别在各自目录核对单份源字节.
    /// 证明只对应各次受控读快照, 不锁定之后的外部修改. 取消归入 Unavailable.
    [[nodiscard]] SourceVerification VerifySource(const Core::ProjectRoot &root, const ModelRecord &model,
                                                  std::stop_token stop = {});
    [[nodiscard]] SourceVerification VerifySource(const Core::ProjectRoot &root, const ImageRecord &image,
                                                  std::stop_token stop = {});
    [[nodiscard]] SourceVerification VerifySource(const Core::ProjectRoot &root, const EnvironmentRecord &image,
                                                  std::stop_token stop = {});

    /// @brief 匹配已取得的模型与 v1 文档指纹, 兼容旧版在外部依赖清单中使用的目录大小写拼写.
    /// @note worker 入口. 文件拼写不同须核对实际位置, 字节新旧仍由 VerifySource 或本次刷新结果证明.
    [[nodiscard]] bool MatchesModelReference(const Core::ProjectRoot &root, const ModelRecord &model,
        const std::filesystem::path &reference, const Core::Sha256Digest &version, std::stop_token stop);
}
