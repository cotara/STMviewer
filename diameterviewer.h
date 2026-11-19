#ifndef DIAMETERVIEWER_H
#define DIAMETERVIEWER_H

#include <QWidget>
#include <QVBoxLayout>
#include <QTimer>
#include "qcustomplot/qcustomplot.h"

class DiameterViewer : public QWidget
{
    Q_OBJECT
public:
    explicit DiameterViewer(QWidget *parent = nullptr);

public slots:
    void addDataToGraph(const QVector<double> &r1, const QVector<double> &r2, const QVector<double> &c1, const QVector<double> &c2, const QVector<double> &filteredR1, const QVector<double> &filteredR2);
    void clearGraphs();
    void setDiamEnPlot(bool en){m_diamEnPlot = en;}
    void setOffsetsEnPlot(bool en){m_offsetsEnPlot = en;}
    void setFilteredEnPlot(bool en){m_filteredEnPlot = en;}
    void setFurieEnPlot(bool en){m_furieEnPlot = en;}
    void setDiamPlotMode(bool en){m_diamPlotMode = en; clearGraphs();}
    void setWindow(int val){m_window = val;}
    void setFurieFreq(double val){m_furieLimit = val;}
    void setAutoScaleY(bool enabled);
    void setPointsPerUpdate(int count){m_pointsPerUpdate = qMax(1, count);}
signals:
    void bufferFillChanged(int count);

private:
    struct DiameterSample {
        double r1;
        double r2;
        double c1;
        double c2;
        double filteredR1;
        double filteredR2;
    };

    static constexpr int PlotFrequencyHz = 15;
    static constexpr int SampleFrequencyHz = 926;
    static constexpr int TargetBufferMilliseconds = 500;
    static constexpr int TargetBufferedSamples = SampleFrequencyHz * TargetBufferMilliseconds / 1000;

    QCustomPlot *diameterPlot,*spectrePlot;
    QTimer *m_plotTimer = nullptr;
    QVector<DiameterSample> m_sampleBuffer;
    qsizetype m_bufferReadIndex = 0;
    bool m_playbackStarted = false;
    int m_pointsPerUpdate = 50;
    void plotDiameter();
    QCPGraph *r1=nullptr,*r2=nullptr,*c1=nullptr,*c2=nullptr,*filteredR1Graph=nullptr,*filteredR2Graph=nullptr,*f1=nullptr,*f2=nullptr,*spec1=nullptr,*spec2=nullptr;
    bool m_diamEnPlot=false, m_offsetsEnPlot=false, m_filteredEnPlot = false,m_furieEnPlot = false;
    bool m_diamPlotMode = false;
    bool m_autoScaleY = false;
    bool m_diameterYRangeInitialized = false;
    bool m_spectreYRangeInitialized = false;
    int m_window=1000;
    double m_furieLimit=3;
    QVector<double> xDiameter,yr1,yr2,yc1,yc2,yFilteredR1,yFilteredR2,yf1,yf2;//То, что выводится на график
    QVector<double> xFurie,ySpectr1,ySpectr2,yFurieFiltered1,yFurieFiltered2;//Фурье
    int lastIndex=0, filled = 0;

private slots:
    void furie(QVector<double> *in, QVector<double> *spectr, QVector<double> *out, double  cutOfFreq);
    void realTimeDiameter();
    void clearDiameterVectors();
    void collectDiameter();
    void mouseWheel1();
    void mouseWheel2();
    void mousePress1(QMouseEvent *event);
    void mousePress2(QMouseEvent *event);
    void graphDoubleClicked1();
    void graphDoubleClicked2();
    void flushPendingData();
};

#endif // DIAMETERVIEWER_H
