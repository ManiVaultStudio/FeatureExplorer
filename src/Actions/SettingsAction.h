#pragma once

#include <actions/GroupAction.h>
#include <actions/TriggerAction.h>
#include <actions/IntegralAction.h>
#include <actions/DecimalAction.h>
#include <actions/OptionAction.h>
#include <actions/DatasetPickerAction.h>

using namespace mv::gui;

class FeatureExplorerPlugin;

class SettingsAction : public GroupAction
{
public:
    /**
     * Construct with \p parent object and \p title
     * @param parent Pointer to parent object
     * @param title Title
     */
    Q_INVOKABLE SettingsAction(QObject* parent, const QString& title);

    /**
     * Get action context menu
     * @return Pointer to menu
     */
    QMenu* getContextMenu();

public: // Serialization

    /**
     * Load plugin from variant map
     * @param Variant map representation of the plugin
     */
    void fromVariantMap(const QVariantMap& variantMap) override;

    /**
     * Save plugin to variant map
     * @return Variant map representation of the plugin
     */
    QVariantMap toVariantMap() const override;

public: // Action getters
    DatasetPickerAction& getCurrentDatasetAction() { return _currentDatasetAction; }
    TriggerAction& getGenerateClustersAction() { return _generateClustersAction; }
    OptionAction& getColorOptionAction() { return _colorOptionAction; }

protected:
    FeatureExplorerPlugin*   _plugin;        /** Pointer to plugin class */

    DatasetPickerAction         _currentDatasetAction;
    TriggerAction               _generateClustersAction;
    OptionAction                _colorOptionAction;
};
