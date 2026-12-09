#include "mediaclock.h"

MediaClock::MediaClock() : endTime_(std::chrono::steady_clock::now()){}

void MediaClock::setAudioTime(double sec)
{
    audioTime_.store(sec, std::memory_order_relaxed);
}

void MediaClock::setSpeed(double speed)
{
    std::lock_guard lock(mutex_);
    if (audioEnded_ && !paused_) {
        const auto nowTp = std::chrono::steady_clock::now();
        const double now = std::chrono::duration<double>(nowTp - endTime_).count();
        audioTime_.store(audioTime_.load(std::memory_order_relaxed)
                         + now * speed_, std::memory_order_relaxed);
        endTime_ = nowTp;
    }
    speed_ = speed;
}

void MediaClock::setAudioEnded(bool ended)
{
    std::lock_guard lock(mutex_);
    const bool wasEnded = std::exchange(audioEnded_, ended);
    if (ended && !wasEnded) {
        endTime_ = std::chrono::steady_clock::now();
        paused_ = false;
    }
    if (!ended) {
        paused_ = false;
    }
}

void MediaClock::pause()
{
    std::lock_guard lock(mutex_);
    if (audioEnded_ && !paused_) {
        pausedAt_ = std::chrono::steady_clock::now();
        paused_ = true;
    }
}


void MediaClock::resume()
{
    std::lock_guard lock(mutex_);
    if (paused_) {
        endTime_ += std::chrono::steady_clock::now() - pausedAt_;
        paused_ = false;
    }
}

double MediaClock::getReferenceTime() const
{
    std::lock_guard lock(mutex_);
    const double base = audioTime_.load(std::memory_order_relaxed);
    if (!audioEnded_) {
        return base;
    }
    const auto end = paused_ ? pausedAt_ : std::chrono::steady_clock::now();
    return std::chrono::duration<double>(end - endTime_).count() * speed_ + base;
}
