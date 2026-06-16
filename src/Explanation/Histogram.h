#pragma once

#include <vector>
#include <QDebug>

class Histogram
{
public:
    Histogram(int numBins);

    int getNumDataPoints();
    int getHighestBinValue();
    const std::vector<int>& getBins();

    int getNumNormalBins() const;
    bool isOverflowBin(int binIndex) const;

    void setRange(float min, float max);
    void addData(const std::vector<float>& values);
    void addDataValue(float value);

private:
    float _minRange;
    float _maxRange;
    float _range;

    int _numNormalBins;
    int _numDataPoints;
    int _highestBinValue;

    // bin 0                  = low overflow, values < _minRange
    // bins 1.._numNormalBins = regular bins
    // last bin               = high overflow, values > _maxRange
    std::vector<int> _bins;
};
