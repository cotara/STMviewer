#include "diameterviewer.h"

#include <complex>
#include <fftw3.h>

DiameterViewer::DiameterViewer(QWidget *parent)
    : QWidget{parent}
{
    QVBoxLayout *diameterPlotLayout = new QVBoxLayout(this);
    diameterPlot = new QCustomPlot(this);
    spectrePlot = new QCustomPlot(this);
    diameterPlotLayout->addWidget(diameterPlot);
    diameterPlotLayout->addWidget(spectrePlot);

    diameterPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes | QCP::iSelectLegend | QCP::iSelectPlottables);
    diameterPlot->axisRect()->setupFullAxesBox();
    spectrePlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes | QCP::iSelectLegend | QCP::iSelectPlottables);
    spectrePlot->axisRect()->setupFullAxesBox();

    QFont legendFont = font();
    legendFont.setPointSize(10);
    diameterPlot->xAxis->setRangeLower(0);
    diameterPlot->xAxis->setRangeUpper(5000);
    diameterPlot->yAxis->setRangeLower(-2);
    diameterPlot->yAxis->setRangeUpper(2);
    diameterPlot->legend->setVisible(true);
    diameterPlot->legend->setFont(legendFont);
    diameterPlot->legend->setSelectedFont(legendFont);
    diameterPlot->legend->setSelectableParts(QCPLegend::spItems); // legend box shall not be selectable, only legend items

    spectrePlot->legend->setVisible(true);
    spectrePlot->legend->setFont(legendFont);
    spectrePlot->legend->setSelectedFont(legendFont);
    spectrePlot->legend->setSelectableParts(QCPLegend::spItems); // legend box shall not be selectable, only legend items

    connect(diameterPlot, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePress1(QMouseEvent*)));
    connect(diameterPlot, SIGNAL(mouseWheel(QWheelEvent*)), this, SLOT(mouseWheel1()));
    connect(spectrePlot, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePress2(QMouseEvent*)));
    connect(spectrePlot, SIGNAL(mouseWheel(QWheelEvent*)), this, SLOT(mouseWheel2()));
    connect(diameterPlot, SIGNAL(mouseDoubleClick(QMouseEvent*)), this, SLOT(graphDoubleClicked1()));
    connect(spectrePlot, SIGNAL(mouseDoubleClick(QMouseEvent*)), this, SLOT(graphDoubleClicked2()));

    m_plotTimer = new QTimer(this);
    m_plotTimer->setTimerType(Qt::PreciseTimer);
    m_plotTimer->setInterval(1000 / PlotFrequencyHz);
    connect(m_plotTimer, &QTimer::timeout, this, &DiameterViewer::flushPendingData);
    m_plotTimer->start();

    QPen m_pen;
    r1 = diameterPlot->addGraph();
    r2 = diameterPlot->addGraph();
    c1 = diameterPlot->addGraph();
    c2 = diameterPlot->addGraph();
    filteredR1Graph = diameterPlot->addGraph();
    filteredR2Graph = diameterPlot->addGraph();
    f1 = diameterPlot->addGraph();
    f2 = diameterPlot->addGraph();
    spec1 = spectrePlot->addGraph();
    spec2 = spectrePlot->addGraph();
    diameterPlot->setPlottingHint(QCP::phFastPolylines, true);
    spectrePlot->setPlottingHint(QCP::phFastPolylines, true);
    for(QCPGraph *graph : {r1, r2, c1, c2, filteredR1Graph, filteredR2Graph, f1, f2, spec1, spec2})
        graph->setAntialiased(false);
    r1->setName("Радиус Raw R1");
    r2->setName("Радиус Raw R2");
    c1->setName("Отклонение от центра по оси Х");
    c2->setName("Отклонение от центра по оси Y");
    filteredR1Graph->setName("Радиус Filt R1");
    filteredR2Graph->setName("Радиус Filt R2");
    f1->setName("FFT R1");
    f2->setName("FFT R2");
    spec1->setName("Спектр R1");
    spec2->setName("Спектр R2");
    m_pen.setWidth(1);
    m_pen.setColor("#ff5c5c");
    r1->setPen(m_pen);
    m_pen.setColor("#ad0000");
    r2->setPen(m_pen);

    m_pen.setWidth(2);
    m_pen.setColor("#fffd61");
    c1->setPen(m_pen);
    m_pen.setColor("#c7c500");
    c2->setPen(m_pen);

    m_pen.setColor("#6bff61");
    filteredR1Graph->setPen(m_pen);
    m_pen.setColor("#0bb300");
    filteredR2Graph->setPen(m_pen);

    m_pen.setColor("#66aeff");
    f1->setPen(m_pen);
    m_pen.setColor("#0054b3");
    f2->setPen(m_pen);

    m_pen.setColor("#bf80ff");
    spec1->setPen(m_pen);
    m_pen.setColor("#7c00fa");
    spec2->setPen(m_pen);
}

