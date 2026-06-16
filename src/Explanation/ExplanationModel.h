#pragma once

#include "DataMatrix.h"

#include "Explanation/ColorMapping.h"

class Points;

namespace mv
{
    template<class T>
    class Dataset;
}

namespace Explanation
{

class DataStatistics
{
public:
    std::vector<float> means;
    std::vector<float> variances;
    std::vector<float> minRange;
    std::vector<float> maxRange;
    std::vector<float> ranges;
    std::vector<float> p1;
    std::vector<float> p99;
};

class Model
{
public:
    DataMatrix& getDataset();

    void setFeatureDataset(mv::Dataset<Points> projection);

    DataStatistics& getDataStatistics();

    const std::vector<int>& getTopRankedDims() { return _topRankedDimensions; }
    const std::vector<float>& getSelectionDimRanking() const { return _selectionRanking; }
    const std::vector<float>& getRankAggregation() const { return _rankAggregation; }

    ColorMapping& getColorMapping() { return _colorMapping; }

    void computeExplanationMethod();
    void computeSelectionDimensionRanks(std::vector<unsigned int>& selection);

private:
    void computeStatistics();

private:
    DataMatrix              _dataset;

    DataStatistics          _dataStatistics;

    DataMatrix              _dimRanking;
    std::vector<int>        _topRankedDimensions;

    std::vector<float>      _selectionRanking;
    std::vector<float>      _rankAggregation;

    ColorMapping            _colorMapping;
};

} // namespace Explanation
