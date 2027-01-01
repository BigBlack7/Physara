#pragma once

/// @file
/// @brief 在模型作业的只读输入和解码结果仍同时可用时生成刷新依据.

#include "GltfDocument.hpp"

#include <Asset/ModelAsset.hpp>
#include <Core/ResourceIO.hpp>

namespace Physara::Asset::Gltf
{
    /// @brief 在 worker 上补写原描述, 刷新比较和解码结果的摘要, 保留已有的 sourceVersion.
    /// @pre source, root 和已完成几何与图像解码的 record 来自同一作业. 返回后不保留输入借用.
    /// @param limit 按字节限制紧凑文本及辅助表. 额度不足可缺少 refresh 或其中的 mapping.
    /// @note 取消或计算摘要失败时可能已写入部分字段, 导入入口须丢弃整个未发布候选.
    void CollectRefreshEvidence(ModelRecord &record, const Core::ResourceBytes &source, const Json &root,
                                std::size_t limit, std::stop_token stop);
}
