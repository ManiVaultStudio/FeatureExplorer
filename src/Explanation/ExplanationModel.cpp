#include "Explanation/ExplanationModel.h"

#include <Dataset.h>
#include <PointData/PointData.h>
#include <PointData/DimensionsPickerAction.h>
#include <graphics/Bounds.h>

#include "Globals.h" /////// Temp

namespace
{
    float computeProjectionDiameter(DataMatrix& projection, int xDim, int yDim)
    {
        float minX = std::numeric_limits<float>::max(), maxX = -std::numeric_limits<float>::max();
        float minY = std::numeric_limits<float>::max(), maxY = -std::numeric_limits<float>::max();
        for (int i = 0; i < projection.getNumRows(); i++)
        {
            float x = projection(i, xDim);
            float y = projection(i, yDim);

            if (x < minX) minX = x;
            if (x > maxX) maxX = x;
            if (y < minY) minY = y;
            if (y > maxY) maxY = y;
        }
        float rangeX = maxX - minX;
        float rangeY = maxY - minY;

        //bounds = Bounds(minX, maxX, minY, maxY);
        //qDebug() << "Bounds Left: " << bounds.getLeft() << "minX: " << minX;
        //qDebug() << "Bounds Right: " << bounds.getRight() << "maxX: " << maxX;
        float diameter = rangeX > rangeY ? rangeX : rangeY;
        return diameter;
    }

    void computeTopRankedDims(const DataMatrix& dataset, const DataMatrix& dimRanking, std::vector<int>& topRankedDims)
    {
        // Build vector of top ranked dimensions
        topRankedDims.clear();
        topRankedDims.resize(dimRanking.getNumRows());

        // Top dimension
        int d = 0;

        std::vector<int> indices(dimRanking.getNumCols());

        for (int i = 0; i < dimRanking.getNumRows(); i++)
        {
            std::iota(indices.begin(), indices.end(), 0);
            std::sort(indices.begin(), indices.end(), [&](int a, int b) {return dimRanking(i, a) > dimRanking(i, b); });

            //while (dataset.isExcluded(indices[j]) && j < dataset.numDimensions() - 1) { j++; }
            topRankedDims[i] = indices[d];
        }
    }

    std::pair<float, float> computePercentileRangeP1P99(std::vector<float>& values) // Reorders vector, don't use it after!
    {
        if (values.empty())
            return { 0, 0 };

        const std::size_t n = values.size();

        const std::size_t k1 = static_cast<std::size_t>(std::floor(0.01 * static_cast<double>(n - 1)));
        const std::size_t k99 = static_cast<std::size_t>(std::floor(0.99 * static_cast<double>(n - 1)));

        std::nth_element(values.begin(), values.begin() + k1, values.end());
        const double p1 = values[k1];

        std::nth_element(values.begin(), values.begin() + k99, values.end());
        const double p99 = values[k99];

        return { p1, p99 };
    }

    float clampToRange(float value, float minValue, float maxValue)
    {
        return std::max(minValue, std::min(value, maxValue));
    }
}

namespace Explanation
{

DataMatrix& Model::getDataset()
{
    return _dataset;
}

void Model::setFeatureDataset(mv::Dataset<Points> featureDataset)
{
    DataMatrix::fromDataset(featureDataset, _dataset);

    computeStatistics();

    _selectionRanking.clear();
    _selectionRanking.resize(_dataset.getNumCols());
}

DataStatistics& Model::getDataStatistics()
{
    return _dataStatistics;
}

void Model::computeExplanationMethod()
{
    _colorMapping.recreate(_dataset);

    //float projectionDiameter = computeProjectionDiameter(_projection, 0, 1);

    //NeighbourhoodMatrix matrix;
    //computeNeighbourhoodMatrix(_projection, matrix, projectionDiameter * 0.1, 0, 1, gridIndex);

}

void Model::computeSelectionDimensionRanks(std::vector<unsigned int>& selection)
{
    _selectionRanking.resize(_dataset.getNumCols());

    for (int d = 0; d < _dataset.getNumCols(); d++)
    {
        const float p1 = _dataStatistics.p1[d];
        const float p99 = _dataStatistics.p99[d];

        float globalMean = 0.0f;
        for (int i = 0; i < _dataset.getNumRows(); i++)
        {
            const float value = _dataset(i, d);
            globalMean += clampToRange(value, p1, p99);
        }

        if (_dataset.getNumRows() > 0)
            globalMean /= _dataset.getNumRows();

        float localMean = 0.0f;
        for (const unsigned int idx : selection)
        {
            const float value = _dataset(idx, d);
            localMean += clampToRange(value, p1, p99);
        }

        if (!selection.empty())
            localMean /= selection.size();

        _selectionRanking[d] = std::abs(localMean - globalMean);
    }
}

void Model::computeStatistics()
{
    int numPoints = _dataset.getNumRows();
    int numDimensions = _dataset.getNumCols();

    _dataStatistics.means.clear();
    _dataStatistics.variances.clear();
    _dataStatistics.minRange.clear();
    _dataStatistics.maxRange.clear();
    _dataStatistics.ranges.clear();
    _dataStatistics.p1.clear();
    _dataStatistics.p99.clear();

    _dataStatistics.means.resize(numDimensions);
    _dataStatistics.variances.resize(numDimensions);
    _dataStatistics.minRange.resize(numDimensions, std::numeric_limits<float>::max());
    _dataStatistics.maxRange.resize(numDimensions, -std::numeric_limits<float>::max());
    _dataStatistics.ranges.resize(numDimensions, 0);
    _dataStatistics.p1.resize(numDimensions, 0);
    _dataStatistics.p99.resize(numDimensions, 0);

    for (int j = 0; j < numDimensions; j++)
    {
        // Compute mean
        float mean = 0;
        for (int i = 0; i < numPoints; i++)
        {
            float value = _dataset(i, j);

            if (value < _dataStatistics.minRange[j]) _dataStatistics.minRange[j] = value;
            if (value > _dataStatistics.maxRange[j]) _dataStatistics.maxRange[j] = value;
            mean += value;
        }
        mean /= numPoints;
        _dataStatistics.means[j] = mean;

        // Compute variance
        float variance = 0;
        for (int i = 0; i < numPoints; i++)
        {
            float x = _dataset(i, j) - mean;
            variance += x * x;
        }
        variance /= numPoints;
        _dataStatistics.variances[j] = variance;

        std::vector<float> values(numPoints); // Values reordered, don't use it afterward
        for (int i = 0; i < numPoints; i++)
            values[i] = _dataset(i, j);

        auto p1p99 = computePercentileRangeP1P99(values); // Reorders values, don't use it afterward
        _dataStatistics.p1[j] = p1p99.first;
        _dataStatistics.p99[j] = p1p99.second;

        qDebug() << "DIM: " << j << " - " << p1p99.first << p1p99.second;
    }
    for (int j = 0; j < numDimensions; j++)
    {
        _dataStatistics.ranges[j] = _dataStatistics.maxRange[j] - _dataStatistics.minRange[j];
        if (_dataStatistics.ranges[j] == 0) _dataStatistics.ranges[j] = 1;

        std::cout << j << ": " << "Means : " << _dataStatistics.means[j] << " Variances : " << _dataStatistics.variances[j] << " Min range : " << _dataStatistics.minRange[j] << " Max range : " << _dataStatistics.maxRange[j] << std::endl;
    }
}

} // namespace Explanation
