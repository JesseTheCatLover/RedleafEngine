// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#include "SilverwareEditorBackend.h"

#include "EditorRuntime.h"
#include "Rendering/IPlatformWindow.h"
#include "Rendering/IPlatformCursor.h"

#include "Silverware/Backends/BackendRuntimeFactory.h"

#include "EditorInput/Silverware/SilverwareInputBridge.h"
#include "Silverware/Core/Resources/ResourcePath.h"
#include "Silverware/Core/Resources/IMountableResourceProvider.h"
#include "Silverware/Core/Resources/LayeredResourceProvider.h"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

#include "EditorInput/Silverware/SilverwareClipboardAdapter.h"
#include "Silverware/UI/Management/UIWidgetManagerCollectionFactory.h"
#include "Utilities/UFileSystem.h"

namespace
{
    constexpr float kDefaultUIScale = 1.0f;

    constexpr char kRedleafDarkStylesheet[] = "engine:/Editor/Stylesheets/Redleaf.InkBlue.Dark.swstyle";
    constexpr char kRedleafDefaultThemeID[] = "Redleaf.InkBlue.Dark";

    float GetDisplayScale(const IPlatformWindow& window)
    {
        float xScale = 1.0f;
        float yScale = 1.0f;
        window.GetContentScale(xScale, yScale);

        if (std::isfinite(xScale) && xScale > 0.0f)
            return xScale;

        if (std::isfinite(yScale) && yScale > 0.0f)
            return yScale;

        return 1.0f;
    }

    ECursorShape ToPlatformCursorShape(Silverware::EUICursorShape shape) noexcept
    {
        switch (shape)
        {
        case Silverware::EUICursorShape::Arrow: return ECursorShape::Arrow;
        case Silverware::EUICursorShape::Text: return ECursorShape::Text;
        case Silverware::EUICursorShape::Crosshair: return ECursorShape::Crosshair;
        case Silverware::EUICursorShape::Hand: return ECursorShape::Hand;
        case Silverware::EUICursorShape::ResizeHorizontal: return ECursorShape::ResizeHorizontal;
        case Silverware::EUICursorShape::ResizeVertical: return ECursorShape::ResizeVertical;
        case Silverware::EUICursorShape::ResizeDiagonalNWSE: return ECursorShape::ResizeDiagonalNWSE;
        case Silverware::EUICursorShape::ResizeDiagonalNESW: return ECursorShape::ResizeDiagonalNESW;
        case Silverware::EUICursorShape::ResizeAll: return ECursorShape::ResizeAll;
        case Silverware::EUICursorShape::NotAllowed: return ECursorShape::NotAllowed;
        }

        return ECursorShape::Arrow;
    }

    const char* GetFontRegistrationStatusName(Silverware::EFontRegistrationStatus status)
    {
        using Silverware::EFontRegistrationStatus;

        switch (status)
        {
        case EFontRegistrationStatus::Registered: return "Registered";
        case EFontRegistrationStatus::AlreadyRegistered: return "AlreadyRegistered";
        case EFontRegistrationStatus::InvalidResourcePath: return "InvalidResourcePath";
        case EFontRegistrationStatus::InvalidOptions: return "InvalidOptions";
        case EFontRegistrationStatus::UnsupportedFileType: return "UnsupportedFileType";
        case EFontRegistrationStatus::NotFound: return "NotFound";
        case EFontRegistrationStatus::InvalidFontData: return "InvalidFontData";
        case EFontRegistrationStatus::ResourceError: return "ResourceError";
        }

        return "Unknown";
    }
}

SilverwareEditorBackend::SilverwareEditorBackend()
{
}

SilverwareEditorBackend::~SilverwareEditorBackend()
{
    Shutdown();
}

