//  Copyright 2025-2026 JesseTheCatLover. All Rights Reserved.

#include "EditorAPI/Surface/SurfaceAPI.h"

#include "Rendering/IPlatformSurface.h"
#include "Rendering/IPlatformWindow.h"


EditorSurfaceAPI::EditorSurfaceAPI(EngineContext &ctx, IPlatformSurface &surface, InputManager& inputManager)
    : m_Context(ctx), m_PlatformSurface(surface), m_InputManager(inputManager)
{
}

std::string EditorSurfaceAPI::OpenFileDialog(const char *filterList, const char *defaultPath)
{
    return m_PlatformSurface.OpenFileDialog(filterList, defaultPath);
}

std::vector<std::string> EditorSurfaceAPI::OpenFileDialogMultiple(const char *filterList, const char *defaultPath)
{
    return m_PlatformSurface.OpenFileDialogMultiple(filterList, defaultPath);
}

std::string EditorSurfaceAPI::OpenFolderDialog(const char *defaultPath)
{
    return m_PlatformSurface.OpenFolderDialog(defaultPath);
}

std::string EditorSurfaceAPI::SaveFileDialog(const char *filterList, const char *defaultPath, const char *defaultName)
{
    return m_PlatformSurface.SaveFileDialog(filterList, defaultPath, defaultName);
}

TSharedPtr<IPlatformWindow> EditorSurfaceAPI::CreateWindow(const FWindowDesc &desc)
{
    return m_PlatformSurface.CreateWindow(desc, false);
}

void EditorSurfaceAPI::DestroyWindow(const TSharedPtr<IPlatformWindow> &window)
{
    m_PlatformSurface.DestroyWindow(window);
}

IPlatformCursor& EditorSurfaceAPI::GetCursorController()
{
    return *m_PlatformSurface.GetCursorController();
}

void EditorSurfaceAPI::SetCursorMode(ECursorMode mode)
{
    auto window = m_PlatformSurface.GetEffectiveInputWindow();
    IPlatformCursor* cursorService = m_PlatformSurface.GetCursorController();

    if (!window || !cursorService)
        return;

    cursorService->SetMode(*window, mode);
}

void EditorSurfaceAPI::SetCursorVisible()
{
    SetCursorMode(ECursorMode::Visible);
}

void EditorSurfaceAPI::SetCursorHidden()
{
    SetCursorMode(ECursorMode::Hidden);
}

void EditorSurfaceAPI::SetCursorCaptured()
{
    SetCursorMode(ECursorMode::Captured);
}

void EditorSurfaceAPI::SetCursorDisabled()
{
    SetCursorMode(ECursorMode::Disabled);
}

void EditorSurfaceAPI::SetCursorLocked()
{
    SetCursorMode(ECursorMode::Locked);
}

void EditorSurfaceAPI::SetCursorShape(ECursorShape shape)
{
    auto window = m_PlatformSurface.GetEffectiveInputWindow();
    IPlatformCursor* cursorService = m_PlatformSurface.GetCursorController();

    if (!window || !cursorService)
        return;

    cursorService->SetShape(*window, shape);
}

bool EditorSurfaceAPI::IsCapturedCursorModeSupported() const
{
    auto window = m_PlatformSurface.GetEffectiveInputWindow();
    IPlatformCursor* cursorService = m_PlatformSurface.GetCursorController();

    if (!window || !cursorService)
        return false;

    return cursorService->IsCapturedModeSupported(*window);
}
