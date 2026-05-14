#ifndef SERVER_H
#define SERVER_H

#include <QMainWindow>
#include <QUdpSocket>
#include <QMap>
#include <QVector>
#include <QColor>

class QCustomPlot;

class CpuServer : public QMainWindow
{
    Q_OBJECT
public:
    explicit CpuServer(QWidget *parent = nullptr);
    ~CpuServer();

private slots:
    void readPendingDatagrams();

private:
    void setupUI();
    void clearGraphs();

    QUdpSocket *udpSocket;
    QCustomPlot *plot;
    QMap<int, int> coreGraphIndices; // номер ядра -> индекс графика
    QVector<QColor> coreColors;
    int dataCounter;       // общий счётчик отсчётов (по оси X)
    bool isPerCoreMode;
};

#endif