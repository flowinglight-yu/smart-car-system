#include "app.h"

#include <QApplication>
#include <QFile>
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    App w;
    w.show();
    return a.exec();
}