void DiameterViewer::addDataToGraph(const QVector<double>& r1Data, const QVector<double>& r2Data,const QVector<double>& c1Data, const QVector<double>& c2Data,const QVector<double>& filteredR1Data, const QVector<double>& filteredR2Data){
    const int size = r1Data.size();
    if(size == 0 || r2Data.size() != size || c1Data.size() != size || c2Data.size() != size || filteredR1Data.size() != size || filteredR2Data.size() != size)
        return;

    m_sampleBuffer.reserve(m_sampleBuffer.size() + size);
    for(int i = 0; i < size; ++i){
        m_sampleBuffer.append({r1Data.at(i), r2Data.at(i), c1Data.at(i), c2Data.at(i), filteredR1Data.at(i), filteredR2Data.at(i)});
    }
    emit bufferFillChanged(static_cast<int>(m_sampleBuffer.size() - m_bufferReadIndex));
}

void DiameterViewer::flushPendingData(){
    int bufferedPoints = static_cast<int>(m_sampleBuffer.size() - m_bufferReadIndex);
    if(!m_playbackStarted){
        if(bufferedPoints < TargetBufferedSamples)
            return;
        m_playbackStarted = true;
    }

    if(bufferedPoints <= 0){
        return;
    }

    const int pointsToDisplay = qMin(m_pointsPerUpdate, bufferedPoints);
    QVector<double> newX, newR1, newR2, newC1, newC2, newFilteredR1, newFilteredR2;
    newX.reserve(pointsToDisplay);
    newR1.reserve(pointsToDisplay);
    newR2.reserve(pointsToDisplay);
    newC1.reserve(pointsToDisplay);
    newC2.reserve(pointsToDisplay);
    newFilteredR1.reserve(pointsToDisplay);
    newFilteredR2.reserve(pointsToDisplay);

    for(int i = 0; i < pointsToDisplay; ++i){
        const DiameterSample &sample = m_sampleBuffer.at(m_bufferReadIndex++);
        const double x = lastIndex++;
        xDiameter.append(x);
        yr1.append(sample.r1);
        yr2.append(sample.r2);
        yc1.append(sample.c1);
        yc2.append(sample.c2);
        yFilteredR1.append(sample.filteredR1);
        yFilteredR2.append(sample.filteredR2);
        newX.append(x);
        newR1.append(sample.r1);
        newR2.append(sample.r2);
        newC1.append(sample.c1);
        newC2.append(sample.c2);
        newFilteredR1.append(sample.filteredR1);
        newFilteredR2.append(sample.filteredR2);
    }

    r1->addData(newX, newR1, true);
    r2->addData(newX, newR2, true);
    c1->addData(newX, newC1, true);
    c2->addData(newX, newC2, true);
    filteredR1Graph->addData(newX, newFilteredR1, true);
    filteredR2Graph->addData(newX, newFilteredR2, true);

    if(m_bufferReadIndex >= 4096 && m_bufferReadIndex * 2 >= m_sampleBuffer.size()){
        m_sampleBuffer.remove(0, m_bufferReadIndex);
        m_bufferReadIndex = 0;
    }

    filled += pointsToDisplay;
    emit bufferFillChanged(static_cast<int>(m_sampleBuffer.size() - m_bufferReadIndex));
    if(!m_diamPlotMode)
        realTimeDiameter();
    else
        collectDiameter();

    if(!xDiameter.isEmpty()){
        const double firstVisibleKey = xDiameter.first();
        r1->data()->removeBefore(firstVisibleKey);
        r2->data()->removeBefore(firstVisibleKey);
        c1->data()->removeBefore(firstVisibleKey);
        c2->data()->removeBefore(firstVisibleKey);
        filteredR1Graph->data()->removeBefore(firstVisibleKey);
        filteredR2Graph->data()->removeBefore(firstVisibleKey);
    }

    if(m_furieEnPlot){
        xFurie.clear();
        ySpectr1.clear();
        ySpectr2.clear();
        yFurieFiltered1.clear();
        yFurieFiltered2.clear();
        yf1.clear();
        yf2.clear();
        furie(&yr1,&ySpectr1,&yFurieFiltered1,m_furieLimit);
        furie(&yr2,&ySpectr2,&yFurieFiltered2,m_furieLimit);

        double freqX = 0;
        const double delta = 926.0/yr1.size(); //926 - частота генерации диаметров
        for (int i=0;i <ySpectr1.size();i++){
            freqX+=delta;
            xFurie.append(freqX);
        }

        yf1.append(yFurieFiltered1);
        yf2.append(yFurieFiltered2);
    }

    plotDiameter();
}

