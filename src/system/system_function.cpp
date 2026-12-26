#include "system_function.h"

#include <QtGlobal>
#include <QWidget>

#ifdef Q_OS_WIN
#include <windows.h>
#include <QtPlatformHeaders/QWindowsWindowFunctions>
#endif


namespace sys {

void preventSleep(bool on)
{
#ifdef Q_OS_WIN
    if (on){
        SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED);
    }
    else{
        SetThreadExecutionState(ES_CONTINUOUS);
    }
#else
    Q_UNUSED(on);
#endif
}

void loadLibraryDebug()
{
#ifdef Q_OS_WIN
    LoadLibraryA("exchndl.dll");
#endif
}

void hasBorderInFullScreen(QWidget *widget)
{
#ifdef Q_OS_WIN
    if (widget->windowHandle()) {
        QWindowsWindowFunctions::setHasBorderInFullScreen(widget->windowHandle(), true);
    }
#else
    Q_UNUSED(widget);
#endif
}

}
