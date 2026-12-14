#include "GraphicsAdapter.hpp"

/// @file
/// @brief Windows 窗口的硬件优先级与进程显存观察.
/// 启动时在同一 DXGI 快照中关联原始编号, 硬件类别和系统偏好. 枚举结束即释放接口.
/// 采样结算时按实际设备重新查找适配器, 不沿用可能已经变化的枚举下标.

#include <algorithm>
#include <bit>
#include <charconv>
#include <memory>
#include <type_traits>
#include <utility>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <dxgi1_6.h>
#include <dxcore.h>
#include <wrl/client.h>

namespace Physara::Platform::Detail
{
    using Microsoft::WRL::ComPtr;

    /// @brief 把失败接口的静态名称和有符号 HRESULT 一起留给宿主, 无需再读线程错误码.
    static AdapterIssue QueryFailure(const char *operation, HRESULT result) noexcept
    {
        return {operation, Core::NativeErrorCode{Core::NativeErrorDomain::HResult, result}};
    }

    /// @brief 通过同一 LUID 向 DXCore 查询集成属性. 只有明确的非硬件才排除, 查询失败保留 Unknown.
    static bool IncludeAdapter(IDXCoreAdapterFactory &factory, const LUID &id, AdapterCandidate &candidate)
    {
        ComPtr<IDXCoreAdapter> adapter;
        bool hardware = false;
        bool integrated = false;
        if (const auto result = factory.GetAdapterByLuid(id, adapter.GetAddressOf()); FAILED(result))
        {
            candidate.classification = QueryFailure("DXCore.GetAdapterByLuid", result);
        }
        else if (const auto status = adapter->GetProperty(DXCoreAdapterProperty::IsHardware, &hardware); FAILED(status))
        {
            candidate.classification = QueryFailure("DXCore.IsHardware", status);
        }
        else if (!hardware)
        {
            return false;
        }
        else if (const auto query = adapter->GetProperty(DXCoreAdapterProperty::IsIntegrated, &integrated); FAILED(query))
        {
            candidate.classification = QueryFailure("DXCore.IsIntegrated", query);
        }
        else
        {
            candidate.kind = integrated ? AdapterKind::Integrated : AdapterKind::Discrete;
        }
        return true;
    }

