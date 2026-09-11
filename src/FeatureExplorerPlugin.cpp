#include "FeatureExplorerPlugin.h"

#include "Widgets/DimensionPickingDialog.h"

#include <ClusterData/ClusterData.h>

#include <event/Event.h>
#include <util/Serialization.h>
#include <graphics/Vector2f.h>
#include <graphics/Vector3f.h>

#include <QDebug>
#include <QPointF>
#include <QMap>

#include "util/Timer.h" ////////////
#include "Globals.h" /////////// Temp

Q_PLUGIN_METADATA(IID "studio.manivault.FeatureExplorer")

using namespace mv;

namespace
{
    mv::Datasets getPatchseqDatasets()
    {
        Datasets datasets = data().getAllDatasets();

        mv::Datasets patchseqDatasets;
        // Iterate over the children and find the ones of type cluster
        for (Dataset<DatasetImpl> dataset : datasets)
        {
            DataType type = dataset->getDataType();

            if (type == PointType && dataset->hasProperty("PatchSeqType") && dataset->getProperty("PatchSeqType") == "ephys" || dataset->getProperty("PatchSeqType") == "morphology")
                patchseqDatasets.push_back(dataset);
        }
        return patchseqDatasets;
    }
}

FeatureExplorerPlugin::FeatureExplorerPlugin(const PluginFactory* factory) :
    ViewPlugin(factory),
    _featureDataset(nullptr),
    _userInterface(this, _explanationModel)
{
    getWidget().setFocusPolicy(Qt::ClickFocus);
}

void FeatureExplorerPlugin::init()
{
    // Apply the layout
    getWidget().setLayout(_userInterface.getLayout());

    ui().init();
    
    // Respond when the name of the dataset in the dataset reference changes
    connect(&_featureDataset, &Dataset<Points>::guiNameChanged, this, [this]() {

        auto newDatasetName = _featureDataset->getGuiName();

        // Only show the drop indicator when nothing is loaded in the dataset reference
        ui().getDropWidget()->setShowDropIndicator(newDatasetName.isEmpty());
    });

    // Update point selection when the position dataset data changes
    connect(&_featureDataset, &Dataset<Points>::dataSelectionChanged, this, &FeatureExplorerPlugin::onFeatureDatasetSelectionChanged);

    // Load initial datasets
    _userInterface.getSettingsAction().getCurrentDatasetAction().setDatasets(getPatchseqDatasets());
}

void FeatureExplorerPlugin::reset()
{
    _userInterface.getExplanationWidget()->reset();
}

void FeatureExplorerPlugin::onNewFeatureDatasetLoaded()
{
    qDebug() << "onNewFeatureDatasetLoaded";
    reset();

    _featureDataset = _userInterface.getSettingsAction().getCurrentDatasetAction().getCurrentDataset();

    //for (size_t i = 0; i < _featureDataset->getNumPoints() * _featureDataset->getNumDimensions(); i++)
    //{
    //    std::cout << _featureDataset->getValueAt(i) << " ";
    //}

    _explanationModel.setFeatureDataset(_featureDataset);
    _localToGlobalIndices.clear();
    _featureDataset->getGlobalIndices(_localToGlobalIndices); // Save on time to recompute this every time in lens computation
    _explanationModel.computeExplanationMethod();

    // Compute the ranks of all the dimensions per point
    

    // Get vector of top ranked dimensions
    const std::vector<int>& topRankedDims = _explanationModel.getTopRankedDims();

    // Color points by dimension ranking
    const std::vector<QColor>& colorMapping = _explanationModel.getColorMapping().getColors();

    std::vector<Vector3f> colorData(topRankedDims.size());

    for (int i = 0; i < topRankedDims.size(); i++)
    {
        int dim = topRankedDims[i];
        float confidence = 1;

        if (dim < colorMapping.size())
        {
            QColor color = colorMapping[dim];

            colorData[i] = Vector3f(color.redF() * confidence, color.greenF() * confidence, color.blueF() * confidence);
        }
        else
            colorData[i] = Vector3f(1.0f * confidence, 0.2f * confidence, 0.2f * confidence);
    }

    ui().getExplanationWidget()->getHistogramChart().computeGlobalHistograms();

    _userInterface.getExplanationWidget()->update();
}

