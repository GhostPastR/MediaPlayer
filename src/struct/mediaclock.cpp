#include "mediaclock.h"

MediaClock::MediaClock(){}

void MediaClock::setAudioTime(double sec)
{
    audioTime_.store(sec, std::memory_order_relaxed);
}

void MediaClock::setSpeed(double speed)
{
    std::lock_guard lock(mutex_);
    if (audioEnded_.load(std::memory_order_relaxed) && !paused_) {
        const double now = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - endTime_).count();
        audioTime_.store(audioTime_.load(std::memory_order_relaxed)
                         + now * speed_.load(std::memory_order_relaxed), std::memory_order_relaxed);
        endTime_ = std::chrono::steady_clock::now();
    }
    speed_.store(speed, std::memory_order_relaxed);
}

void MediaClock::setAudioEnded(bool ended)
{
    bool wasEnded = audioEnded_.exchange(ended, std::memory_order_relaxed);
    if (ended && !wasEnded) {
        std::lock_guard lock(mutex_);
        endTime_ = std::chrono::steady_clock::now();
        paused_ = false;
    }
}

bool MediaClock::isAudioEnded() const
{
    return audioEnded_.load(std::memory_order_relaxed);
}

void MediaClock::pause()
{
    if (audioEnded_.load(std::memory_order_relaxed)) {
        std::lock_guard lock(mutex_);
        if (!paused_) {
            pausedAt_ = std::chrono::steady_clock::now();
            paused_ = true;
        }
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
    const double base = audioTime_.load(std::memory_order_relaxed);
    if (!audioEnded_.load(std::memory_order_relaxed)) {
        return base;
    }
    std::lock_guard lock(mutex_);
    const auto end = paused_ ? pausedAt_ : std::chrono::steady_clock::now();
    const auto speed = speed_.load(std::memory_order_relaxed);
    return std::chrono::duration<double>(end - endTime_).count() * speed + base;
}
