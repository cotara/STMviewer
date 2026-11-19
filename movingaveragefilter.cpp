#include "movingaveragefilter.h"

#include <QtGlobal>

MovingAverageFilter::MovingAverageFilter(int windowSize)
{
    setWindowSize(windowSize);
}

double MovingAverageFilter::process(double value)
{
    if (m_buffer.size() < m_windowSize) {
        m_buffer.append(value);
        m_sum += value;
        return m_sum / m_buffer.size();
    }

    m_sum -= m_buffer[m_nextIndex];
    m_buffer[m_nextIndex] = value;
    m_sum += value;

    m_nextIndex = (m_nextIndex + 1) % m_windowSize;

    return m_sum / m_windowSize;
}

QVector<double> MovingAverageFilter::process(const QVector<double> &values)
{
    QVector<double> result;
    result.reserve(values.size());

    for (double value : values)
        result.append(process(value));

    return result;
}

void MovingAverageFilter::setWindowSize(int windowSize)
{
    m_windowSize = qMax(1, windowSize);
    reset();
}

int MovingAverageFilter::windowSize() const
{
    return m_windowSize;
}

void MovingAverageFilter::reset()
{
    m_buffer.clear();
    m_buffer.reserve(m_windowSize);
    m_nextIndex = 0;
    m_sum = 0.0;
}
