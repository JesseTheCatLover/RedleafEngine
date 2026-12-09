//  Copyright 2025 JesseTheCatLover. All Rights Reserved.

#include "GLFWInputBackend.h"
#include "Rendering/Surfaces/GLFWWindow.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <unordered_map>

#include "GLFWInputMapping.h"
#include "Rendering/IPlatformWindow.h"
#include "Rendering/IPlatformCursor.h"

namespace
{
    std::unordered_map<GLFWwindow*, GLFWInputBackend*> s_WindowToBackend;
    FRawInputModifiers MakeModifiers(int mods)
    {
        FRawInputModifiers modifiers{};

        modifiers.shift = (mods & GLFW_MOD_SHIFT) != 0;
        modifiers.control = (mods & GLFW_MOD_CONTROL) != 0;
        modifiers.alt = (mods & GLFW_MOD_ALT) != 0;
        modifiers.super = (mods & GLFW_MOD_SUPER) != 0;

#ifdef GLFW_MOD_CAPS_LOCK
        modifiers.capsLock = (mods & GLFW_MOD_CAPS_LOCK) != 0;
#endif

#ifdef GLFW_MOD_NUM_LOCK
        modifiers.numLock = (mods & GLFW_MOD_NUM_LOCK) != 0;
#endif

        return modifiers;
    }

    bool IsGlfwKeyDown(GLFWwindow* window, int key)
    {
        return glfwGetKey(window, key) == GLFW_PRESS;
    }

    FRawInputModifiers GetCurrentModifiers(GLFWwindow* window)
    {
        FRawInputModifiers modifiers{};

        modifiers.shift = IsGlfwKeyDown(window, GLFW_KEY_LEFT_SHIFT) ||
                          IsGlfwKeyDown(window, GLFW_KEY_RIGHT_SHIFT);

        modifiers.control = IsGlfwKeyDown(window, GLFW_KEY_LEFT_CONTROL) ||
                            IsGlfwKeyDown(window, GLFW_KEY_RIGHT_CONTROL);

        modifiers.alt = IsGlfwKeyDown(window, GLFW_KEY_LEFT_ALT) ||
                        IsGlfwKeyDown(window, GLFW_KEY_RIGHT_ALT);

        modifiers.super = IsGlfwKeyDown(window, GLFW_KEY_LEFT_SUPER) ||
                          IsGlfwKeyDown(window, GLFW_KEY_RIGHT_SUPER);

        return modifiers;
    }

}

GLFWInputBackend::GLFWInputBackend(GLFWwindow* window)
    : m_Window(window)
{
    // GLFWWindow stores itself in the native window user pointer.
    // Resolve the platform abstraction here as well as through SetTargetWindow(),
    // so the backend can use native cursor capabilities from its initial window.
    if (m_Window)
    {
        auto* owner = static_cast<GLFWWindow*>(glfwGetWindowUserPointer(m_Window));
        m_PlatformWindow = owner;
        m_CursorService = owner ? owner->m_CursorController : nullptr;
        s_WindowToBackend[m_Window] = this;
    }

    RegisterCallbacks();

    // Initialize last mouse position.
    if (m_Window)
        glfwGetCursorPos(m_Window, &m_LastMouseX, &m_LastMouseY);
}

GLFWInputBackend::~GLFWInputBackend()
{
    // m_PlatformWindow and m_CursorService are borrowed from the surface and may already have
    // been destroyed during engine shutdown.
    // Do not dereference either pointer here.
    if (!m_Window)
        return;

    const auto it = s_WindowToBackend.find(m_Window);
    if (it != s_WindowToBackend.end() && it->second == this)
        s_WindowToBackend.erase(it);
}

void GLFWInputBackend::SetTargetWindow(IPlatformWindow* platformWindow)
{
    if (!platformWindow)
    {
        if (m_Window)
        {
            const auto it = s_WindowToBackend.find(m_Window);
            if (it != s_WindowToBackend.end() && it->second == this)
                s_WindowToBackend.erase(it);
        }

        m_PlatformWindow = nullptr;
        m_CursorService = nullptr;
        m_Window = nullptr;
        m_bHasPendingCursorWarpCallback = false;
        m_PendingEvents.clear();
        return;
    }

    GLFWwindow* newRawWindow = static_cast<GLFWwindow*>(platformWindow->GetNativeHandle());
    if (!newRawWindow)
        return;

    if (m_Window && m_Window != newRawWindow)
    {
        const auto it = s_WindowToBackend.find(m_Window);
        if (it != s_WindowToBackend.end() && it->second == this)
            s_WindowToBackend.erase(it);
    }

    m_PlatformWindow = platformWindow;
    m_Window = newRawWindow;

    auto* owner = static_cast<GLFWWindow*>(glfwGetWindowUserPointer(m_Window));
    m_CursorService = owner ? owner->m_CursorController : nullptr;

    s_WindowToBackend[m_Window] = this;
    RegisterCallbacks();

    glfwGetCursorPos(m_Window, &m_LastMouseX, &m_LastMouseY);
    m_bHasPendingCursorWarpCallback = false;
    m_PendingEvents.clear();
}

