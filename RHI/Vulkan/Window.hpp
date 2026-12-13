#pragma once

/// @file
/// @brief 窗口宿主与 Vulkan 后端的私有交接. 纹理引用, 录制授权和提交同步各有独立寿命.
/// 宿主还可在设备线程查询上传容量, 操作计数和完成前缀. 这些入口均不取得图像.

#include "../Vulkan.hpp"
#include "../GraphicsStatistics.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 由窗口宿主按实际图像下标建立非拥有包装. 纹理保活资源设备, 图像仍归交换链.
    /// @pre 宿主已确认活动取得与代号. images 和 extent 来自该设备与 surface 的同一代,
    /// 图像采用约定的单层 sRGB 颜色附件及双向传输用途. 入口不从裸句柄推断这些事实.
    /// @return 失败不转移取得责任. 成功时宿主保留本代根引用, 销毁交换链前收回全部借用.
    [[nodiscard]] Result<TextureHandle> BorrowWindowImage(Device &owner, const CreatedDevice &created,
        std::span<const VkImage> images, std::uint32_t index, VkExtent2D extent);

    /// @brief Pending 表示其它包仍占用额度. ExceedsLimit 表示即使清空其它占用, 当前方案仍无法容纳.
    enum class UploadAdmission { Ready, Pending, ExceedsLimit, InvalidState };
    /// @brief 按纹理再缓冲的顺序试排新物理包. 只读当前占用, 不轮询或预留空间.
    /// @pre device 为当前宿主的直接设备. 附加表分别给出单纹素字节数及源地址与目标偏移的字对齐条件.
    /// 空表分别按单字节纹素和字对齐缓冲估算. 非空表必须与对应的写入序列等长.
    [[nodiscard]] UploadAdmission CheckUploadCapacity(Device &device, size_t chunkSize,
        std::span<const size_t> textures, std::span<const size_t> buffers, std::span<const uint8_t> texels,
        std::span<const uint8_t> aligned) noexcept;
    /// @brief 仅在所属线程读取直接设备. 上传块按当前占用和历史峰值统计, 操作计数可在同设备上取差.
    [[nodiscard]] GraphicsUploadStorage ReadUploadStorage(Device &device) noexcept;
    [[nodiscard]] GraphicsOperationCounts ReadGraphicsCounts(Device &device) noexcept;

    /// @brief 一次提交所借的原生同步对象和写回结果. available 由取得发出, finished 留给原图像的呈现.
    /// timeline 和 value 归宿主, fence 覆盖整笔提交. RHI 自有时间线另行推进.
    struct WindowSubmission
    {
        VkSemaphore available{};
        VkSemaphore finished{};
        VkSemaphore timeline{};
        uint64_t value{};
        VkFence fence{};
        VkResult result = VK_NOT_READY; ///< 尚未到达原生提交时保持原值.
        uint64_t accepted{}; ///< 队列真实接受的 RHI 票据, 不等于业务成功.
    };

    /// @brief 将活动取得交付给刚打开的物理录制. 返回零表示未授予访问.
    /// @pre commands 由同一验证设备的即时 Graphics 列表借出, target 对应宿主当前取得.
    /// @return 非零值标识本次物理录制, 须在准备及提交时配对, 不可当作接受票据.
    [[nodiscard]] uint64_t AuthorizeWindow(CommandList *commands, Texture &target, uint64_t acquisition);
    /// @brief 归还或提交后撤权, 不改变已经接受的布局或在途引用.
    void RevokeWindow(Texture &target) noexcept;
    /// @brief 核对关闭后的录制仍指向相同取得. 提交颜色须有整幅清除和 Present 出口, 首读顺序在录制时检查.
    /// @note requireColor 为 false 仅供丢弃录制的准备检查. 本入口不消费同步对象.
    [[nodiscard]] bool WindowReady(CommandList *commands, Texture &target, uint64_t acquisition,
                                   uint64_t recording, bool requireColor = true);
    /// @brief 在原验证设备入口同步提交已核对的窗口列表. 家族和同步对象由宿主保证匹配.
    /// @pre native 是从 list 借出的同一份已核对录制. 只在此次调用栈内借用 sync.
    /// @return 验证设备的返回值. 宿主同时核对 sync 的原生结果及诊断, 据此决定能否发布业务票据.
    [[nodiscard]] uint64_t ExecuteWindow(Device &device, CommandList &list, CommandList &native,
                                         WindowSubmission &sync);

    /// @brief 仅读取最近一次真实完成观察. 由宿主在设备线程调用.
    [[nodiscard]] uint64_t CompletedGraphics(Device &owner) noexcept;
    /// @brief 读取窗口包装的已接受入口. 未有历史时返回 Common, 已有历史时返回 Present. 两者都要求重新定义颜色.
    [[nodiscard]] ResourceStates WindowEntry(Texture &target) noexcept;

    /// @brief 封住创建和新借用, 保留释放路径. 仅宿主确实收到 DEVICE_LOST 时传入该结果.
    /// @pre 停机和收拢均由宿主串行调用, owner 必须是 CreateResourceDevice 返回的直接设备.
    void StopResources(Device &owner, VkResult reason = VK_SUCCESS) noexcept;
    /// @brief 查询任一侧已确认的 DEVICE_LOST. 普通停机仍须按可用设备履行原有的提交与呈现责任.
    [[nodiscard]] bool ResourcesLost(const Device &owner) noexcept;

    /// @brief 新工作停止后收拢通用命令批次. 失败时宿主保留队列和设备以便重试.
    /// @pre owner 为宿主保留的直接设备. 失效时只解除安全销毁所需的占用, 不发布有效读回.
    /// @param failure 每次调用先清空. 非超时的原生错误随本次调用交回, 宿主须在重试前保存首因.
    [[nodiscard]] bool DrainResources(Device &owner, Issue &failure) noexcept;
}
