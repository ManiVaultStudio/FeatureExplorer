#include "SettingsAction.h"

#include "FeatureExplorerPlugin.h"

#include "PointData/PointData.h"

#include <QMenu>

using namespace mv::gui;

SettingsAction::SettingsAction(QObject* parent, const QString& title) :
    GroupAction(parent, title),
    _plugin(dynamic_cast<FeatureExplorerPlugin*>(parent)),
    _currentDatasetAction(this, "CurrentDataset"),
    _generateClustersAction(this, "Generate Clusters"),
    _colorOptionAction(this, "Number of colors", { "20", "40", "60", "100" }, "20")
{
    setConnectionPermissionsToForceNone();

    connect(&_currentDatasetAction, &DatasetPickerAction::datasetPicked, this, [this]() {
        _plugin->onNewFeatureDatasetLoaded();
    });

    connect(&_generateClustersAction, &TriggerAction::triggered, this, [this]() {
        _plugin->generateClusterDataset();
    });

    connect(&_colorOptionAction, &OptionAction::currentIndexChanged, this, [this](const int32_t& currentIndex) {
        _plugin->getExplanationModel().getColorMapping().switchPalettes(currentIndex);
    });
}

QMenu* SettingsAction::getContextMenu()
{
    auto menu = new QMenu();

    return menu;
}

void SettingsAction::fromVariantMap(const QVariantMap& variantMap)
{
    WidgetAction::fromVariantMap(variantMap);

    _currentDatasetAction.fromParentVariantMap(variantMap);

    // Load position dataset
    auto positionDataset = _currentDatasetAction.getCurrentDataset();

    if (positionDataset.isValid())
    {
        mv::Dataset pickedDataset = mv::data().getDataset(positionDataset.getDatasetId());
        _plugin->getFeatureDataset() = pickedDataset;
        _plugin->onNewFeatureDatasetLoaded();
    }
}

QVariantMap SettingsAction::toVariantMap() const
{
    QVariantMap variantMap = WidgetAction::toVariantMap();

    _currentDatasetAction.insertIntoVariantMap(variantMap);

    return variantMap;
}