void FeatureExplorerPlugin::generateClusterDataset()
{
    if (!_featureDataset.isValid())
        return;

    // Color points by dimension ranking
    const std::vector<QColor>& colorMapping = _explanationModel.getColorMapping().getColors();

    // Get vector of top ranked dimensions
    const std::vector<int>& topRankedDims = _explanationModel.getTopRankedDims();

    mv::Dataset<Clusters> clusterData = mv::data().createDataset("Cluster", "TestClusters", _featureDataset);

    QHash<QString, Cluster> clusters;
    for (int i = 0; i < _explanationModel.getColorMapping().getPalette().size(); i++)
    {
        const QColor& c = _explanationModel.getColorMapping().getPalette()[i];
        QString name = QString("%1%2%3").arg(c.red()).arg(c.green()).arg(c.blue());
        Cluster cluster(name, c);
        clusters[name] = cluster;
    }

    for (int i = 0; i < topRankedDims.size(); i++)
    {
        int dim = topRankedDims[i];
        float confidence = 1;

        if (dim < colorMapping.size())
        {
            QColor color = colorMapping[dim];
            QString name = QString("%1%2%3").arg(color.red()).arg(color.green()).arg(color.blue());

            auto& indices = clusters[name].getIndices();
            indices.push_back(i);
            clusters[name].setName(_explanationModel.getDataset().getDimensionNames()[dim]);
            clusters[name].setIndices(indices);
        }
    }
    clusterData->setClusters(clusters.values());
    events().notifyDatasetDataChanged(clusterData);
}

void FeatureExplorerPlugin::onFeatureDatasetSelectionChanged()
{
    if (!_featureDataset.isValid())
        return;
    qDebug() << "Selection changed";
    Timer t("Selection changed");
    auto selection = _featureDataset->getSelection<Points>();

    std::vector<bool> selected;

    {
        Timer t("Local selection");
        _featureDataset->selectedLocalIndices(selection->indices, selected);
    }

    if (selection->indices.size() > 0)
    {
        _explanationModel.computeSelectionDimensionRanks(selection->indices);
    }

    ui().getExplanationWidget()->getHistogramChart().setRanking(selection->indices);

    ui().getExplanationWidget()->getHistogramChart().update();

    //std::vector<float> dimRanking(_explanationModel.getDataset().getNumCols());
    //_explanationModel.computeSelectionDimensionRanks(dimRanking, selection->indices);
}

void FeatureExplorerPlugin::fromVariantMap(const QVariantMap& variantMap)
{
    ViewPlugin::fromVariantMap(variantMap);

    mv::util::variantMapMustContain(variantMap, "SettingsAction");

    _userInterface.getSettingsAction().fromVariantMap(variantMap["SettingsAction"].toMap());
}

QVariantMap FeatureExplorerPlugin::toVariantMap() const
{
    QVariantMap variantMap = ViewPlugin::toVariantMap();

    const SettingsAction& settingsAction = _userInterface.getSettingsAction();
    settingsAction.insertIntoVariantMap(variantMap);

    return variantMap;
}

ViewPlugin* FeatureExplorerPluginFactory::produce()
{
    return new FeatureExplorerPlugin(this);
}

mv::DataTypes FeatureExplorerPluginFactory::supportedDataTypes() const
{
    DataTypes supportedTypes;

    // This example analysis plugin is compatible with points datasets
    supportedTypes.append(PointType);

    return supportedTypes;
}

mv::gui::PluginTriggerActions FeatureExplorerPluginFactory::getPluginTriggerActions(const mv::Datasets& datasets) const
{
    PluginTriggerActions pluginTriggerActions;

    const auto getPluginInstance = [this]() -> FeatureExplorerPlugin* {
        return dynamic_cast<FeatureExplorerPlugin*>(plugins().requestViewPlugin(getKind()));
    };

    const auto numberOfDatasets = datasets.count();

    if (numberOfDatasets >= 1 && PluginFactory::areAllDatasetsOfTheSameType(datasets, PointType)) {
        auto pluginTriggerAction = new PluginTriggerAction(const_cast<FeatureExplorerPluginFactory*>(this), this, "Feature Explorer", "Explore dataset features", icon(), [this, getPluginInstance, datasets](PluginTriggerAction& pluginTriggerAction) -> void {
            for (auto dataset : datasets)
                getPluginInstance();
        });

        pluginTriggerActions << pluginTriggerAction;
    }

    return pluginTriggerActions;
}
