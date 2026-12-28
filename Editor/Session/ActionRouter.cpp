#include "ActionRouter.hpp"

#include <variant>

/// @file
/// @brief 基于平台值合同集中解释失效边沿和业务优先级, 供会话和工作区共同使用.

namespace Physara::Editor::Detail
{
    InputOwner ResolveInputOwner(const InputClaims &claims, const Platform::InputEvent &event) noexcept
    {
        // 先区分键盘和指针通道, 避免把字符或窗口事实当成业务动作触发.
        const bool keyboard = std::holds_alternative<Platform::KeyEvent>(event);
        const bool pointer = std::holds_alternative<Platform::MouseButtonEvent>(event) ||
                             std::holds_alternative<Platform::ScrollEvent>(event) ||
                             std::holds_alternative<Platform::CursorPositionEvent>(event);
        if (!keyboard && !pointer)
        {
            return InputOwner::None;
        }
        // 优先交给本通道的 UI 占用者, 然后依次检查活动 Gizmo 和宿主已生效的捕获.
        const bool ui = keyboard ? claims.uiKeyboard : claims.uiPointer;
        if (claims.blockingPopup || ui)
        {
            return InputOwner::Ui;
        }
        if (claims.gizmoActive)
        {
            return InputOwner::Gizmo;
        }
        if (claims.cursorMode == Platform::CursorMode::Relative)
        {
            return InputOwner::Camera;
        }
        // 未占用的按键由工作区匹配动作, 未占用的指针仅在视口内容命中时有归属.
        if (keyboard)
        {
            return InputOwner::Workspace;
        }
        return claims.viewportHit ? InputOwner::Viewport : InputOwner::None;
    }

    // 有效批次先记录 UI 消费的首次按下和所有释放. Repeat 不建立新归属.
    // 丢弃批次仍要核对旧占用. 失焦会让宿主释放持续键, 单独出现零像素事件则可能保留按住状态.
    void FlyKeyClaims::Observe(std::span<const Platform::InputEvent> events, const Platform::InputSnapshot &state,
                               bool discard, bool ui) noexcept
    {
        if (discard)
        {
            // 失效边沿不认领新按键. 只保留确实持续到批末的旧占用, 同批先松再按也已经结束前一次按住.
            const auto continued = [&](Platform::Key key)
            {
                const auto button = state.KeyState(key);
                return button.down && !button.released;
            };
            m_Forward = m_Forward && continued(Platform::Key::W);
            m_Up = m_Up && continued(Platform::Key::E);
            return;
        }
        for (const auto &event : events)
        {
            const auto *key = std::get_if<Platform::KeyEvent>(&event);
            if (!key || key->action == Platform::KeyAction::Repeat)
            {
                continue;
            }
            const bool held = ui && key->action == Platform::KeyAction::Press;
            if (key->key == Platform::Key::W)
            {
                m_Forward = held;
            }
            else if (key->key == Platform::Key::E)
            {
                m_Up = held;
            }
        }
    }

    void FlyKeyClaims::ClaimTool(Platform::Key key, std::span<const Platform::InputEvent> remaining) noexcept
    {
        if (key != Platform::Key::W && key != Platform::Key::E)
        {
            return;
        }
        // 本次 Press 后可能先释放, 再进入飞行并重按. 后一段持续输入仍属于导航.
        for (const auto &event : remaining)
        {
            const auto *next = std::get_if<Platform::KeyEvent>(&event);
            if (next && next->key == key && next->action == Platform::KeyAction::Release)
            {
                return;
            }
        }
        (key == Platform::Key::W ? m_Forward : m_Up) = true;
    }

    // 导航从持续状态计算位移. 仅屏蔽借给导航的副本, 保留原始按键及有序事件.
    Platform::HostFrameInput FlyKeyClaims::ForNavigation(Platform::HostFrameInput input) const noexcept
    {
        if (m_Forward)
        {
            input.state.keys[static_cast<std::size_t>(Platform::Key::W) - 1].down = false;
        }
        if (m_Up)
        {
            input.state.keys[static_cast<std::size_t>(Platform::Key::E) - 1].down = false;
        }
        return input;
    }

    bool InterruptsInput(const Platform::InputEvent &event) noexcept
    {
        if (const auto *focus = std::get_if<Platform::FocusEvent>(&event))
        {
            return !focus->focused;
        }
        if (const auto *iconify = std::get_if<Platform::IconifyEvent>(&event))
        {
            return iconify->iconified;
        }
        if (const auto *size = std::get_if<Platform::FramebufferSizeEvent>(&event))
        {
            return size->size.width == 0 || size->size.height == 0;
        }
        return false;
    }
}
