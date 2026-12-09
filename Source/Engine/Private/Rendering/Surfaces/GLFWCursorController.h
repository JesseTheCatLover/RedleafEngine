// Copyright 2025-2026 JesseTheCatLover. All Rights Reserved.

#pragma once

#include "Rendering/IPlatformCursor.h"

class GLFWCursorController final : public IPlatformCursor
{
public:
    void SetMode(IPlatformWindow& window, ECursorMode mode) override;
    [[nodiscard]] ECursorMode GetMode(const IPlatformWindow& window) const override;
    void SetShape(IPlatformWindow& window, ECursorShape shape) override;

    [[nodiscard]] bool TryGetWindowPosition(const IPlatformWindow& window, double& outX, double& outY) const override;

    [[nodiscard]] bool IsCapturedModeSupported(const IPlatformWindow& window) const override;

    [[nodiscard]] bool IsScreenEdgeWrappingSupported(const IPlatformWindow& window) const override;

    [[nodiscard]] bool IsScreenEdgeWrappingEnabled(const IPlatformWindow& window) const override;

    bool SetScreenEdgeWrappingEnabled(IPlatformWindow& window, bool bEnabled) override;
};
