#include "barrier.h"
#include <algorithm>

void Barrier::arrive_and_wait(std::size_t slot)
{
    std::unique_lock<std::mutex> lk(m_);
    if (!active_ || abort_) {
        return;
    }
    parked_[slot] = true;
    if (allParked()) {
        cv_.notify_all();
    }
    cv_.wait(lk, [&]{
        return !active_ || abort_;
    });
}

void Barrier::pause_and_wait()
{
    std::unique_lock<std::mutex> lk(m_);
    if (abort_){
        return;
    }
    active_ = true;
    cv_.wait(lk, [&]{
        return abort_ || allParked();
    });
}

void Barrier::release()
{
    std::lock_guard<std::mutex> lk(m_);
    if (!active_){
        return;
    }
    std::fill(parked_.begin(), parked_.end(), false);
    active_ = false;
    cv_.notify_all();
}

void Barrier::abort()
{
    std::lock_guard<std::mutex> lk(m_);
    abort_ = true;
    cv_.notify_all();
}

bool Barrier::allParked() const
{
    return std::all_of(parked_.begin(), parked_.end(), [](bool b) { return b; });
}
