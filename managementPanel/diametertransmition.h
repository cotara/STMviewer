#ifndef DIAMETERTRANSMITION_H
#define DIAMETERTRANSMITION_H

#include <QGroupBox>
#include <QObject>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QProgressBar>
#include <QRadioButton>
#include "collapsiblegroupbox.h"

class DiameterTransmition : public CollapsibleGroupBox
{
    Q_OBJECT
public:
    DiameterTransmition(QWidget *parent);

    QPushButton *gettingDiameterButton, *autoScaleYButton, *decreasePointsButton, *increasePointsButton;
    QCheckBox *diemetersCheckBox, *filteredRadiusCheckBox, *centersCheckBox,*medianFilterCheckbox, *furieCheckbox, *movingAverageCheckBox;
    QGroupBox *movingAverageGroup;
    QSpinBox *windowSizeSpinbox, *reqFreqSpinbox, *furieLimitSpinbox, *movingAverageWindowSpinbox;
    QSlider *xWindow;
    QRadioButton *continiousMode, *collectMode;
    QLabel *r1ValueLabel,*r2ValueLabel;
    QLabel *collectCountLabel, *pointsPerUpdateValueLabel, *bufferFillValueLabel;

public slots:
    bool isButtonChecked(){return gettingDiameterButton->isChecked();};
private:
    QVBoxLayout *layout, *movingAverageLayout;
    QHBoxLayout *windowSizeLayout,*reqFreqLayout,*sliderLayout,*radioLayout,*colectLayout,*pointsPerUpdateLayout,*furieLimitLayout,*movingAverageWindowLayout;
    QLabel *windowSizeLabel, *reqFreqLabel,*xWindowsLabel,*sliderValue, *furieLimitLabel;
    QLabel *r1Label,*r2Label;
    QLabel *collectLabel;

signals:
    void diameterCheckChanged(int state);
    void offsetsCheckChanged(int state);
    void filteredCheckChanged(int state);
    void medianFilterEnabledChanged(bool enabled);
    void movingAverageEnabledChanged(bool enabled);
    void movingAverageWindowChanged(int windowSize);
    void autoScaleYChanged(bool enabled);
    void pointsPerUpdateChanged(int count);
    void furieCheckChanged(int state);
    void getDiameterChanged(int state);
    void reqFreqValueChanged(int value);
    void xWindowChanged(int value);
    void diameterModeChanged(bool mode);
    void windowSizeChanged(int value);
    void furieLimitChanged(int value);
};

#endif // DIAMETERTRANSMITION_H
