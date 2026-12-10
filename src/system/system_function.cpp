#include "system_function.h"

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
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

}
