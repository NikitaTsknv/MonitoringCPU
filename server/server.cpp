#include "server.h"
#include "qcustomplot.h"
#include <QVBoxLayout>
#include <QDebug>

CpuServer::CpuServer(QWidget *parent)
    : QMainWindow(parent)
    , udpSocket(nullptr)
    , plot(nullptr)
    , dataCounter(0)
    , isPerCoreMode(false)
{
    setupUI();

    udpSocket = new QUdpSocket(this);
    if (udpSocket->bind(QHostAddress::LocalHost, 1234)) {
        connect(udpSocket, &QUdpSocket::readyRead, this, &CpuServer::readPendingDatagrams);
    } else {
        qWarning() << "Failed to bind to port 1234";
    }

    // Предопределённые цвета для ядер (если ядер больше, используем HSV)
    coreColors << Qt::red << Qt::green << Qt::blue << Qt::magenta
               << Qt::cyan << Qt::darkYellow << Qt::darkCyan << Qt::darkMagenta;
}

CpuServer::~CpuServer()
{
    delete udpSocket;
}

void CpuServer::setupUI()
{
    setWindowTitle("CPU Load Monitor");
    resize(800, 500);

    QWidget *central = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(central);
    plot = new QCustomPlot(central);
    layout->addWidget(plot);
    setCentralWidget(central);

    plot->xAxis->setLabel("Time (samples)");
    plot->yAxis->setLabel("Load (%)");
    plot->yAxis->setRange(0, 100);
    plot->xAxis->setRange(0, 60);
    plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    plot->legend->setVisible(true);
}

void CpuServer::clearGraphs()
{
    plot->clearGraphs();
    coreGraphIndices.clear();
    isPerCoreMode = false;
    // dataCounter не сбрасываем, чтобы ось времени не прыгала
}

void CpuServer::readPendingDatagrams()
{
    while (udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(udpSocket->pendingDatagramSize());
        udpSocket->readDatagram(datagram.data(), datagram.size());

        QString data = QString::fromUtf8(datagram).trimmed();
        if (data.isEmpty()) continue;

        dataCounter++; // каждый пакет = новый момент времени

        if (data.startsWith("C:")) {
            // Общая загрузка
            bool ok;
            double load = data.mid(2).toDouble(&ok);
            if (ok) {
                if (isPerCoreMode) clearGraphs();
                isPerCoreMode = false;

                if (plot->graphCount() == 0) {
                    plot->addGraph();
                    plot->graph(0)->setPen(QPen(Qt::blue));
                    plot->graph(0)->setName("Total CPU");
                    plot->legend->setVisible(true);
                }
                plot->graph(0)->addData(dataCounter, load);
            }
        } else {
            // Поядерная загрузка: "C0:12.3 C1:45.6 ..."
            if (!isPerCoreMode) clearGraphs();
            isPerCoreMode = true;

            QStringList parts = data.split(' ', Qt::SkipEmptyParts);
            for (const QString &part : parts) {
                if (!part.startsWith('C')) continue;
                int colonPos = part.indexOf(':');
                if (colonPos == -1) continue;
                int core = part.mid(1, colonPos - 1).toInt();
                double load = part.mid(colonPos + 1).toDouble();

                if (!coreGraphIndices.contains(core)) {
                    int idx = plot->graphCount();
                    plot->addGraph();
                    QColor color;
                    if (core < coreColors.size())
                        color = coreColors[core];
                    else
                        color = QColor::fromHsv((core * 37) % 360, 255, 255);
                    plot->graph(idx)->setPen(QPen(color));
                    plot->graph(idx)->setName(QString("Core %1").arg(core));
                    coreGraphIndices[core] = idx;
                    plot->legend->setVisible(true);
                }
                int gid = coreGraphIndices[core];
                plot->graph(gid)->addData(dataCounter, load);
            }
        }

        // Автопрокрутка оси X: последние 60 точек
        if (dataCounter > 60)
            plot->xAxis->setRange(dataCounter - 60, dataCounter);
        else
            plot->xAxis->setRange(0, 60);

        plot->replot();
    }
}