void GLFWInputBackend::RegisterCallbacks()
{
    if (!m_Window)
        return;

    glfwSetKeyCallback(m_Window, &GLFWInputBackend::KeyCallback);
    glfwSetMouseButtonCallback(m_Window, &GLFWInputBackend::MouseButtonCallback);
    glfwSetScrollCallback(m_Window, &GLFWInputBackend::ScrollCallback);
    glfwSetCursorPosCallback(m_Window, &GLFWInputBackend::CursorPosCallback);
    glfwSetCharCallback(m_Window, &GLFWInputBackend::CharCallback);
}

void GLFWInputBackend::FetchEvents(std::vector<FRawInputEvent>& outEvents)
{
    // Resolve the platform wrapper lazily in case this backend was created
    // before GLFWWindow installed itself as the native window user pointer.
    if (m_Window && (!m_PlatformWindow || !m_CursorService))
    {
        auto* owner = static_cast<GLFWWindow*>(glfwGetWindowUserPointer(m_Window));
        m_PlatformWindow = owner;
        m_CursorService = owner ? owner->m_CursorController : nullptr;
    }

    // glfwPollEvents() is called by GLFWSurface.
    // Cursor wrapping is handled directly by the normal GLFW cursor-position callback.
    PollGamepads();

    outEvents = std::move(m_PendingEvents);
    m_PendingEvents.clear();
}

void GLFWInputBackend::GetMousePosition(float& outX, float& outY)
{
    if (!m_Window)
    {
        outX = outY = 0.0f;
        return;
    }

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(m_Window, &x, &y);
    outX = static_cast<float>(x);
    outY = static_cast<float>(y);
}

// ---------------------- Static helpers ----------------------

GLFWInputBackend* GLFWInputBackend::GetBackend(GLFWwindow* window)
{
    auto it = s_WindowToBackend.find(window);
    if (it == s_WindowToBackend.end())
        return nullptr;
    return it->second;
}

void GLFWInputBackend::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    GLFWInputBackend* backend = GetBackend(window);
    if (!backend)
        return;

    backend->OnKey(key, scancode, action, mods);
}

void GLFWInputBackend::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    GLFWInputBackend* backend = GetBackend(window);
    if (!backend)
        return;

    backend->OnMouseButton(button, action, mods);
}

void GLFWInputBackend::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    GLFWInputBackend* backend = GetBackend(window);
    if (!backend)
        return;

    backend->OnScroll(xoffset, yoffset);
}

void GLFWInputBackend::CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    GLFWInputBackend* backend = GetBackend(window);
    if (!backend)
        return;

    backend->OnCursorPos(xpos, ypos);
}

void GLFWInputBackend::CharCallback(GLFWwindow* window, unsigned int codepoint)
{
    GLFWInputBackend* backend = GetBackend(window);
    if (!backend)
        return;

    backend->OnChar(codepoint);
}

// ---------------------- Instance handlers ----------------------

void GLFWInputBackend::OnKey(int key, int /*scancode*/, int action, int mods)
{
    if (key == GLFW_KEY_UNKNOWN)
        return;

    const EPhysicalInput phys = MapGlfwKeyToEngine(key);
    if (phys == EPhysicalInput::Unknown)
        return;

    FRawInputEvent ev{};
    ev.deviceID = 0;
    ev.code = static_cast<uint32_t>(phys);
    ev.timestamp = glfwGetTime();
    ev.modifiers = MakeModifiers(mods);

    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        ev.type = ERawInputType::KeyDown;
        ev.value = 1.0f;
        ev.isRepeat = action == GLFW_REPEAT;
    }
    else if (action == GLFW_RELEASE)
    {
        ev.type = ERawInputType::KeyUp;
        ev.value = 0.0f;
    }
    else
    {
        return;
    }

    m_PendingEvents.push_back(ev);
}

void GLFWInputBackend::OnMouseButton(int button, int action, int mods)
{
    if (!m_Window)
        return;

    const EPhysicalInput phys = MapGlfwMouseButtonToEngine(button);
    if (phys == EPhysicalInput::Unknown)
        return;

    FRawInputEvent ev{};
    ev.deviceID = 0;
    ev.code = static_cast<uint32_t>(phys);
    ev.timestamp = glfwGetTime();
    ev.modifiers = MakeModifiers(mods);

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(m_Window, &x, &y);
    ev.positionX = static_cast<float>(x);
    ev.positionY = static_cast<float>(y);

    if (action == GLFW_PRESS)
    {
        ev.type = ERawInputType::MouseButtonDown;
        ev.value = 1.0f;
    }
    else if (action == GLFW_RELEASE)
    {
        ev.type = ERawInputType::MouseButtonUp;
        ev.value = 0.0f;
    }
    else
    {
        return;
    }

    m_PendingEvents.push_back(ev);
}

