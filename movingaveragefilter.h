#ifndef MOVINGAVERAGEFILTER_H
#define MOVINGAVERAGEFILTER_H

#include <QVector>

class MovingAverageFilter
{
public:
    explicit MovingAverageFilter(int windowSize = 1);

    double process(double value);
    QVector<double> process(const QVector<double> &values);

    void setWindowSize(int windowSize);
    int windowSize() const;

    void reset();

private:
    QVector<double> m_buffer;
    int m_windowSize = 1;
    int m_nextIndex = 0;
    double m_sum = 0.0;
};

#endif // MOVINGAVERAGEFILTER_H
