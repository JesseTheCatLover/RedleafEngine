// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#include "EditorInput/Silverware/SilverwareInputBridge.h"

#include <cmath>
#include <type_traits>
#include <utility>
#include <variant>

#include "EditorInput/Silverware/SilverwareInputTranslator.h"
#include "Rendering/IPlatformWindow.h"
#include "Rendering/IPlatformCursor.h"
#include "Silverware/CoreBackend/SilverwareUIContext.h"

SilverwareInputBridge::~SilverwareInputBridge()
{
    Shutdown();
}

bool SilverwareInputBridge::Initialize(
    InputManager& inputManager,
    Silverware::SilverwareUIContext& uiContext,
    IPlatformWindow& platformWindow,
    IPlatformCursor* cursorService,
    float nativeToLogicalScale)
{
    Shutdown();

    if (!std::isfinite(nativeToLogicalScale) || nativeToLogicalScale <= 0.0f ||
        !uiContext.IsInitialized())
    {
        return false;
    }

    m_InputManager = &inputManager;
    m_UIContext = &uiContext;
    m_PlatformWindow = &platformWindow;
    m_CursorController = cursorService;
    m_NativeToLogicalScale = nativeToLogicalScale;

    double cursorX = 0.0;
    double cursorY = 0.0;
    if (m_CursorController &&
        m_CursorController->TryGetWindowPosition(platformWindow, cursorX, cursorY) &&
        std::isfinite(cursorX) && std::isfinite(cursorY))
    {
        m_LastUIPointerPosition = {
            static_cast<float>(cursorX * m_NativeToLogicalScale),
            static_cast<float>(cursorY * m_NativeToLogicalScale)
        };
        m_bHasLastUIPointerPosition = true;
    }

    m_UIContext->GetInputRouter().SetPointerCaptureChangedCallback(
        [this](std::uint32_t pointerID, bool bCaptured, Silverware::EPointerCaptureMode mode)
        {
            OnPointerCaptureChanged(pointerID, bCaptured, mode);
        });

    m_RawInputCallback = m_InputManager->BindRawInputEvent(
        [this](const FRawInputEvent& event)
        {
            OnRawInputEvent(event);
        });

    if (m_RawInputCallback == INVALID_INPUT_CALLBACK)
    {
        m_UIContext->GetInputRouter().SetPointerCaptureChangedCallback({});
        if (m_PlatformWindow && m_CursorController)
            (void)m_CursorController->SetScreenEdgeWrappingEnabled(*m_PlatformWindow, false);

        m_InputManager = nullptr;
        m_UIContext = nullptr;
        m_PlatformWindow = nullptr;
        m_CursorController = nullptr;
        m_bHasLastUIPointerPosition = false;
        return false;
    }

    return true;
}

bool SilverwareInputBridge::Initialize(
    InputManager& inputManager,
    Silverware::SilverwareUIContext& uiContext,
    float nativeToLogicalScale)
{
    Shutdown();

    if (!std::isfinite(nativeToLogicalScale) || nativeToLogicalScale <= 0.0f ||
        !uiContext.IsInitialized())
    {
        return false;
    }

    m_InputManager = &inputManager;
    m_UIContext = &uiContext;
    m_NativeToLogicalScale = nativeToLogicalScale;

    m_RawInputCallback = m_InputManager->BindRawInputEvent(
        [this](const FRawInputEvent& event)
        {
            OnRawInputEvent(event);
        });

    if (m_RawInputCallback == INVALID_INPUT_CALLBACK)
    {
        m_InputManager = nullptr;
        m_UIContext = nullptr;
        m_NativeToLogicalScale = 1.0f;
        return false;
    }

    return true;
}

void SilverwareInputBridge::Shutdown()
{
    if (m_PlatformWindow && m_CursorController)
        (void)m_CursorController->SetScreenEdgeWrappingEnabled(*m_PlatformWindow, false);

    if (m_UIContext)
        m_UIContext->GetInputRouter().SetPointerCaptureChangedCallback({});

    if (m_InputManager && m_RawInputCallback != INVALID_INPUT_CALLBACK)
        m_InputManager->Unbind(m_RawInputCallback);

    m_RawInputCallback = INVALID_INPUT_CALLBACK;
    m_InputManager = nullptr;
    m_UIContext = nullptr;
    m_PlatformWindow = nullptr;
    m_CursorController = nullptr;
    m_NativeToLogicalScale = 1.0f;
    m_LastUIPointerPosition = {};
    m_bHasLastUIPointerPosition = false;
}

bool SilverwareInputBridge::IsInitialized() const noexcept
{
    return m_InputManager && m_UIContext &&
        m_RawInputCallback != INVALID_INPUT_CALLBACK;
}

void SilverwareInputBridge::OnPointerCaptureChanged(
    std::uint32_t pointerID,
    bool bCaptured,
    Silverware::EPointerCaptureMode mode)
{
    if (!m_PlatformWindow || !m_CursorController || pointerID != 0)
        return;

    const bool bEnableWrapping = bCaptured &&
        mode == Silverware::EPointerCaptureMode::ScreenEdgeWrap;

    (void)m_CursorController->SetScreenEdgeWrappingEnabled(*m_PlatformWindow, bEnableWrapping);
}

void SilverwareInputBridge::SynchronizeLockedPointerPosition(Silverware::FUIInputEvent& event)
{
    std::visit(
        [this](auto& pointerEvent)
        {
            using TEvent = std::decay_t<decltype(pointerEvent)>;

            if constexpr (requires { pointerEvent.position; })
            {
                const bool bMousePointer = [&]()
                {
                    if constexpr (requires { pointerEvent.pointerType; })
                        return pointerEvent.pointerType == Silverware::EUIPointerType::Mouse;
                    else
                        return true;
                }();

                const bool bPrimaryPointer = [&]()
                {
                    if constexpr (requires { pointerEvent.pointerID; })
                        return pointerEvent.pointerID == 0;
                    else
                        return true;
                }();

                if (!bMousePointer || !bPrimaryPointer)
                    return;

                const bool bLocked = m_PlatformWindow && m_CursorController &&
                    m_CursorController->GetMode(*m_PlatformWindow) == ECursorMode::Locked;

                if (bLocked)
                {
                    if (!m_bHasLastUIPointerPosition)
                    {
                        m_LastUIPointerPosition = pointerEvent.position;
                        m_bHasLastUIPointerPosition = true;
                    }

                    // Preserve delta on move events.
                    // Redleaf's raw input pipeline still sees the real motion;
                    // Silverware hit-testing remains anchored at the position where the UI cursor was locked.
                    pointerEvent.position = m_LastUIPointerPosition;
                    return;
                }

                m_LastUIPointerPosition = pointerEvent.position;
                m_bHasLastUIPointerPosition = true;
            }
        },
        event);
}

void SilverwareInputBridge::OnRawInputEvent(const FRawInputEvent& event)
{
    if (!m_UIContext)
        return;

    Silverware::FUIInputEvent translatedEvent{};

    if (!SilverwareInputTranslator::TryTranslate(
            event, translatedEvent, m_NativeToLogicalScale))
    {
        return;
    }

    SynchronizeLockedPointerPosition(translatedEvent);

    const Silverware::EUIInputResult result = m_UIContext->ProcessInputEvent(translatedEvent);

    // Input consumption will be integrated with Redleaf's host input
    // arbitration in a later step.
    (void)result;
}
