#ifndef HELPWIDGET_H
#define HELPWIDGET_H

#include <QDialog>

#include "config_gui.h"

class HelpWidget : public QDialog
{
    Q_OBJECT
public:
    HelpWidget(QWidget* parent = nullptr);
    ~HelpWidget();

    void init();
private:
    QString commandsHtml();
    QString hotkeysHtml();
};

#endif // HELPWIDGET_H