bool SilverwareEditorBackend::Initialize(
    EditorRuntime& editorRuntime,
    InputManager& inputManager,
    IPlatformWindow& window,
    IPlatformCursor* cursorController,
    std::span<const Silverware::FResourcePath> registeredFonts)
{
    Shutdown();

    m_RenderingContext = editorRuntime.CreateSilverwareRenderingContext();

    m_Clipboard = MakeShared<SilverwareClipboardAdapter>(editorRuntime.GetSurface().GetPlatformSurface());

    if (!m_RenderingContext)
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to create rendering context.\n";
        Shutdown();
        return false;
    }

    if (!MountResources(editorRuntime))
    {
        Shutdown();
        return false;
    }

    // RedleafEngine owns this registry and registers its own fonts.
    m_FontRegistry = Silverware::MakeUnique<Silverware::FontRegistry>(*m_ResourceProvider);

    Silverware::FFontDirectoryOptions engineFontOptions;
    engineFontOptions.recursive = true;

    const auto engineFontReport = m_FontRegistry->RegisterFontDirectory("engine:/Editor/Fonts", engineFontOptions);

    if (!engineFontReport.Completed())
        std::cerr << "[SilverwareEditorBackend]: Could not enumerate engine editor fonts.\n";

    for (const auto& diagnostic : engineFontReport.diagnostics)
    {
        std::cerr << "[SilverwareEditorBackend]: Rejected engine font "
                  << diagnostic.path.ToString() << " ("
                  << GetFontRegistrationStatusName(diagnostic.status) << ").\n";
    }

    // Import the prepared host inventory, including synchronized project fonts.
    const auto preparedFontReport = m_FontRegistry->RegisterFonts(registeredFonts);

    for (const auto& diagnostic : preparedFontReport.diagnostics)
    {
        std::cerr << "[SilverwareEditorBackend]: Rejected prepared font "
                  << diagnostic.path.ToString() << " ("
                  << GetFontRegistrationStatusName(diagnostic.status) << ").\n";
    }

    if (m_FontRegistry->IsEmpty())
        std::cerr << "[SilverwareEditorBackend]: No host fonts passed registration validation; "
                     "continuing without host fonts.\n";

    Silverware::FBackendRuntimeServices backendRuntimeServices;
    backendRuntimeServices.clipboard = m_Clipboard;

    if (cursorController)
    {
        backendRuntimeServices.setCursorShapeCallback = [&window, cursorController](Silverware::EUICursorShape shape)
        {
            cursorController->SetShape(window, ToPlatformCursorShape(shape));
        };
    }

    TUniquePtr<Silverware::IBackendRuntime> backendRuntime =
        Silverware::CreateDefaultBackendRuntime(std::move(backendRuntimeServices));
    if (!backendRuntime || !InitializeRuntime(window, std::move(backendRuntime)))
    {
        Shutdown();
        return false;
    }

    m_InputBridge = MakeUnique<SilverwareInputBridge>();

    if (!m_InputBridge->Initialize(inputManager, *m_EditorUIContext, window, cursorController))
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to initialize input bridge.\n";
        Shutdown();
        return false;
    }

    return true;
}

bool SilverwareEditorBackend::Initialize(
    EditorRuntime& editorRuntime,
    InputManager& inputManager,
    IPlatformWindow& window,
    IPlatformCursor* cursorService)
{
    return Initialize(
        editorRuntime,
        inputManager,
        window,
        cursorService,
        std::span<const Silverware::FResourcePath>{});
}

bool SilverwareEditorBackend::MountResources(EditorRuntime& editorRuntime)
{
    // The host owns the provider and mounts only host namespaces.
    m_ResourceProvider = MakeUnique<Silverware::FLayeredResourceProvider>();

    auto engineSource = editorRuntime.CreateSilverwareResourceSource("/Engine");

    if (!engineSource || !m_ResourceProvider->Mount("engine", 0, engineSource))
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to mount engine resources.\n";
        return false;
    }

    // Projects may not always have a mounted project resource root.
    auto projectSource = editorRuntime.CreateSilverwareResourceSource("/Project");

    if (projectSource && !m_ResourceProvider->Mount("project", 0, projectSource))
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to mount project resources.\n";
        return false;
    }

    return true;
}

bool SilverwareEditorBackend::InitializeRuntime(
    IPlatformWindow& window,
    TUniquePtr<Silverware::IBackendRuntime> backendRuntime)
{
    if (!m_RenderingContext || !m_ResourceProvider || !m_FontRegistry || !backendRuntime)
    {
        std::cerr << "[SilverwareEditorBackend]: Resources and rendering context must be ready before host initialization.\n";
        return false;
    }

    int width = 0;
    int height = 0;
    window.GetFramebufferSize(width, height);

    if (width <= 0 || height <= 0)
    {
        width = 1;
        height = 1;
    }

    const float displayScale = GetDisplayScale(window);

    Silverware::FSilverwareHostConfig hostConfig;
    hostConfig.backendRuntime = std::move(backendRuntime);
    hostConfig.resourceProvider = Silverware::TakeUniqueOwnership(m_ResourceProvider);
    hostConfig.fontRegistry = Silverware::TakeUniqueOwnership(m_FontRegistry);
    hostConfig.widgetManagerFactory = Silverware::MakeUnique<Silverware::UIWidgetManagerCollectionFactory>();

    // Resolve Silverware's installation path; the runtime mounts its resources itself.
    hostConfig.silverwareRoot = std::filesystem::path(UFileSystem::GetEngineRoot() / "Frameworks" / "Silverware");

    m_Host = MakeUnique<Silverware::SilverwareHost>();

    std::string error;

    if (!m_Host->Initialize(Silverware::TakeUniqueOwnership(hostConfig), &error))
    {
        std::cerr << "[SilverwareEditorBackend]: Silverware host initialization failed: "
                  << error << '\n';

        m_Host.reset();
        return false;
    }

    m_EditorUIContext = m_Host->CreateUIContext(
        "Redleaf.Editor",
        *m_RenderingContext,
        width,
        height,
        displayScale,
        kDefaultUIScale,
        &error);

    if (!m_EditorUIContext)
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to create editor UI context: "
                  << error << '\n';

        m_Host->Shutdown();
        m_Host.reset();
        return false;
    }

    // std::cout << "[SilverwareEditorBackend]: Editor UI scale: display="
    //           << m_EditorUIContext->GetDisplayScale()
    //           << ", ui=" << m_EditorUIContext->GetUIScale()
    //           << ", effective=" << m_EditorUIContext->GetEffectiveScale()
    //           << '\n';

    Silverware::FResourcePath path;

    if (!Silverware::FResourcePath::TryParse(kRedleafDarkStylesheet, path))
    {
        std::cerr << "[SilverwareEditorBackend]: Invalid stylesheet path: "
                  << kRedleafDarkStylesheet << '\n';
        return false;
    }

    const Silverware::FStylesheetLoadResult result = LoadStylesheet(path);

    if (!result.Succeeded())
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to load stylesheet "
                  << kRedleafDarkStylesheet << ": " << result.message << '\n';
    }

    if (!SetActiveTheme(kRedleafDefaultThemeID, &error))
    {
        std::cerr << "[SilverwareEditorBackend]: Failed to activate the default editor theme: "
                  << error << '\n' << "Using fallback theme." << '\n';
    }

    return true;
}

