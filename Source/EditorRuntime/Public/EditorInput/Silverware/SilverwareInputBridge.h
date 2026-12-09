// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#pragma once

#include "Framework/InputManager.h"
#include "Silverware/Core/Events/WidgetEvent.h"
#include "Silverware/Core/Input/UIInputEvent.h"

class IPlatformWindow;
class IPlatformCursor;

namespace Silverware
{
    class SilverwareUIContext;
}

class SilverwareInputBridge final
{
private:
    InputManager* m_InputManager = nullptr;
    Silverware::SilverwareUIContext* m_UIContext = nullptr;
    IPlatformWindow* m_PlatformWindow = nullptr;
    IPlatformCursor* m_CursorController = nullptr;

    InputCallbackHandle m_RawInputCallback = INVALID_INPUT_CALLBACK;
    float m_NativeToLogicalScale = 1.0f;

    Silverware::FUIInputVector2 m_LastUIPointerPosition{};
    bool m_bHasLastUIPointerPosition = false;

public:
    SilverwareInputBridge() = default;
    ~SilverwareInputBridge();

    SilverwareInputBridge(const SilverwareInputBridge&) = delete;
    SilverwareInputBridge& operator=(const SilverwareInputBridge&) = delete;
    SilverwareInputBridge(SilverwareInputBridge&&) = delete;
    SilverwareInputBridge& operator=(SilverwareInputBridge&&) = delete;

    [[nodiscard]] bool Initialize(
        InputManager& inputManager,
        Silverware::SilverwareUIContext& uiContext,
        IPlatformWindow& platformWindow,
        IPlatformCursor* cursorService,
        float nativeToLogicalScale = 1.0f);

    // Compatibility overload for hosts that do not provide native cursor control.
    [[nodiscard]] bool Initialize(
        InputManager& inputManager,
        Silverware::SilverwareUIContext& uiContext,
        float nativeToLogicalScale = 1.0f);

    void Shutdown();

    [[nodiscard]] bool IsInitialized() const noexcept;

private:
    void OnRawInputEvent(const FRawInputEvent& event);
    void OnPointerCaptureChanged(
        std::uint32_t pointerID,
        bool bCaptured,
        Silverware::EPointerCaptureMode mode);
    void SynchronizeLockedPointerPosition(Silverware::FUIInputEvent& event);
};
