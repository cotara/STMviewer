#include "diametertransmition.h"
#include <QMessageBox>

DiameterTransmition::DiameterTransmition(QWidget *parent): CollapsibleGroupBox(parent){

    setTitle("График диаметра");
    layout = new QVBoxLayout(this);
    windowSizeLayout = new QHBoxLayout();
    reqFreqLayout = new QHBoxLayout();
    sliderLayout = new QHBoxLayout();
    radioLayout = new QHBoxLayout();
    colectLayout = new QHBoxLayout();
    pointsPerUpdateLayout = new QHBoxLayout();
    movingAverageWindowLayout = new QHBoxLayout();
    movingAverageLayout = new QVBoxLayout();

    QGroupBox *modeGroup = new QGroupBox("Режим", this);
    QVBoxLayout *modeLayout = new QVBoxLayout(modeGroup);
    QGroupBox *displayGroup = new QGroupBox("Что выводить", this);
    QHBoxLayout *displayLayout = new QHBoxLayout(displayGroup);
    QGroupBox *medianFilterGroup = new QGroupBox("Медианный фильтр", this);
    QHBoxLayout *medianFilterLayout = new QHBoxLayout(medianFilterGroup);
    QGroupBox *fftGroup = new QGroupBox("FFT", this);
    QVBoxLayout *fftLayout = new QVBoxLayout(fftGroup);
    QGroupBox *transmissionGroup = new QGroupBox("Передача данных", this);
    QVBoxLayout *transmissionLayout = new QVBoxLayout(transmissionGroup);

    gettingDiameterButton = new QPushButton("Получать радиус");
    gettingDiameterButton->setCheckable(true);
    //gettingDiameterButton->setEnabled(false);



    diemetersCheckBox = new QCheckBox("Радиус Raw",this);
    connect(diemetersCheckBox, &QCheckBox::checkStateChanged, this,&DiameterTransmition::diameterCheckChanged);
    filteredRadiusCheckBox = new QCheckBox("Радиус Filt", this);
    connect(filteredRadiusCheckBox, &QCheckBox::checkStateChanged, this, &DiameterTransmition::filteredCheckChanged);
    centersCheckBox= new QCheckBox("Смещения",this);
    connect(centersCheckBox, &QCheckBox::checkStateChanged, this,&DiameterTransmition::offsetsCheckChanged);
    medianFilterCheckbox = new QCheckBox("Включить фильтр",this);

    windowSizeSpinbox = new QSpinBox(this);
    windowSizeSpinbox->setEnabled(false);
    reqFreqSpinbox = new QSpinBox(this);

    windowSizeLabel = new QLabel ("Окно фильтра", this);
    reqFreqLabel = new QLabel ("Периодичность запросов, раз/с", this);

    //Выбор режима
    continiousMode = new QRadioButton("Реальное время",this);
    collectMode = new QRadioButton("Накопительный режим",this);
    radioLayout->addWidget(continiousMode);
    radioLayout->addWidget(collectMode);
    modeLayout->addLayout(radioLayout);

    //Окно просмотра по оси Х
    xWindow = new QSlider(Qt::Horizontal,this);
    xWindow->setMinimum(1000);
    xWindow->setMaximum(10000);
    xWindow->setValue(5000);
    xWindowsLabel = new QLabel("Окно отображения");
    sliderValue = new QLabel("5000");
    sliderValue->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    sliderLayout->addWidget(xWindowsLabel);
    sliderLayout->addWidget(xWindow);
    sliderLayout->addWidget(sliderValue);
    transmissionLayout->addLayout(sliderLayout);

    //Автоматический масштаб по оси Y
    autoScaleYButton = new QPushButton("Автомасштаб Y", this);
    autoScaleYButton->setCheckable(true);
    autoScaleYButton->setChecked(false);

    //Выбор что выводить на график
    displayLayout->addWidget(diemetersCheckBox);
    displayLayout->addWidget(filteredRadiusCheckBox);
    displayLayout->addWidget(centersCheckBox);

    //Настройки медианного фильтра
    windowSizeLayout->addWidget(windowSizeLabel);
    windowSizeLayout->addWidget(windowSizeSpinbox);
    medianFilterLayout->addWidget(medianFilterCheckbox);
    medianFilterLayout->addLayout(windowSizeLayout);

    //Настройки скользящего среднего
    movingAverageGroup = new QGroupBox("Скользящее среднее", this);
    movingAverageCheckBox = new QCheckBox("Включить фильтр", movingAverageGroup);
    movingAverageWindowSpinbox = new QSpinBox(movingAverageGroup);
    movingAverageWindowSpinbox->setEnabled(false);
    movingAverageWindowSpinbox->setRange(1, 10000);
    movingAverageWindowSpinbox->setValue(100);
    movingAverageWindowSpinbox->setSuffix(" точек");
    movingAverageWindowLayout->addWidget(new QLabel("Окно", movingAverageGroup));
    movingAverageWindowLayout->addWidget(movingAverageWindowSpinbox);
    movingAverageWindowLayout->insertWidget(0, movingAverageCheckBox);
    movingAverageLayout->addLayout(movingAverageWindowLayout);
    movingAverageGroup->setLayout(movingAverageLayout);

    windowSizeSpinbox->setRange(3,9999);
    windowSizeSpinbox->setValue(101);
    windowSizeSpinbox->setSingleStep(2);
    reqFreqSpinbox->setRange(1,50);
    reqFreqSpinbox->setValue(5);

    //Частота опроса
    reqFreqLayout->addWidget(reqFreqLabel);
    reqFreqLayout->addWidget(reqFreqSpinbox);
    transmissionLayout->addLayout(reqFreqLayout);

    //Накопительный режим
    collectLabel = new QLabel("Собрано точек",this);
    collectCountLabel = new QLabel("-",this);
    colectLayout->addWidget(collectLabel);
    colectLayout->addWidget(collectCountLabel);
    modeLayout->addLayout(colectLayout);

    //Количество точек, добавляемых на график за одно обновление
    decreasePointsButton = new QPushButton("-", this);
    increasePointsButton = new QPushButton("+", this);
    pointsPerUpdateValueLabel = new QLabel("50", this);
    decreasePointsButton->setFixedWidth(30);
    increasePointsButton->setFixedWidth(30);
    pointsPerUpdateLayout->addWidget(new QLabel("Точек за обновление", this));
    pointsPerUpdateLayout->addWidget(decreasePointsButton);
    pointsPerUpdateLayout->addWidget(pointsPerUpdateValueLabel);
    pointsPerUpdateLayout->addWidget(increasePointsButton);
    transmissionLayout->addLayout(pointsPerUpdateLayout);

    bufferFillValueLabel = new QLabel("0", this);
    pointsPerUpdateLayout->addWidget(new QLabel("В буфере", this));
    pointsPerUpdateLayout->addWidget(bufferFillValueLabel);

    //ФУРЬЕ
    furieLimitLayout = new QHBoxLayout();
    furieCheckbox = new QCheckBox("Преобразование фурье",this);
    furieLimitSpinbox = new  QSpinBox(this);
    furieLimitSpinbox->setValue(20);
    furieLimitLabel = new QLabel("Амплитуда среза, Дб", this);
    furieLimitLayout->addWidget(furieLimitLabel);
    furieLimitLayout->addWidget(furieLimitSpinbox);
    fftLayout->addWidget(furieCheckbox);
    fftLayout->addLayout(furieLimitLayout);
    connect(furieCheckbox, &QCheckBox::checkStateChanged, this,&DiameterTransmition::furieCheckChanged);

    //КНОПКА
    QHBoxLayout *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addWidget(gettingDiameterButton);
    buttonsLayout->addWidget(autoScaleYButton);
    transmissionLayout->addLayout(buttonsLayout);

    //Вывод диаметров
    r1Label = new QLabel("R1: ",this);
    r2Label = new QLabel("R2: ",this);
    r1ValueLabel = new QLabel(this);
    r2ValueLabel = new QLabel(this);
    QHBoxLayout *radiusValuesLayout = new QHBoxLayout();
    radiusValuesLayout->addWidget(r1Label);
    radiusValuesLayout->addWidget(r1ValueLabel);
    radiusValuesLayout->addWidget(r2Label);
    radiusValuesLayout->addWidget(r2ValueLabel);
    transmissionLayout->addLayout(radiusValuesLayout);
    r1ValueLabel->setObjectName("BigLabel");
    r2ValueLabel->setObjectName("BigLabel");

    layout->addWidget(modeGroup);
    layout->addWidget(displayGroup);
    layout->addWidget(medianFilterGroup);
    layout->addWidget(movingAverageGroup);
    layout->addWidget(fftGroup);
    layout->addWidget(transmissionGroup);



    /********************************КОННЕКТЫ*********************************************************/
    connect(gettingDiameterButton,&QPushButton::clicked,this,[=](bool checked){
        if(diemetersCheckBox->isChecked() || filteredRadiusCheckBox->isChecked()
                || centersCheckBox->isChecked() || furieCheckbox->isChecked()){
            emit getDiameterChanged(checked);
            continiousMode->setEnabled(!checked);
            collectMode->setEnabled(!checked);
        }
        else{
            QMessageBox::warning(this, "Внимание!", "Не выбрано данных для вывода!",QMessageBox::Ok);
            gettingDiameterButton->setChecked(false);
        }
    });
    connect(reqFreqSpinbox, QOverload<int>::of(&QSpinBox::valueChanged),this,[=](int i){ emit reqFreqValueChanged(i); });

    connect(xWindow, &QSlider::valueChanged,this,[=](int value) {sliderValue->setNum(value); emit xWindowChanged(value);});
    connect(autoScaleYButton, &QPushButton::toggled, this, &DiameterTransmition::autoScaleYChanged);
    connect(decreasePointsButton, &QPushButton::clicked, this, [this]{
        const int count = qMax(1, pointsPerUpdateValueLabel->text().toInt() - 1);
        pointsPerUpdateValueLabel->setNum(count);
        emit pointsPerUpdateChanged(count);
    });
    connect(increasePointsButton, &QPushButton::clicked, this, [this]{
        const int count = pointsPerUpdateValueLabel->text().toInt() + 1;
        pointsPerUpdateValueLabel->setNum(count);
        emit pointsPerUpdateChanged(count);
    });
    connect(medianFilterCheckbox, &QCheckBox::checkStateChanged,windowSizeSpinbox,&QSpinBox::setEnabled);
    connect(medianFilterCheckbox, &QCheckBox::toggled, this, &DiameterTransmition::medianFilterEnabledChanged);
    connect(windowSizeSpinbox, QOverload<int>::of(&QSpinBox::valueChanged),this,[=](int value){
        if((value % 2) == 0)
            windowSizeSpinbox->setValue(value + 1);
        else
            emit windowSizeChanged(value);
    });
    connect(movingAverageCheckBox, &QCheckBox::toggled, movingAverageWindowSpinbox, &QSpinBox::setEnabled);
    connect(movingAverageCheckBox, &QCheckBox::toggled, this, &DiameterTransmition::movingAverageEnabledChanged);
    connect(movingAverageWindowSpinbox, QOverload<int>::of(&QSpinBox::valueChanged), this, &DiameterTransmition::movingAverageWindowChanged);
    connect(furieLimitSpinbox, QOverload<int>::of(&QSpinBox::valueChanged),this,[=](int i){  emit furieLimitChanged(i);});

    connect(continiousMode, &QRadioButton::clicked,this,[=](bool checked){
        emit diameterModeChanged(false);
        collectMode->setChecked(!checked);
        collectLabel->setVisible(!checked);
        collectCountLabel->setVisible(!checked);
    });
    connect(collectMode, &QRadioButton::clicked,this,[=](bool checked){
        emit diameterModeChanged(true);
        continiousMode->setChecked(!checked);
        collectLabel->setVisible(checked);
        collectCountLabel->setVisible(checked);
    });

    continiousMode->click();

}