bool SilverwareEditorBackend::Synchronize(Silverware::CoreWidget& root, Silverware::EBackendSyncMode mode)
{
    return m_EditorUIContext &&
        m_EditorUIContext->Synchronize(root, mode);
}

Silverware::FStylesheetLoadResult SilverwareEditorBackend::LoadStylesheet(const Silverware::FResourcePath& path)
{
    if (m_EditorUIContext)
        return m_EditorUIContext->LoadStylesheet(path);

    Silverware::FStylesheetLoadResult result;
    result.status = Silverware::EStylesheetLoadStatus::ResourceError;
    result.message = "Editor UI context is unavailable.";
    return result;
}

bool SilverwareEditorBackend::LoadTheme(Silverware::FThemeDefinition theme, std::string* outError)
{
    if (!m_EditorUIContext)
    {
        if (outError)
            *outError = "Editor UI context is unavailable.";

        return false;
    }

    return m_EditorUIContext->LoadTheme(std::move(theme), outError);
}

bool SilverwareEditorBackend::UnloadTheme(const Silverware::FThemeID& themeID, std::string* outError)
{
    if (!m_EditorUIContext)
    {
        if (outError)
            *outError = "Editor UI context is unavailable.";

        return false;
    }

    return m_EditorUIContext->UnloadTheme(themeID, outError);
}

bool SilverwareEditorBackend::SetActiveTheme(
    const Silverware::FThemeID& themeID,
    std::string* outError)
{
    if (!m_EditorUIContext)
    {
        if (outError)
            *outError = "Editor UI context is unavailable.";

        return false;
    }

    return m_EditorUIContext->SetActiveTheme(themeID, outError);
}

void SilverwareEditorBackend::ClearActiveTheme() noexcept
{
    if (m_EditorUIContext)
        m_EditorUIContext->ClearActiveTheme();
}

bool SilverwareEditorBackend::TryGetWidgetSize(const Silverware::CoreWidget& widget, float& outWidth, float& outHeight) const
{
    outWidth = 0.0f;
    outHeight = 0.0f;

    return m_EditorUIContext &&
        m_EditorUIContext->TryGetWidgetSize(widget, outWidth, outHeight);
}

Silverware::SilverwareUIContext* SilverwareEditorBackend::GetEditorUIContext() noexcept
{
    return m_EditorUIContext;
}

Silverware::SilverwareHost* SilverwareEditorBackend::GetHost() noexcept
{
    return m_Host.get();
}

void SilverwareEditorBackend::Render(IPlatformWindow& window)
{
    if (!IsInitialized())
        return;

    int width = 0;
    int height = 0;
    window.GetFramebufferSize(width, height);

    if (width <= 0 || height <= 0)
        return;

    m_EditorUIContext->Resize(width, height);
    m_EditorUIContext->Update();
    m_EditorUIContext->Render();
}

void SilverwareEditorBackend::Shutdown()
{
    // Disconnect input callbacks before destroying the UI context.
    m_InputBridge.reset();

    m_Clipboard.reset();

    // Contexts must be destroyed before the shared backend and resources.
    m_EditorUIContext = nullptr;

    if (m_Host)
    {
        m_Host->Shutdown();
        m_Host.reset();
    }

    // These remain non-null only if initialization failed before ownership transfer.
    m_FontRegistry.reset();
    m_ResourceProvider.reset();

    // The editor rendering context must outlive its backend context.
    m_RenderingContext.reset();
}

bool SilverwareEditorBackend::IsInitialized() const noexcept
{
    return m_Host && m_Host->IsInitialized() &&
        m_EditorUIContext && m_EditorUIContext->IsInitialized();
}