#include "barrier.h"
#include <algorithm>

void Barrier::arrive_and_wait(std::size_t slot)
{
    std::unique_lock<std::mutex> lk(m_);
    if (!active_) {
        return;
    }
    parked_[slot] = true;
    if (allParked()) {
        cv_.notify_all();
    }
    cv_.wait(lk, [&]{
        return !active_;
    });
}

void Barrier::pause_and_wait()
{
    std::unique_lock<std::mutex> lk(m_);
    active_ = true;
    cv_.wait(lk, [&]{
        return  allParked();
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

bool Barrier::allParked() const
{
    return std::all_of(parked_.begin(), parked_.end(), [](bool b) { return b; });
}
