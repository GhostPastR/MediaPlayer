#ifndef MEDIACLOCK_H
#define MEDIACLOCK_H

#include <atomic>
#include <chrono>
#include <mutex>

class MediaClock
{
public:
    MediaClock();

    void setAudioTime(double sec);
    void setSpeed(double speed);

    void setAudioEnded(bool ended);

    void pause();
    void resume();

    double getReferenceTime() const;

private:
    mutable std::mutex mutex_;
    std::atomic<double> audioTime_{};
    double speed_{1.0};
    bool audioEnded_{};

    std::chrono::steady_clock::time_point endTime_{};
    std::chrono::steady_clock::time_point pausedAt_{};
    bool paused_ = false;
};

#endif // MEDIACLOCK_H
