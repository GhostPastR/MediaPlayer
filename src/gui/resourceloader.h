#ifndef RESOURCELOADER_H
#define RESOURCELOADER_H

#include <QThread>

class VoiceController;

class ResourceLoader : public QThread
{
    Q_OBJECT

public:
    explicit ResourceLoader(QObject *parent = nullptr);

signals:
    void finishedLoading(VoiceController *controller);

protected:
    void run() override;
};

#endif // RESOURCELOADER_H
