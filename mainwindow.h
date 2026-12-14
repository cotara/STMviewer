#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QInputDialog>
#include "transport\serialsettings.h"

#include "console.h"
#include <QTimer>
#include <QVBoxLayout>
#include "transport\slip.h"
#include "console.h"
#include "QLabel"
#include "QSpinBox"
#include "QCheckBox"
#include "QComboBox"
#include "QGroupBox"
#include "shotviewer.h"
#include "firfilter.h"
#include "movingaveragefilter.h"
#include "diameterviewer.h"
#include "shadowSettings\settingsshadowsfinddialog.h"
#include "managementPanel\managementwidget.h"
#include "shadowSettings\catchdatadialog.h"
#include "qcustomplot/qcustomplot.h"
#include <QRandomGenerator>
#include "savelog.h"
// answer status
const unsigned short FAIL             = 0x0000;
const unsigned short OK               = 0x0101;
const unsigned short DATA_READY       = 0xFFF1;
const unsigned short NO_DATA_READY    = 0xFFFF;

// commands
const char ASK_MCU          = 0x41;
const char REQUEST_MODEL    = 0x55;
const char REQUEST_STATUS   = 0x50;
const char REQUEST_POINTS   = 0x70;
const char WRITE_POINTS     = 0x74;
const char CH_ORDER         = 0x81;
const char CH1              = 0x01;
const char CH2              = 0x02;
const char CH3              = 0x04;
const char CH4              = 0x08;
const char LAZER1_SET       = 0x10;
const char LAZER2_SET       = 0x11;
const char LAZERS_SAVE      = 0x12;
const char LEFT_BORDER_SET  = 0x13;
const char RIGHT_BORDER_SET = 0x14;
const char COMP_CH1_SET     = 0x15;
const char COMP_CH2_SET     = 0x16;
const char OFFSET_GREEN_SET = 0x20;
const char OFFSET_BLUE_SET  = 0x21;
const char MULTY_LASER_MODE = 0x22;
const char NEWSHADFINDPAR   = 0x17;
const char REQUEST_DIAMETER = 0x72;

//Статус:
//8 экстремумов         16 байт         все модели
//************************************************
//2 ошибки              4 байт         все модели
//************************************************
//6 значений кнопок     12 байт         все модели
//************************************************
//4 значения ср. и дл.  8 байт         все модели кроме 200
//************************************************
//12 значений ср. и дл.  24 байт         200
//************************************************
//2 значения оффсеты   4 байт          20,40,50
//************************************************
//4 центры и диаметры  32 байт         все модели

class QSerialPort;
class QTimer;
class Transp;
class StatusBar;
enum class ExchangeState {
    Stopped,        // COM-порт закрыт, опрос выключен

    WaitIsOnline,   // Отправили запрос на онлайн
    Onlined,        // Ответ - онлайн

    WaitStatus,     // Отправили REQUEST_STATUS. Ждем статус
    Statused,       // Пришел ответ на статус

    WaitPoints,     // Отправили REQUEST_POINTS(N). ждем точки
    Pointsed        // Пришли точки
};
namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void toDeveloperMode();
    void startMainExchange();
    void on_settings_triggered();
    void on_connect_triggered();
    void on_disconnect_triggered();
    void sendByteToMK(char dst, int dataByte, const QString &msg);
    void sendVectorToMK(char dst, QVector<double> dataV, const QString &msg);
    void chOrderSend(int);
    int countCheckedCH(void);
    void getButtonClicked(bool checked);
    void selectShot();
    void on_clearButton();

    //Slip handlers
    void handlerTranspAnswerReceive(QByteArray &bytes);
    void handlerTranspError();
    void reSentInc();
    void handlerTimer();

    //отрисовка таблицы
    void fillTable(QCPGraphDataContainer &dataMap);

    //Изменение настроек расчетов
    void settingsChanged();

    void saveHistory(QString &dirname);     //Запись лога
    void loadHistory();             //Чтение лога

    void onCtrlF5Pressed();