    /// @brief 把系统描述复制为不含终止符的 UTF-8. 空描述或转换失败时没有可匹配的名称.
    static std::string AdapterName(const DXGI_ADAPTER_DESC1 &desc)
    {
        char utf8[sizeof(desc.Description) * 2]{};
        const auto size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, desc.Description, -1, utf8,
                                              static_cast<int>(sizeof(utf8)), nullptr, nullptr);
        return size > 1 ? std::string(utf8, size - 1) : std::string{};
    }

    std::variant<std::vector<AdapterCandidate>, AdapterIssue> EnumerateHardware()
    {
        ComPtr<IDXGIFactory1> factory;
        if (const auto result = CreateDXGIFactory1(IID_PPV_ARGS(&factory)); FAILED(result))
        {
            return QueryFailure("CreateDXGIFactory1", result);
        }
        // 在不提供 DXCore 的系统仍允许 Vulkan 用自身的设备类型. 工厂先于 DLL 释放.
        using Module = std::unique_ptr<std::remove_pointer_t<HMODULE>, decltype(&FreeLibrary)>;
        Module library(LoadLibraryExW(L"dxcore.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), &FreeLibrary);
        ComPtr<IDXCoreAdapterFactory> core;
        AdapterIssue unavailable;
        if (!library)
        {
            unavailable = {"LoadLibraryExW(dxcore.dll)", Core::NativeErrorCode{
                Core::NativeErrorDomain::Win32, GetLastError()}};
        }
        else
        {
            using Create = HRESULT(WINAPI *)(REFIID, void **);
            const auto create = std::bit_cast<Create>(GetProcAddress(library.get(), "DXCoreCreateAdapterFactory"));
            if (!create)
            {
                unavailable = {"GetProcAddress(DXCoreCreateAdapterFactory)", Core::NativeErrorCode{
                    Core::NativeErrorDomain::Win32, GetLastError()}};
            }
            else if (const auto result = create(IID_PPV_ARGS(&core)); FAILED(result))
            {
                unavailable = QueryFailure("DXCoreCreateAdapterFactory", result);
            }
        }

        // 按原顺序建表. 只有 NOT_FOUND 表示枚举结束, 不能让中途失败的前缀冒充完整清单.
        std::vector<AdapterCandidate> devices;
        for (UINT index = 0;; ++index)
        {
            ComPtr<IDXGIAdapter1> adapter;
            const auto result = factory->EnumAdapters1(index, &adapter);
            if (result == DXGI_ERROR_NOT_FOUND)
            {
                break;
            }
            if (FAILED(result))
            {
                return QueryFailure("DXGI.EnumAdapters1", result);
            }
            DXGI_ADAPTER_DESC1 desc{};
            if (const auto status = adapter->GetDesc1(&desc); FAILED(status))
            {
                return QueryFailure("DXGI.GetDesc1", status);
            }
            if (desc.Flags & (DXGI_ADAPTER_FLAG_SOFTWARE | DXGI_ADAPTER_FLAG_REMOTE))
            {
                continue;
            }
            AdapterCandidate candidate{index, AdapterKind::Unknown, std::bit_cast<std::uint64_t>(desc.AdapterLuid),
                                       0, {}, AdapterName(desc), unavailable};
            // 工厂不可用时每项沿用工厂的失败原因. 单个属性读失败则只影响这一项的分类.
            if (!core || IncludeAdapter(*core.Get(), desc.AdapterLuid, candidate))
            {
                devices.push_back(std::move(candidate));
            }
        }

        // 偏好列表只提供名次. 用同一工厂的 LUID 对回原表, 由 OrderHardware 按组处理缺项.
        ComPtr<IDXGIFactory6> ranked;
        if (SUCCEEDED(factory.As(&ranked)))
        {
            for (UINT i = 0;; ++i)
            {
                ComPtr<IDXGIAdapter1> candidate;
                DXGI_ADAPTER_DESC1 desc{};
                if (FAILED(ranked->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                             IID_PPV_ARGS(&candidate))) ||
                    FAILED(candidate->GetDesc1(&desc)))
                {
                    break;
                }
                for (auto &entry : devices)
                {
                    if (entry.luid == std::bit_cast<std::uint64_t>(desc.AdapterLuid))
                    {
                        entry.rank = i;
                    }
                }
            }
        }
        // 两次枚举之间的设备变化可能同时影响候选集合和名次.
        if (!factory->IsCurrent())
        {
            return AdapterIssue{"DXGI.IsCurrent returned a stale inventory"};
        }
        return devices;
    }

    void OrderHardware(std::vector<AdapterCandidate> &devices)
    {
        // 缺少排名时整组沿用原顺序, 避免部分可比的比较器破坏严格弱序.
        for (const auto kind : {AdapterKind::Discrete, AdapterKind::Integrated})
        {
            const bool incomplete = std::ranges::any_of(devices, [kind](const auto &entry)
            {
                return entry.kind == kind && !entry.rank;
            });
            if (incomplete)
            {
                for (auto &entry : devices)
                {
                    if (entry.kind == kind)
                    {
                        entry.rank.reset();
                    }
                }
            }
        }
        std::stable_sort(devices.begin(), devices.end(), [](const auto &left, const auto &right)
        {
            if (left.kind != right.kind)
            {
                return left.kind == AdapterKind::Discrete ||
                    (left.kind == AdapterKind::Integrated && right.kind == AdapterKind::Unknown);
            }
            return left.kind != AdapterKind::Unknown && left.rank < right.rank;
        });
    }

    const AdapterCandidate *UnresolvedPreference(std::span<const AdapterCandidate> ordered) noexcept
    {
        const AdapterCandidate *unranked = nullptr;
        for (const auto &entry : ordered)
        {
            if (entry.kind != AdapterKind::Unknown)
            {
                continue;
            }
            // 未分类项可能是独显. 它总能排在核显前, 同为独显时才比较系统偏好和原始编号.
            const auto &target = ordered.front();
            if (target.kind != AdapterKind::Discrete)
            {
                return &entry;
            }
            if (target.rank && !entry.rank)
            {
                // 暂存这一项. 它即使在原序中靠后, 也可能使另一张原序靠前的独显取代首选.
                unranked = &entry;
                continue;
            }
            // 已知独显组缺排名时按原序. 两项同一名次也由原序决定谁先尝试.
            if (!target.rank || entry.rank == target.rank)
            {
                if (entry.index < target.index)
                {
                    return &entry;
                }
            }
            else if (entry.rank < target.rank)
            {
                return &entry;
            }
        }
        // 无名次项若是独显, 整组恢复原序. 另一项即使排名靠后且类别未知, 也可能凭更小的原编号成为首选.
        if (unranked && std::ranges::any_of(ordered, [&](const AdapterCandidate &entry)
            { return entry.kind != AdapterKind::Integrated && entry.index < ordered.front().index; }))
        {
            return unranked;
        }
        return nullptr;
    }

    AdapterSelection Selection(const std::vector<AdapterCandidate> &devices, std::size_t position) noexcept
    {
        const auto &selected = devices[position];
        return {selected.kind, selected.luid, selected.nodeMask, devices.front().index, selected.index,
                static_cast<std::uint32_t>(position + 1), selected.rank.has_value()};
    }

    void AppendAdapterValue(Core::BoundedText &text, std::string_view label, std::uint64_t value) noexcept
    {
        char buffer[24];
        const auto end = std::to_chars(buffer, buffer + sizeof(buffer), value).ptr;
        text.Append(label);
        text.Append({buffer, static_cast<std::size_t>(end - buffer)});
    }

    Core::BoundedText DescribeSelection(const AdapterSelection &selection) noexcept
    {
        Core::BoundedText result("GPU ");
        result.Append(selection.kind == AdapterKind::Discrete ? "discrete" : "integrated");
        result.Append(selection.performanceOrder ? " order=high-performance" : " order=enumeration");
        AppendAdapterValue(result, " preferred=", selection.preferred);
        AppendAdapterValue(result, " selected=", selection.selected);
        AppendAdapterValue(result, " attempt=", selection.attempt);
        if (selection.luid)
        {
            AppendAdapterValue(result, " luid=", *selection.luid);
            AppendAdapterValue(result, " nodes=", selection.nodeMask);
        }
        if (selection.matchedByName)
        {
            result.Append(" via=unique-hardware-name");
        }
        if (selection.attempt > 1)
        {
            result.Append(" fallback=earlier-candidates-rejected");
        }
        else if (selection.kind == AdapterKind::Integrated)
        {
            result.Append(" fallback=no-discrete-candidate");
        }
        return result;
    }
}

