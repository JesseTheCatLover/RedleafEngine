// Copyright 2026 JesseTheCatLover. All Rights Reserved.

#pragma once

#include <vector>

#include "Silverware/Core/Events/EventConnection.h"
#include "Silverware/Memory/SmartPointers.h"

class SilverwareEditorBackend;

namespace Silverware
{
    class ContainerWidget;
    class ModalWidget;
}

class SilverwareEditorRenderer
{
private:
    [[nodiscard]] bool BuildPlaygroundLayout();

    SilverwareEditorBackend* m_Backend = nullptr;

    Silverware::TUniquePtr<Silverware::ContainerWidget> m_RootWidget;

    // Mount points for the widget examples we are going to implement.
    Silverware::ContainerWidget* m_ButtonPlayground = nullptr;
    Silverware::ContainerWidget* m_InteractiveBlockPlayground = nullptr;
    Silverware::ContainerWidget* m_ProgressBarPlayground = nullptr;
    Silverware::ContainerWidget* m_NumericInputPlayground = nullptr;
    Silverware::ContainerWidget* m_ListViewPlayground = nullptr;
    Silverware::ModalWidget* m_Modal = nullptr;
    Silverware::ModalWidget* m_TransparentModal = nullptr;

    Silverware::FEventConnection m_PrimaryButtonClickConnection;
    Silverware::FEventConnection m_ModalOpenButtonClickConnection;
    Silverware::FEventConnection m_ModalCloseButtonClickConnection;
    Silverware::FEventConnection m_TransparentModalOpenButtonClickConnection;
    Silverware::FEventConnection m_TransparentModalCloseButtonClickConnection;
    Silverware::FEventConnection m_ProgressBarSliderValueChangedConnection;
    Silverware::FEventConnection m_ProgressBarValueChangedConnection;
    Silverware::FEventConnection m_TextInputChangedConnection;
    Silverware::FEventConnection m_TextInputCommittedConnection;
    Silverware::FEventConnection m_TextAreaChangedConnection;
    Silverware::FEventConnection m_TextAreaCommittedConnection;
    Silverware::FEventConnection m_TextAreaDragPreviewUpdatedConnection;
    Silverware::FEventConnection m_ListViewSelectionChangedConnection;
    Silverware::FEventConnection m_ListViewActiveItemChangedConnection;
    Silverware::FEventConnection m_ListViewItemClickedConnection;
    Silverware::FEventConnection m_ListViewItemDoubleClickedConnection;
    Silverware::FEventConnection m_ListViewItemContextRequestedConnection;
    Silverware::FEventConnection m_ListViewItemActivatedConnection;
    Silverware::FEventConnection m_TreeViewSelectionChangedConnection;
    Silverware::FEventConnection m_TreeViewNodeExpandedConnection;
    Silverware::FEventConnection m_TreeViewNodeClickedConnection;
    Silverware::FEventConnection m_TreeViewNodeDoubleClickedConnection;
    Silverware::FEventConnection m_TreeViewDoubleClickExpansionChangedConnection;
    Silverware::FEventConnection m_TreeViewNodeContextRequestedConnection;
    Silverware::FEventConnection m_TreeViewNodeActivatedConnection;
    Silverware::FEventConnection m_TreeViewNodeMovedConnection;
    Silverware::FEventConnection m_ImportedTreeViewSelectionChangedConnection;
    Silverware::FEventConnection m_TreeViewExpandAllButtonClickConnection;
    Silverware::FEventConnection m_TreeViewCollapseAllButtonClickConnection;
    Silverware::FEventConnection m_TooltipManualOpenConnection;
    Silverware::FEventConnection m_TooltipManualCloseConnection;
    std::vector<Silverware::FEventConnection> m_ContextMenuSampleConnections;
    std::vector<Silverware::FEventConnection> m_MenuBarSampleConnections;
    Silverware::FEventConnection m_DropdownSelectionChangedConnection;
    Silverware::FEventConnection m_ModalDropdownSelectionChangedConnection;
    decltype(m_PrimaryButtonClickConnection) m_FontButtonClickConnections[3];
    decltype(m_PrimaryButtonClickConnection) m_CheckboxChangedConnections[2];
    decltype(m_PrimaryButtonClickConnection) m_RadioButtonChangedConnections[4];
    decltype(m_PrimaryButtonClickConnection) m_ToggleChangedConnections[4];
    decltype(m_PrimaryButtonClickConnection) m_SliderValueChangedConnections[3];
    decltype(m_PrimaryButtonClickConnection) m_SliderValueCommittedConnections[3];
    decltype(m_PrimaryButtonClickConnection) m_RangedSliderValuesChangedConnections[3];
    decltype(m_PrimaryButtonClickConnection) m_RangedSliderValuesCommittedConnections[3];
    decltype(m_PrimaryButtonClickConnection) m_NumericInputValueChangedConnections[4];
    decltype(m_PrimaryButtonClickConnection) m_NumericInputValueCommittedConnections[4];

public:
    SilverwareEditorRenderer();
    ~SilverwareEditorRenderer();

    SilverwareEditorRenderer(const SilverwareEditorRenderer&) = delete;
    SilverwareEditorRenderer& operator=(const SilverwareEditorRenderer&) = delete;

    [[nodiscard]] bool Initialize(SilverwareEditorBackend& backend);

    void Tick(float deltaTime);
    void Shutdown();
};
