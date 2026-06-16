#include "Histogram.h"

Histogram::Histogram(int numBins) :
    _minRange(0),
    _maxRange(1),
    _range(1),
    _numNormalBins(std::max(1, numBins)),
    _numDataPoints(0),
    _highestBinValue(0),
    _bins(_numNormalBins + 2, 0)
{

}

int Histogram::getNumDataPoints()
{
    return _numDataPoints;
}

int Histogram::getHighestBinValue()
{
    return _highestBinValue;
}

const std::vector<int>& Histogram::getBins()
{
    return _bins;
}

int Histogram::getNumNormalBins() const
{
    return _numNormalBins;
}

bool Histogram::isOverflowBin(int binIndex) const
{
    return binIndex == 0 || binIndex == static_cast<int>(_bins.size()) - 1;
}

void Histogram::setRange(float min, float max)
{
    _minRange = min;
    _maxRange = max;
    _range = _maxRange - _minRange;

    if (_range <= 0.0f || std::isnan(_range))
    {
        _range = 1.0f;
        _maxRange = _minRange + _range;
    }

    std::fill(_bins.begin(), _bins.end(), 0);
    _numDataPoints = 0;
    _highestBinValue = 0;
}

void Histogram::addData(const std::vector<float>& values)
{
    for (int i = 0; i < values.size(); i++)
        addDataValue(values[i]);
}

void Histogram::addDataValue(float value)
{
    if (std::isnan(value)) {
        return;
    }

    int bin = 0;

    if (value < _minRange) {
        bin = 0; // low overflow
    }
    else if (value > _maxRange) {
        bin = static_cast<int>(_bins.size()) - 1; // high overflow
    }
    else {
        float nv = (value - _minRange) / _range;

        int normalBin = static_cast<int>(nv * static_cast<float>(_numNormalBins));

        // Handles value == _maxRange
        if (normalBin >= _numNormalBins)
            normalBin = _numNormalBins - 1;

        if (normalBin < 0) {
            normalBin = 0;
        }

        bin = normalBin + 1;
    }

    _bins[bin]++;
    _numDataPoints++;

    if (_bins[bin] > _highestBinValue) {
        _highestBinValue = _bins[bin];
    }
}
