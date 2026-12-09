// Copyright 2025-2026 JesseTheCatLover. All Rights Reserved.

#include "GLFWCursorController.h"

#include "GLFWWindow.h"
#include "GLFW/glfw3.h"

#include <cmath>

namespace
{
    GLFWWindow* TryGetGLFWWindow(const IPlatformWindow& window)
    {
        return dynamic_cast<GLFWWindow*>(const_cast<IPlatformWindow*>(&window));
    }
}

void GLFWCursorController::SetMode(IPlatformWindow& window, ECursorMode mode)
{
    if (GLFWWindow* glfwWindow = TryGetGLFWWindow(window))
        glfwWindow->SetCursorModeNative(mode);
}

ECursorMode GLFWCursorController::GetMode(const IPlatformWindow& window) const
{
    const GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    return glfwWindow ? glfwWindow->m_CursorMode : ECursorMode::Visible;
}

void GLFWCursorController::SetShape(IPlatformWindow& window, ECursorShape shape)
{
    if (GLFWWindow* glfwWindow = TryGetGLFWWindow(window))
        glfwWindow->SetCursorShapeNative(shape);
}

bool GLFWCursorController::TryGetWindowPosition(
    const IPlatformWindow& window,
    double& outX,
    double& outY) const
{
    outX = 0.0;
    outY = 0.0;

    const GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    if (!glfwWindow || !glfwWindow->m_Window)
        return false;

    glfwGetCursorPos(glfwWindow->m_Window, &outX, &outY);
    return std::isfinite(outX) && std::isfinite(outY);
}

bool GLFWCursorController::IsCapturedModeSupported(const IPlatformWindow& window) const
{
    const GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    if (!glfwWindow || !glfwWindow->m_Window)
        return false;

#ifdef GLFW_CURSOR_CAPTURED
    return true;
#else
    return false;
#endif
}

bool GLFWCursorController::IsScreenEdgeWrappingSupported(const IPlatformWindow& window) const
{
    const GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    return glfwWindow && glfwWindow->m_Window;
}

bool GLFWCursorController::IsScreenEdgeWrappingEnabled(const IPlatformWindow& window) const
{
    const GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    return glfwWindow && glfwWindow->m_Window &&
        glfwWindow->m_bCursorWrappingEnabled.load();
}

bool GLFWCursorController::SetScreenEdgeWrappingEnabled(
    IPlatformWindow& window,
    bool bEnabled)
{
    GLFWWindow* glfwWindow = TryGetGLFWWindow(window);
    if (!glfwWindow || !glfwWindow->m_Window)
        return false;

    if (!bEnabled)
    {
        glfwWindow->m_bCursorWrappingEnabled.store(false);
        return true;
    }

    if (glfwWindow->m_CursorMode != ECursorMode::Visible ||
        glfwGetWindowAttrib(glfwWindow->m_Window, GLFW_FOCUSED) != GLFW_TRUE)
    {
        glfwWindow->m_bCursorWrappingEnabled.store(false);
        return false;
    }

    glfwWindow->m_bCursorWrappingEnabled.store(true);
    return true;
}