private:
    Ui::MainWindow *ui;
    SerialSettings *settings_ptr;
    QSerialPort *serial;
    Slip *m_slip;
    Transp *m_transp;
    QTimer *m_timer;

    QVector <double> fromBytes(QByteArray &bytes);
    //Интерфейс
    QVBoxLayout *layoutV;
    ManagementWidget *m_ManagementWidget;
    QTableWidget *m_table;
    Console *m_console;
    QTabWidget *m_tab;

    ShotViewer *viewer;
    DiameterViewer *d_viewer;
    firFilter *filter;
    SettingsShadowsFindDialog *ShadowSettings;
    StatusBar *statusBar;
    SaveLog *log;

    QLabel *tableSizeLabel;
    QSpinBox  *tableSizeSpinbox;

    //Переменные
    QList<QMap<int,QByteArray>> shots;
    int shotCountRecieved=0;                                        //Текущее количество отмеченных каналов и текущее количество принятых шотов
    int countAvaibleDots=0,countWaitingDots=0;           //Размер рабиения (100 по умолчанию), количество доступных точек в плате, количество ожидаемых точек от платы
    int signalSize = 10800;
    int countRecievedDots=0, channelsOrder=10;                    //Количество полученных точек, последовательность каналов, отправляемая в плату
    QVector<double> shadowsCh1,shadowsCh2,shadowsCh1Plis,shadowsCh2Plis;
    QVector<double> diameter, diameterPlis;
    QVector<double> finalDiamCenters{0,0,0,0};
    QVector<double> tempPLISextremums1{3735,3795,5135,5191},tempPLISextremums2{973,1035,3010,3078};
    int tableSize=100;
    bool m_online = false;

    //Работа с файлами
    QDir *dir;
    QString dirnameDefault = "log";
    QString filename;

    QByteArray endShotLine = QByteArray::fromRawData("\xFF\x00\xFF\x00", 4);
    QByteArray endChannelLine = QByteArray::fromRawData("\xFE\x00\xFE\x00", 4);
    union conversation_t{
        char ch[8];
        double d;
    };
    union charToShort_t{
        char ch[2];
        unsigned short sh;
    };
    charToShort_t charToShort;
    conversation_t charToDouble;

    //Построение диаметров
    QCustomPlot* diametersPlot, *spectrePlot;
    void plotDiameter();
    void realTimeDiameter();
    void collectDiameter();
    void furie( QVector<double> *in,QVector<double> *spectr,QVector<double> *out, double  cutOfFreq);

    void clearDiameterVectors();
    QVector<double> xDiameter,yr1,yr2,yc1,yc2,ym1,ym2,yf1,yf2;//То, что выводится на график
    QVector<double> xFurie,ySpectr1,ySpectr2,yFurieFiltered1,yFurieFiltered2;//Фурье
    QVector<double> shadowsFromMCU,r1FromMCU,r2FromMCU,c1FromMCU,c2FromMCU,filteredR1FromMCU,filteredR2FromMCU;//То, что приходит с MCU
    int filled = 0,lastIndex=0;
    int m_windowSize, m_furieLimit = 20;
    bool diameterMode=false;
    bool m_medianFilterEnabled=false;
    bool m_movingAverageEnabled=false;
    MovingAverageFilter m_movingAverageR1;
    MovingAverageFilter m_movingAverageR2;

   const QVector<double> ldm20Params = {5320,5320,207400,207400,73400,73400};
   const QVector<double> ldm50Params = {3750,3750,283500,283500,56400,56400};
   const double ldm20Res = 4, ldm50Res = 9.325, ldm120Res = 40, ldm121Res = 20;
   int ldmModel = 20;
   QVector<int> shiftFactor={0,0};
   QVector<double> ldmGeomParams = ldm20Params;
   char errorCh1=0, errorCh2=0;
   bool wordLen=false, shotHasInvalidSize=false;

   ExchangeState comSt = ExchangeState::Stopped;

};

#endif // MAINWINDOW_H