namespace Physara::Platform
{
    AdapterMemory QueryAdapterMemory(const AdapterSelection &selection) noexcept
    {
        const auto unavailable = [](const char *reason)
        {
            return AdapterMemory{{0, 0, reason}, {0, 0, reason}};
        };
        // 节点掩码只有一位时才能转为 DXGI 的单个节点下标. 名称匹配不能补出节点 0.
        if (!selection.luid || !std::has_single_bit(selection.nodeMask))
        {
            return unavailable("no unique adapter node");
        }
        Detail::ComPtr<IDXGIFactory4> factory;
        Detail::ComPtr<IDXGIAdapter3> adapter;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
            FAILED(factory->EnumAdapterByLuid(std::bit_cast<LUID>(*selection.luid), IID_PPV_ARGS(&adapter))))
        {
            return unavailable("adapter memory interface unavailable");
        }
        // 两个内存段独立查询, 单项失败不抹去另一项的有效读数. usage 和 budget 均为字节.
        const auto query = [&](DXGI_MEMORY_SEGMENT_GROUP group)
        {
            DXGI_QUERY_VIDEO_MEMORY_INFO value{};
            const UINT node = static_cast<UINT>(std::countr_zero(selection.nodeMask));
            if (FAILED(adapter->QueryVideoMemoryInfo(node, group, &value)))
            {
                return AdapterMemoryGroup{0, 0, "QueryVideoMemoryInfo failed"};
            }
            return AdapterMemoryGroup{value.CurrentUsage, value.Budget, nullptr};
        };
        return {query(DXGI_MEMORY_SEGMENT_GROUP_LOCAL), query(DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL)};
    }
}
