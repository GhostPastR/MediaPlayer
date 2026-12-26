#ifndef SYSTEM_FUNCTION_H
#define SYSTEM_FUNCTION_H

class QWidget;

namespace sys {

void preventSleep(bool on);
void loadLibraryDebug();
void hasBorderInFullScreen(QWidget *widget);

}

#endif // SYSTEM_FUNCTION_H
