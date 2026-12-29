#include "Diagnostics.hpp"

/// @file
/// @brief 格式化有界诊断正文, 在同一互斥区间发布记录与计数, 将后端异常转成失败值.

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <exception>
#include <limits>
#include <mutex>
#include <new>
#include <utility>

#include <spdlog/details/circular_q.h>

namespace Physara::Core
{
    // 用栈上数值转换拼装相对秒时间, 源位置和正文, 整段共享同一截断预算.
    static Physara::Core::BoundedText BuildPayload(double seconds, std::string_view message,
                                                   const std::source_location &source) noexcept
    {
        Physara::Core::BoundedText payload("[+");
        std::array<char, 64> number{};
        const auto timeResult =
            std::to_chars(number.data(), number.data() + number.size(), seconds, std::chars_format::fixed, 6);
        if (timeResult.ec == std::errc{})
        {
            payload.Append({number.data(), static_cast<std::size_t>(timeResult.ptr - number.data())});
        }
        payload.Append(" s ");
        const std::string_view filename(source.file_name());
        const auto separator = filename.find_last_of("/\\");
        payload.Append(filename.substr(separator == std::string_view::npos ? 0 : separator + 1));
        payload.Append(":");
        const auto lineResult = std::to_chars(number.data(), number.data() + number.size(), source.line());
        if (lineResult.ec == std::errc{})
        {
            payload.Append({number.data(), static_cast<std::size_t>(lineResult.ptr - number.data())});
        }
        payload.Append("] ");
        payload.Append(message);
        return payload;
    }

    // 诊断设施不可用时仍返回自持错误, 避免递归调用日志系统.
    static Physara::Core::DiagnosticFailure MakeFailure(
        Physara::Core::DiagnosticError reason, std::string_view message,
        std::source_location source = std::source_location::current()) noexcept
    {
        return {reason, {Physara::Core::BoundedText(message), std::nullopt, source}};
    }
}

namespace Physara::Core
{
    // 隔离日志后端, 将环, 计数与同步设施固定在同一 owner 下.
    struct Diagnostics::Impl
    {
        // 同一 mutex 保护环与统计, 因而成功入环和淘汰计数是一次发布; origin 创建后只读.
        std::chrono::steady_clock::time_point origin = std::chrono::steady_clock::now();
        mutable std::mutex mutex;
        DiagnosticStats stats;
        spdlog::details::circular_q<DiagnosticRecord> records{DiagnosticCapacity};
    };

    Diagnostics::Diagnostics(std::unique_ptr<Impl> impl) noexcept : m_Impl(std::move(impl))
    {
    }

    Diagnostics::~Diagnostics() = default;

    Diagnostics::CreateResult Diagnostics::Create() noexcept
    {
        try
        {
            return std::unique_ptr<Diagnostics>(new Diagnostics(std::make_unique<Impl>()));
        }
        catch (const std::bad_alloc &)
        {
            return MakeFailure(DiagnosticError::OutOfMemory, "Diagnostics allocation failed");
        }
        catch (const std::exception &error)
        {
            return MakeFailure(DiagnosticError::BackendFailure, error.what());
        }
        catch (...)
        {
            return MakeFailure(DiagnosticError::BackendFailure, "Unknown diagnostics initialization failure");
        }
    }

    bool Diagnostics::Write(Severity severity, std::string_view message, std::source_location source,
                            DiagnosticEvent event, std::uint64_t ticket) noexcept
    {
        try
        {
            std::scoped_lock lock(m_Impl->mutex);
            const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_Impl->origin);
            const auto payload = BuildPayload(seconds.count(), message, source);
            bool writeFailed = severity > Severity::Critical;
            try
            {
                if (!writeFailed)
                {
                    m_Impl->records.push_back({severity, payload, event, ticket});
                }
            }
            catch (...)
            {
                writeFailed = true;
            }
            auto &stats = m_Impl->stats;
            // 只有成功入环才推进保留/淘汰统计; 损失计数饱和, 避免长期运行后回绕.
            if (writeFailed)
            {
                if (stats.writeFailed != std::numeric_limits<std::uint64_t>::max())
                {
                    ++stats.writeFailed;
                }
                return false;
            }
            if (stats.retained < DiagnosticCapacity)
            {
                ++stats.retained;
            }
            else if (stats.evicted != std::numeric_limits<std::uint64_t>::max())
            {
                ++stats.evicted;
            }
            if (payload.WasTruncated() && stats.truncated != std::numeric_limits<std::uint64_t>::max())
            {
                ++stats.truncated;
            }
            return true;
        }
        catch (...)
        {
            // 互斥量自身失败时无法安全访问计数, false 仍是可观察失败.
            return false;
        }
    }

    DiagnosticStats Diagnostics::GetStats() const
    {
        std::scoped_lock lock(m_Impl->mutex);
        return m_Impl->stats;
    }

    Diagnostics::SnapshotResult Diagnostics::ReadRecent(std::size_t limit) const noexcept
    {
        try
        {
            std::scoped_lock lock(m_Impl->mutex);
            // Debug STL 的默认构造和移动可能在 noexcept 内分配代理.
            // 使用可抛出的 count 构造, 返回时原位复制到结果, 保证 bad_alloc 在此边界捕获.
            DiagnosticSnapshot snapshot{m_Impl->stats, std::vector<DiagnosticRecord>(0)};
            const auto count = std::min(limit, snapshot.stats.retained);
            if (count > 0)
            {
                snapshot.records.reserve(count);
                const auto first = m_Impl->records.size() - count;
                for (std::size_t index = first; index < m_Impl->records.size(); ++index)
                {
                    snapshot.records.push_back(m_Impl->records.at(index));
                }
            }
            return SnapshotResult(std::in_place_type<DiagnosticSnapshot>, snapshot);
        }
        catch (const std::bad_alloc &)
        {
            return MakeFailure(DiagnosticError::OutOfMemory, "Diagnostic snapshot allocation failed");
        }
        catch (const std::exception &error)
        {
            return MakeFailure(DiagnosticError::BackendFailure, error.what());
        }
        catch (...)
        {
            return MakeFailure(DiagnosticError::BackendFailure, "Unknown diagnostic snapshot failure");
        }
    }

}
