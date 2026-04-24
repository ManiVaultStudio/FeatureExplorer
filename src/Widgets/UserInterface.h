#pragma once

#include "Explanation/ExplanationModel.h"

#include "Widgets/ExplanationWidget.h"
#include "Actions/SettingsAction.h"

#include <actions/HorizontalToolbarAction.h>
#include <widgets/DropWidget.h>

#include <QVBoxLayout>

class FeatureExplorerPlugin;

class UserInterface
{
public:
    UserInterface(FeatureExplorerPlugin* plugin, Explanation::Model& explanationModel);

    QVBoxLayout* getLayout() { return _layout; }

    void init();

public:
    SettingsAction& getSettingsAction() { return _settingsAction; }
    const SettingsAction& getSettingsAction() const { return _settingsAction; }
    ExplanationWidget* getExplanationWidget() { return _explanationWidget; }
    DropWidget* getDropWidget() { return _dropWidget; }

private:
    FeatureExplorerPlugin*   _plugin;

    QVBoxLayout*                _layout;

    // Widgets
    QWidget*                    _centralWidget;
    DropWidget*                 _dropWidget;                /** Widget for drag and drop behavior */
    ExplanationWidget*          _explanationWidget;         /** Widget for showing the local explanation histograms */
    SettingsAction              _settingsAction;

    // Toolbars
    HorizontalToolbarAction     _primaryToolbarAction;      /** Horizontal toolbar for primary content */
};