void GLFWInputBackend::OnScroll(double xoffset, double yoffset)
{
    if (!m_Window || (xoffset == 0.0 && yoffset == 0.0))
        return;

    FRawInputEvent ev{};
    ev.deviceID = 0;
    ev.type = ERawInputType::MouseWheel;
    ev.timestamp = glfwGetTime();
    ev.scrollX = static_cast<float>(xoffset);
    ev.scrollY = static_cast<float>(yoffset);
    ev.modifiers = GetCurrentModifiers(m_Window);

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(m_Window, &x, &y);
    ev.positionX = static_cast<float>(x);
    ev.positionY = static_cast<float>(y);

    m_PendingEvents.push_back(ev);
}

void GLFWInputBackend::OnCursorPos(double xpos, double ypos)
{
    if (!m_Window)
        return;

    // glfwSetCursorPos() may report the new position through this callback.
    // Consume only the matching synthetic notification;
    // real movement after the warp is measured from the destination point normally.
    if (m_bHasPendingCursorWarpCallback)
    {
        const bool bIsWarpNotification =
            std::abs(xpos - m_PendingCursorWarpX) <= 0.5 &&
            std::abs(ypos - m_PendingCursorWarpY) <= 0.5;

        m_bHasPendingCursorWarpCallback = false;
        if (bIsWarpNotification)
        {
            m_LastMouseX = xpos;
            m_LastMouseY = ypos;
            return;
        }
    }

    const double dx = xpos - m_LastMouseX;
    const double dy = ypos - m_LastMouseY;
    if (dx == 0.0 && dy == 0.0)
        return;

    double eventX = xpos;
    m_LastMouseX = xpos;
    m_LastMouseY = ypos;

    const bool bWantsWrapping = m_PlatformWindow && m_CursorService &&
        m_CursorService->IsScreenEdgeWrappingEnabled(*m_PlatformWindow);

    if (bWantsWrapping && dx != 0.0)
    {
        int windowWidth = 0;
        int windowHeight = 0;
        glfwGetWindowSize(m_Window, &windowWidth, &windowHeight);
        (void)windowHeight;

        // Wrap horizontally a couple of logical pixels before the pointer can leave the client area.
        // Keep the Y coordinate untouched.
        constexpr double kEdgeInset = 2.0;
        const double leftEdge = kEdgeInset;
        const double rightEdge = static_cast<double>(windowWidth) - 1.0 - kEdgeInset;
        const double usableWidth = rightEdge - leftEdge;

        if (windowWidth > 2 * static_cast<int>(kEdgeInset) + 2 && usableWidth > 0.0)
        {
            double wrappedX = xpos;
            bool bShouldWrap = false;

            if (dx > 0.0 && xpos >= rightEdge)
            {
                const double overshoot = std::fmod(std::max(0.0, xpos - rightEdge), usableWidth);
                wrappedX = leftEdge + overshoot;
                bShouldWrap = true;
            }
            else if (dx < 0.0 && xpos <= leftEdge)
            {
                const double overshoot = std::fmod(std::max(0.0, leftEdge - xpos), usableWidth);
                wrappedX = rightEdge - overshoot;
                bShouldWrap = true;
            }

            if (bShouldWrap)
            {
                eventX = wrappedX;
                m_LastMouseX = wrappedX;

                m_PendingCursorWarpX = wrappedX;
                m_PendingCursorWarpY = ypos;
                m_bHasPendingCursorWarpCallback = true;
                glfwSetCursorPos(m_Window, wrappedX, ypos);
            }
        }
    }

    FRawInputEvent ev{};
    ev.deviceID = 0;
    ev.type = ERawInputType::MouseMove;
    ev.timestamp = glfwGetTime();
    ev.positionX = static_cast<float>(eventX);
    ev.positionY = static_cast<float>(ypos);
    ev.deltaX = static_cast<float>(dx);
    ev.deltaY = static_cast<float>(dy);
    ev.modifiers = GetCurrentModifiers(m_Window);

    m_PendingEvents.push_back(ev);
}

void GLFWInputBackend::OnChar(unsigned int codepoint)
{
    FRawInputEvent ev{};
    ev.deviceID = 0;
    ev.type = ERawInputType::TextInput;
    ev.timestamp = glfwGetTime();
    ev.code = static_cast<uint32_t>(codepoint);
    ev.modifiers = GetCurrentModifiers(m_Window);

    m_PendingEvents.push_back(ev);
}

