#include "resourceloader.h"
#include <QCoreApplication>
#include "config_gui.h"
#include "controller/voicecontroller.h"


ResourceLoader::ResourceLoader(QObject *parent) : QThread(parent)
{
}

void ResourceLoader::run()
{
    auto *vc = new VoiceController(gui::PathModel);
    // Передаём владение в главный поток
    vc->moveToThread(QCoreApplication::instance()->thread());

    emit finishedLoading(vc);
}
