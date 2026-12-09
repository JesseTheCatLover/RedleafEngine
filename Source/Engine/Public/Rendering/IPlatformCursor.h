// Copyright 2025-2026 JesseTheCatLover. All Rights Reserved.

#pragma once

#include "Rendering/WindowDescTypes.h"

class IPlatformWindow;

enum class ECursorShape
{
    Arrow,
    Text,
    Crosshair,
    Hand,
    ResizeHorizontal,
    ResizeVertical,
    ResizeDiagonalNWSE,
    ResizeDiagonalNESW,
    ResizeAll,
    NotAllowed
};

class IPlatformCursor
{
public:
    virtual ~IPlatformCursor() = default;

    virtual void SetMode(IPlatformWindow& window, ECursorMode mode) = 0;
    [[nodiscard]] virtual ECursorMode GetMode(const IPlatformWindow& window) const = 0;
    virtual void SetShape(IPlatformWindow& window, ECursorShape shape) = 0;

    [[nodiscard]] virtual bool TryGetWindowPosition(const IPlatformWindow& window, double& outX, double& outY) const = 0;

    [[nodiscard]] virtual bool IsCapturedModeSupported(const IPlatformWindow& window) const = 0;

    [[nodiscard]] virtual bool IsScreenEdgeWrappingSupported(const IPlatformWindow& window) const = 0;

    [[nodiscard]] virtual bool IsScreenEdgeWrappingEnabled(const IPlatformWindow& window) const = 0;

    [[nodiscard]] virtual bool SetScreenEdgeWrappingEnabled(IPlatformWindow& window,bool bEnabled) = 0;
};
