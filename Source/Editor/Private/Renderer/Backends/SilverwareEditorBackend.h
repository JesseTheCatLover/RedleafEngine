// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#pragma once

#include <span>
#include <string>

#include "Core/Memory/SmartPointers.h"
#include "Silverware/CoreBackend/IRenderingContext.h"
#include "Silverware/CoreBackend/SilverwareHost.h"
#include "Silverware/CoreBackend/SilverwareUIContext.h"
#include "Silverware/Core/Fonts/FontRegistry.h"

namespace Silverware
{
    class IClipboard;
}

class IPlatformCursor;

class InputManager;
class SilverwareInputBridge;
class EditorRuntime;
class IPlatformWindow;

class SilverwareEditorBackend
{
private:
    TUniquePtr<Silverware::IRenderingContext> m_RenderingContext;
    TUniquePtr<SilverwareInputBridge> m_InputBridge;

    TSharedPtr<Silverware::IClipboard> m_Clipboard;

    // These are populated during initialization and transferred into SilverwareHost.
    TUniquePtr<Silverware::IMountableResourceProvider> m_ResourceProvider;
    TUniquePtr<Silverware::FontRegistry> m_FontRegistry;

    TUniquePtr<Silverware::SilverwareHost> m_Host;
    Silverware::SilverwareUIContext* m_EditorUIContext = nullptr;

public:
    SilverwareEditorBackend();
    ~SilverwareEditorBackend();

    SilverwareEditorBackend(const SilverwareEditorBackend&) = delete;
    SilverwareEditorBackend& operator=(const SilverwareEditorBackend&) = delete;

    [[nodiscard]] bool Initialize(
        EditorRuntime& editorRuntime,
        InputManager& inputManager,
        IPlatformWindow& window,
        IPlatformCursor* cursorController,
        std::span<const Silverware::FResourcePath> registeredFonts);

    [[nodiscard]] bool Initialize(
        EditorRuntime& editorRuntime,
        InputManager& inputManager,
        IPlatformWindow& window,
        IPlatformCursor* cursorService);

    void Shutdown();

    [[nodiscard]] bool Synchronize(Silverware::CoreWidget &root, Silverware::EBackendSyncMode mode);

    [[nodiscard]] Silverware::FStylesheetLoadResult LoadStylesheet(const Silverware::FResourcePath &path);

    [[nodiscard]] bool LoadTheme(Silverware::FThemeDefinition theme, std::string *outError = nullptr);

    [[nodiscard]] bool UnloadTheme(const Silverware::FThemeID &themeID, std::string *outError = nullptr);

    [[nodiscard]] bool SetActiveTheme(const Silverware::FThemeID &themeID, std::string *outError = nullptr);

    void ClearActiveTheme() noexcept;

    [[nodiscard]] bool TryGetWidgetSize(const Silverware::CoreWidget& widget, float& outWidth, float& outHeight) const;

    [[nodiscard]] Silverware::SilverwareUIContext* GetEditorUIContext() noexcept;
    [[nodiscard]] Silverware::SilverwareHost* GetHost() noexcept;

    void Render(IPlatformWindow& window);

    [[nodiscard]] bool IsInitialized() const noexcept;

private:
    [[nodiscard]] bool MountResources(EditorRuntime& editorRuntime);
    [[nodiscard]] bool InitializeRuntime(IPlatformWindow& window, TUniquePtr<Silverware::IBackendRuntime> backendRuntime);
};