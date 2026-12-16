#ifndef VOICECONTROLLER_H
#define VOICECONTROLLER_H

#include <functional>
#include <QObject>

class VoskModel;
class VoskRecognizer;
class QAudioInput;

class VoiceController : public QObject {
    Q_OBJECT
public:
    VoiceController(const QString& modelPath, QObject* parent = nullptr);
    ~VoiceController();

    void start();
    void setCommand(std::function<void(const QString)> func);

private slots:
    void onAudioReady();

private:
    VoskModel* model_{};
    VoskRecognizer* recognizer_{};
    QAudioInput* audioInput_{};

    std::function<void(const QString)> func_;
};
#endif // VOICECONTROLLER_H
