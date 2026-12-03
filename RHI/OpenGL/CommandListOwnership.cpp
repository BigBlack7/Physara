#include "CommandList.hpp"

/// @file
/// @brief 将本次执行对象和实际复合强引用接到原物理包, 不建立全局对象注册表或第二份完成队列.

#include <cassert>
#include <new>
#include <utility>

#include "InputLayout.hpp"
#include "Pipeline.hpp"
#include "Queries.hpp"

namespace Physara::RHI::OpenGL
{
    bool OpenGLCommandList::HasExternalGraphOwners(Resource &resource, unsigned long poolHolds) noexcept
    {
        const InternalOwnership *owners = nullptr;
        const OpenGLDevice *device = nullptr;
        if (auto *texture = dynamic_cast<OpenGLTexture *>(&resource))
        {
            owners = &texture->m_InternalOwners;
            device = texture->Owner();
        }
        else if (auto *buffer = dynamic_cast<OpenGLBuffer *>(&resource))
        {
            owners = &buffer->m_InternalOwners;
            device = buffer->Owner();
        }
        // 先扣除池本身, 直接包引用和已登记的父对象边. 仍有余量就已有独立持有者.
        if (!owners || resource.GetRefCount() > poolHolds + owners->packetHolds + owners->dependencyHolds)
        {
            return true;
        }
        if (owners->dependencyHolds == 0)
        {
            return false;
        }

        // FBO 和 BindingSet 的子引用可被多个包共享. 父对象仍有外部 owner 时, 这组边在退休后仍存在.
        // 当前能直接持有 Texture/Buffer 的复合包对象自身没有上游包依赖边.
        for (const auto &packet : device->m_Packets)
        {
            if (!packet)
            {
                continue;
            }
            for (const auto &lease : packet->resources)
            {
                if (lease.HoldsDependency(*owners) && !lease.OnlyInternalOwners())
                {
                    return true;
                }
            }
        }
        return false;
    }

    // 将已验证对象的实际强引用树接入包账目, CPU 准备失败可以留下额外 lease, 不发出本次原生操作.
    InternalOwnership *OpenGLCommandList::RetainResource(Resource *resource, bool optional)
    {
        // 本包已保活的根不再展开; 依赖记录描述父对象已有的强引用边, 不增加第二组子引用.
        for (const auto &lease : m_Packet->resources)
        {
            if (lease.Get() == resource)
            {
                return lease.Owners();
            }
        }
        try
        {
            InternalOwnership *owners = nullptr;
            std::vector<InternalOwnership *> dependencies(0);
            // 先取得子对象 lease, 再发布父对象 lease; 失败留下的准备也由原包统一退休.
            const auto add = [&](Resource *child)
            {
                if (child == nullptr)
                {
                    return true;
                }
                auto *childOwners = RetainResource(child);
                if (!childOwners)
                {
                    return false;
                }
                dependencies.push_back(childOwners);
                return true;
            };
            if (auto *buffer = dynamic_cast<OpenGLBuffer *>(resource))
            {
                owners = &buffer->m_InternalOwners;
            }
            else if (auto *texture = dynamic_cast<OpenGLTexture *>(resource))
            {
                owners = &texture->m_InternalOwners;
            }
            else if (auto *sampler = dynamic_cast<OpenGLSampler *>(resource))
            {
                owners = &sampler->m_InternalOwners;
            }
            else if (auto *timer = dynamic_cast<OpenGLTimerQuery *>(resource))
            {
                // Timer 是叶对象, 名字由 wrapper 的删除节点管理, 不增加另一份原生寿命队列.
                owners = &timer->m_InternalOwners;
            }
            else if (auto *shader = dynamic_cast<OpenGLShader *>(resource))
            {
                owners = &shader->m_InternalOwners;
            }
            else if (auto *layout = dynamic_cast<OpenGLBindingLayout *>(resource))
            {
                owners = &layout->m_InternalOwners;
            }
            else if (auto *input = dynamic_cast<OpenGLInputLayout *>(resource))
            {
                owners = &input->m_InternalOwners;
            }
            else if (auto *set = dynamic_cast<OpenGLBindingSet *>(resource))
            {
                owners = &set->m_InternalOwners;
                if (!add(set->m_Layout))
                {
                    return nullptr;
                }
                for (const auto &item : set->m_Resources)
                {
                    if (!add(item))
                    {
                        return nullptr;
                    }
                }
            }
            else if (auto *framebuffer = dynamic_cast<OpenGLFramebuffer *>(resource))
            {
                owners = &framebuffer->m_InternalOwners;
                for (const auto &attachmentTexture : framebuffer->m_Textures)
                {
                    if (!add(attachmentTexture))
                    {
                        return nullptr;
                    }
                }
            }
            else if (auto *pipeline = dynamic_cast<OpenGLGraphicsPipeline *>(resource))
            {
                owners = &pipeline->m_InternalOwners;
                const auto &desc = pipeline->GetDesc();
                if (!add(desc.VS) || !add(desc.PS) || !add(desc.inputLayout))
                {
                    return nullptr;
                }
                for (const auto &bindingLayout : desc.bindingLayouts)
                {
                    if (!add(bindingLayout))
                    {
                        return nullptr;
                    }
                }
            }
            else if (auto *compute = dynamic_cast<OpenGLComputePipeline *>(resource))
            {
                // CS 的 Program 通过自己的 Pipeline 持有 Shader 和布局, 同图形 Pipeline 一起进入包的退休计数.
                owners = &compute->m_InternalOwners;
                const auto &desc = compute->GetDesc();
                if (!add(desc.CS))
                {
                    return nullptr;
                }
                for (const auto &bindingLayout : desc.bindingLayouts)
                {
                    if (!add(bindingLayout))
                    {
                        return nullptr;
                    }
                }
            }
            // 所有入口及复合子对象已由创建/候选边界确认实际实现, 不再重复解析描述.
            assert(owners != nullptr);
            if (optional ? m_Packet->optionalTimerLeases == TimerNameLimit / 2 :
                           m_Packet->RequiredLeaseCount() == UploadItemLimit)
            {
                if (!optional)
                {
                    m_Device->ReportBudget("RetainExecutionResource", 1, UploadItemLimit, UploadItemLimit);
                }
                return nullptr;
            }
            // 保留边的重数, 同一子对象被父对象多个字段持有时也须逐边计账.
            m_Packet->resources.emplace_back(*m_Device, resource, *owners, std::move(dependencies));
            // 取得强引用后才从普通额度中扣除这个可选项. 同包重复使用会在入口命中已有引用.
            if (optional)
            {
                ++m_Packet->optionalTimerLeases;
            }
            return owners;
        }
        catch (const std::bad_alloc &)
        {
            if (!optional)
            {
                m_Device->Report("RetainExecutionResource", "CPU allocation failed before native operation");
            }
            return nullptr;
        }
    }
} // namespace Physara::RHI::OpenGL
