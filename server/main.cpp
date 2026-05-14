#include <QApplication>
#include "server.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    CpuServer server;
    server.show();
    return app.exec();
}