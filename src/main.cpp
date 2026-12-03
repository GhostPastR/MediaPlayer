#include "widget.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QStringList listFile;
    if(argc > 1){
        for(int i = 0; i < argc; i++){
            listFile.push_back(QString(argv[i]));
        }
    }

    Widget w(listFile);
    w.show();
    return a.exec();
}
