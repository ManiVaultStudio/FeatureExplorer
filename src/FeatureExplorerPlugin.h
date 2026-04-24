#pragma once

#include <ViewPlugin.h>

#include "Widgets/UserInterface.h"

#include "Explanation/ExplanationModel.h"

#include <Dataset.h>
#include <PointData/PointData.h>

/** All plugin related classes are in the ManiVault plugin namespace */
using namespace mv::plugin;

/** Drop widget used in this plugin is located in the ManiVault gui namespace */
using namespace mv::gui;

/** Dataset reference used in this plugin is located in the ManiVault util namespace */
using namespace mv::util;

/**
 * Feature Explorer
 *
 * This plugin implements histogram comparison between local selection and the global feature values
 *
 * @authors J. Thijssen
 */
class FeatureExplorerPlugin : public ViewPlugin
{
    Q_OBJECT

public:

    /**
     * Constructor
     * @param factory Pointer to the plugin factory
     */
    FeatureExplorerPlugin(const PluginFactory* factory);

    /** Destructor */
    ~FeatureExplorerPlugin() override = default;
    
    /** This function is called by the core after the view plugin has been created */
    void init() override;

    void reset();

    mv::Dataset<Points>& getFeatureDataset() { return _featureDataset; }
    Explanation::Model& getExplanationModel() { return _explanationModel; }

    /** Invoked when a new projection dataset is dropped on the plugin */
    void onNewFeatureDatasetLoaded();

    void generateClusterDataset();

public: // User Interface
    UserInterface& ui() { return _userInterface; }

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

private:
    /** Invoked when the selection of the projection dataset changes */
    void onFeatureDatasetSelectionChanged();

protected:
    // UI
    UserInterface           _userInterface;

    // Data
    mv::Dataset<Points>     _featureDataset;            /** Points smart pointer */
    std::vector<uint32_t>   _localToGlobalIndices;

    // Explanation
    Explanation::Model      _explanationModel;
};

/**
 * Plugin factory class
 *
 * Note: Factory does not need to be altered (merely responsible for generating new plugins when requested)
 */
class FeatureExplorerPluginFactory : public ViewPluginFactory
{
    Q_INTERFACES(mv::plugin::ViewPluginFactory mv::plugin::PluginFactory)
    Q_OBJECT
    Q_PLUGIN_METADATA(IID   "studio.manivault.FeatureExplorer"
                      FILE  "FeatureExplorerPlugin.json")

public:

    /** Default constructor */
    FeatureExplorerPluginFactory() {}

    /** Destructor */
    ~FeatureExplorerPluginFactory() override {}
    
    /** Creates an instance of the example view plugin */
    ViewPlugin* produce() override;

    /** Returns the data types that are supported by the example view plugin */
    mv::DataTypes supportedDataTypes() const override;

    /**
     * Get plugin trigger actions given \p datasets
     * @param datasets Vector of input datasets
     * @return Vector of plugin trigger actions
     */
    PluginTriggerActions getPluginTriggerActions(const mv::Datasets& datasets) const override;
};
