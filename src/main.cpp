#include "widget.h"
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDir>
#include <QTranslator>
#include <QLibraryInfo>

#include "system/system_function.h"

static QFile g_logFile;

void myMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    // Если файл ещё не открыт — открываем (режим Append, чтобы дописывать)
    if (!g_logFile.isOpen()) {
        QString logPath = QCoreApplication::applicationDirPath() + "/app.log";
        g_logFile.setFileName(logPath);
        if (!g_logFile.open(QIODevice::Append | QIODevice::Text)) {
            // Если не получилось открыть файл — хотя бы выводим на stderr
            fprintf(stderr, "Cannot open log file: %s\n", qPrintable(logPath));
            return;
        }
    }

    QTextStream out(&g_logFile);

    // Временная метка
    QString timeStr = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");

    // Префикс по типу сообщения
    QString prefix;
    switch (type) {
    case QtDebugMsg:    prefix = "DBG"; break;
    case QtInfoMsg:     prefix = "INF"; break;
    case QtWarningMsg:  prefix = "WRN"; break;
    case QtCriticalMsg: prefix = "CRT"; break;
    case QtFatalMsg:    prefix = "FTL"; break;
    default:            prefix = "MSG"; break;
    }

    out << "[" << timeStr << "] "
        << prefix
        << " [" << context.file << ":" << context.line << "]"
        << " (" << context.function << ") "
        << msg << "\n";

    out.flush(); // Важно: сбрасываем буфер, чтобы сообщения появлялись сразу
}

QString loadQSS() {
    QFile file(":/style.qss"); // Двоеточие в начале — это путь в ресурсах
    if (!file.open(QFile::ReadOnly)) {
        return "";
    }
    return QString::fromUtf8(file.readAll());
}

int main(int argc, char *argv[])
{
    sys::loadLibraryDebug();

    QApplication a(argc, argv);

    QTranslator qtTranslator;
    qtTranslator.load("qtbase_ru", QLibraryInfo::location(QLibraryInfo::TranslationsPath));
    a.installTranslator(&qtTranslator);

    a.setStyleSheet(loadQSS());
//    qInstallMessageHandler(myMessageHandler);
    QStringList args = a.arguments();
    Widget w;
    w.init(args.mid(1));
    w.show();
    if(args.size() > 1){
        w.start();
    }
    return a.exec();
}