// ---------------------- Gamepad polling ----------------------

void GLFWInputBackend::PollGamepads()
{
    const double time = glfwGetTime();
    constexpr float AxisEpsilon = 0.001f;

    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid)
    {
        const bool bIsNowConnect = (glfwJoystickIsGamepad(jid) == GLFW_TRUE);
        bool& bWasConnected = m_GamepadConnected[jid];

        // ---------------- DISCONNECTED THIS FRAME ----------------
        if (!bIsNowConnect && bWasConnected)
        {
            // 1) Mark as disconnected
            bWasConnected = false;

            // 2) Clear previous state so we don't use stale data
            m_PrevGamepadButtons[jid].clear();
            m_PrevGamepadAxes[jid].clear();

            // 3) TODO: future, explicit events, extend ERawInputType with
            // GamepadConnected / GamepadDisconnected and emit one here.
            //
            // FRawInputEvent ev{};
            // ev.deviceID  = jid;
            // ev.type      = ERawInputType::GamepadDisconnected;
            // ev.code      = 0;
            // ev.value     = 0.0f;
            // ev.timestamp = time;
            // m_PendingEvents.push_back(ev);

            continue; // nothing more to do for this jid
        }

        // ---------------- NOT A GAMEPAD / NEVER WAS ----------------
        if (!bIsNowConnect && !bWasConnected)
        {
            // still not a gamepad, skip
            continue;
        }

        // ---------------- NEWLY CONNECTED THIS FRAME ----------------
        if (bIsNowConnect && !bWasConnected)
        {
            bWasConnected = true;

            // Optionally emit a "connected" event if you add it to ERawInputType.
            //
            // FRawInputEvent ev{};
            // ev.deviceID  = jid;
            // ev.type      = ERawInputType::GamepadConnected;
            // ev.code      = 0;
            // ev.value     = 0.0f;
            // ev.timestamp = time;
            // m_PendingEvents.push_back(ev);
        }

        // If we reach here, we know: bIsNowConnect == true and bWasConnected == true (currently connected)

        GLFWgamepadstate state{};
        if (glfwGetGamepadState(jid, &state) != GLFW_TRUE)
            continue;

        const int deviceID = jid; // This will be used as FRawInputEvent::deviceID

        // --- Buttons ---
        auto& prevButtons = m_PrevGamepadButtons[jid];
        if (prevButtons.size() != GLFW_GAMEPAD_BUTTON_LAST + 1)
            prevButtons.assign(GLFW_GAMEPAD_BUTTON_LAST + 1, GLFW_RELEASE);

        for (int b = 0; b <= GLFW_GAMEPAD_BUTTON_LAST; ++b)
        {
            unsigned char prev = prevButtons[b];
            unsigned char curr = state.buttons[b];

            if (curr == prev)
                continue;

            EPhysicalInput phys = MapGlfwGamepadButtonToEngine(b);
            if (phys == EPhysicalInput::Unknown)
                continue;

            FRawInputEvent ev{};
            ev.deviceID  = deviceID;
            ev.code      = static_cast<uint32_t>(phys);
            ev.timestamp = time;

            if (curr == GLFW_PRESS)
            {
                ev.type  = ERawInputType::GamepadButtonDown;
                ev.value = 1.0f;
            }
            else // GLFW_RELEASE
            {
                ev.type  = ERawInputType::GamepadButtonUp;
                ev.value = 0.0f;
            }

            m_PendingEvents.push_back(ev);
            prevButtons[b] = curr;
        }

        // --- Axes ---
        auto& prevAxes = m_PrevGamepadAxes[jid];
        if (prevAxes.size() != GLFW_GAMEPAD_AXIS_LAST + 1)
            prevAxes.assign(GLFW_GAMEPAD_AXIS_LAST + 1, 0.0f);

        for (int a = 0; a <= GLFW_GAMEPAD_AXIS_LAST; ++a)
        {
            float prev = prevAxes[a];
            float curr = state.axes[a];

            if (std::abs(curr - prev) < AxisEpsilon)
                continue;

            EPhysicalInput phys = MapGlfwGamepadAxisToEngine(a);
            if (phys == EPhysicalInput::Unknown)
                continue;

            FRawInputEvent ev{};
            ev.deviceID  = deviceID;
            ev.type      = ERawInputType::GamepadAxis;
            ev.code      = static_cast<uint32_t>(phys);
            ev.value     = curr;
            ev.timestamp = time;

            m_PendingEvents.push_back(ev);
            prevAxes[a] = curr;
        }
    }
}