void DiameterViewer::clearGraphs(){
    lastIndex=0;
    filled=0;
    m_sampleBuffer.clear();
    m_bufferReadIndex=0;
    m_playbackStarted=false;
    m_diameterYRangeInitialized=false;
    m_spectreYRangeInitialized=false;
    clearDiameterVectors();
    for(QCPGraph *graph : {r1, r2, c1, c2, filteredR1Graph, filteredR2Graph, f1, f2, spec1, spec2})
        graph->data()->clear();
    emit bufferFillChanged(0);
}

void DiameterViewer::setAutoScaleY(bool enabled)
{
    m_autoScaleY = enabled;
    if(!enabled)
        return;

    diameterPlot->yAxis->rescale(true);
    spectrePlot->yAxis->rescale(true);
    diameterPlot->replot();
    spectrePlot->replot();
}

void DiameterViewer::plotDiameter()
{
    if(m_furieEnPlot){
        f1->setData(xDiameter,yf1);
        f2->setData(xDiameter,yf2);
        spec1->setData(xFurie,ySpectr1);
        spec2->setData(xFurie,ySpectr2);
    }
    else{
        f1->data()->clear();
        f2->data()->clear();
    }
    if(m_diamEnPlot){
        r1->setVisible(true);
        r2->setVisible(true);
    }
    else{
        r1->setVisible(false);
        r2->setVisible(false);
    }

    if(m_offsetsEnPlot){
        c1->setVisible(true);
        c2->setVisible(true);
    }
    else{
        c1->setVisible(false);
        c2->setVisible(false);
    }
    if(m_filteredEnPlot){
        filteredR1Graph->setVisible(true);
        filteredR2Graph->setVisible(true);
    }
    else{
        filteredR1Graph->setVisible(false);
        filteredR2Graph->setVisible(false);
    }

    if(m_furieEnPlot){
        f1->setVisible(true);
        f2->setVisible(true);
        spec1->setVisible(true);
        spec2->setVisible(true);
    }
    else{
        f1->setVisible(false);
        f2->setVisible(false);
        spec1->setVisible(false);
        spec2->setVisible(false);
    }

    if(!xDiameter.isEmpty()){
        if(!m_diamPlotMode)
            diameterPlot->xAxis->setRange(xDiameter.last(), m_window, Qt::AlignRight);
        else
            diameterPlot->xAxis->setRange(xDiameter.first(), xDiameter.last());
    }
    if(m_autoScaleY || !m_diameterYRangeInitialized){
        diameterPlot->yAxis->rescale(true);
        m_diameterYRangeInitialized = true;
    }
    if(m_furieEnPlot && (m_autoScaleY || !m_spectreYRangeInitialized)){
        spectrePlot->yAxis->rescale(true);
        m_spectreYRangeInitialized = true;
    }
    diameterPlot->replot(QCustomPlot::rpQueuedReplot);

    if(m_furieEnPlot)
        spectrePlot->replot(QCustomPlot::rpQueuedReplot);
}

void DiameterViewer::realTimeDiameter(){
    int overload = filled-m_window;         //Если данных больше, чем окно, отрезаем хвост
    if(overload>=0){
        if(yr1.size()>overload){            //Если то, сколько надо отрезать с конца больше размера вектора, режем
            xDiameter.remove(0,overload);
            yr1.remove(0,overload);
            yr2.remove(0,overload);
            yc1.remove(0,overload);
            yc2.remove(0,overload);
            yFilteredR1.remove(0,overload);
            yFilteredR2.remove(0,overload);
            if(yf1.size() >= overload)
                yf1.remove(0,overload);
            if(yf2.size() >= overload)
                yf2.remove(0,overload);
            filled-=overload;
        }
        else{//Иначе, режем все
            clearDiameterVectors();
            filled=0;
        }
    }
}

void DiameterViewer::collectDiameter(){
    //m_ManagementWidget->m_DiameterTransmition->collectCountLabel->setNum(filled);   //Выводим, сколько точек уже приянто
}

