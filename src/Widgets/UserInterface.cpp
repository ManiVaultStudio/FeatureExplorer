#include "UserInterface.h"

#include "FeatureExplorerPlugin.h"

#include <PointData/PointData.h>
#include <DatasetsMimeData.h>

#include <QMimeData>

UserInterface::UserInterface(FeatureExplorerPlugin* plugin, Explanation::Model& explanationModel) :
    _plugin(plugin),
    _layout(new QVBoxLayout()),
    _centralWidget(new QWidget()),
    _primaryToolbarAction(plugin, "PrimaryToolbar"),
    _dropWidget(nullptr),
    _settingsAction(_plugin, "SettingsAction"),
    _explanationWidget(new ExplanationWidget(explanationModel))
{
    // This line is mandatory if drag and drop behavior is required
    _centralWidget->setAcceptDrops(true);

    _centralWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    _centralWidget->setContentsMargins(0, 0, 0, 0);

    auto centralLayout = new QHBoxLayout();
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    //centralLayout->addWidget(_scatterplotWidget);
    centralLayout->addWidget(_explanationWidget);
    _centralWidget->setLayout(centralLayout);
    _layout->addWidget(_primaryToolbarAction.createWidget(&_plugin->getWidget()));
    _layout->addWidget(_centralWidget);
}

void UserInterface::init()
{
    _primaryToolbarAction.addAction(&_settingsAction.getCurrentDatasetAction());
}