void DiameterViewer::furie(QVector<double> *in, QVector<double> *spectr, QVector<double> *out, double  cutOfFreq){

    int size = in->size();
    double decr;//на сколько Дб надо опустить
    double re,im;
    QVector<std::complex<double> > dataIn, dataSpectr(size,0),dataOut(size,0);

    for (int i =0;i<size;i++)
        dataIn.append(in->at(i));

    // создаем план прямого преобазования фурье
    fftw_plan plan=fftw_plan_dft_1d(size, (fftw_complex*) &dataIn[0], (fftw_complex*) &dataSpectr[0], FFTW_FORWARD, FFTW_ESTIMATE);
    fftw_execute(plan);
    fftw_destroy_plan(plan);

    //Преобразуем выход фурья в децибелы
    //Фильтрация
    for (int i=0;i<size/2+1;i++){
        spectr->append(10*std::log10(sqrt(dataSpectr.at(i).real()*dataSpectr.at(i).real() + dataSpectr.at(i).imag()*dataSpectr.at(i).imag())));
        if(spectr->at(i)>cutOfFreq && i>0){
            decr = (spectr->at(i)-cutOfFreq)/10;
            re = dataSpectr.at(i).real()/(pow(10,decr));
            im = dataSpectr.at(i).real()/(pow(10,decr));
            dataSpectr[i].real(re);
            dataSpectr[i].imag(im);
            dataSpectr[size-i-1].real(re);
            dataSpectr[size-i-1].imag(im);
            (*spectr)[i] = 10*std::log10(sqrt(dataSpectr.at(i).real()*dataSpectr.at(i).real() + dataSpectr.at(i).imag()*dataSpectr.at(i).imag()));
        }
        //y2Temp_.append(10*std::log10(sqrt(dataOut.at(i).real()*dataOut.at(i).real() + dataOut.at(i).imag()*dataOut.at(i).imag())));
    }

    // создаем план обратного преобазования фурье
    fftw_plan plan2=fftw_plan_dft_1d(dataOut.size(), (fftw_complex*) &dataSpectr[0], (fftw_complex*) &dataOut[0], FFTW_BACKWARD , FFTW_ESTIMATE);
    fftw_execute(plan2);
    fftw_destroy_plan(plan2);

    for (int i=0;i<size;i++)
        out->append(dataOut.at(i).real()/size);
}

void DiameterViewer::clearDiameterVectors(){
    yr1.clear();
    yr2.clear();
    yc1.clear();
    yc2.clear();
    yFilteredR1.clear();
    yFilteredR2.clear();
    yf1.clear();
    yf2.clear();
    ySpectr1.clear();
    ySpectr2.clear();
    xDiameter.clear();
    xFurie.clear();
}


void DiameterViewer::mouseWheel1(){
    // if an axis is selected, only allow the direction of that axis to be zoomed
    // if no axis is selected, both directions may be zoomed

    if (diameterPlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
        diameterPlot->axisRect()->setRangeZoom(diameterPlot->xAxis->orientation());

    else if (diameterPlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
        diameterPlot->axisRect()->setRangeZoom(diameterPlot->yAxis->orientation());

    else
        diameterPlot->axisRect()->setRangeZoom(Qt::Horizontal|Qt::Vertical);
}
void DiameterViewer::mouseWheel2(){

    if (spectrePlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
        spectrePlot->axisRect()->setRangeZoom(spectrePlot->xAxis->orientation());

    else if (spectrePlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
        spectrePlot->axisRect()->setRangeZoom(spectrePlot->yAxis->orientation());

    else
        spectrePlot->axisRect()->setRangeZoom(Qt::Horizontal|Qt::Vertical);
}

void DiameterViewer::mousePress1(QMouseEvent *){
    if(diameterPlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
        diameterPlot->axisRect()->setRangeDrag(Qt::Horizontal);
    else if(diameterPlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
        diameterPlot->axisRect()->setRangeDrag(Qt::Vertical);
    else
        diameterPlot->axisRect()->setRangeDrag(Qt::Horizontal|Qt::Vertical);
}

void DiameterViewer::mousePress2(QMouseEvent *){
    if(spectrePlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
        spectrePlot->axisRect()->setRangeDrag(Qt::Horizontal);
    else if(spectrePlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
        spectrePlot->axisRect()->setRangeDrag(Qt::Vertical);
    else
        spectrePlot->axisRect()->setRangeDrag(Qt::Horizontal|Qt::Vertical);
}

void DiameterViewer::graphDoubleClicked1(){
    spectrePlot->setVisible(spectrePlot->isHidden());
    diameterPlot->show();
}

void DiameterViewer::graphDoubleClicked2(){
    diameterPlot->setVisible(diameterPlot->isHidden());
    spectrePlot->show();
}
