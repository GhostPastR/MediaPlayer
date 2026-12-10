#ifndef SAFEQUEUE_H
#define SAFEQUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <optional>
#include <chrono>

extern "C" {
#include <libavcodec/avcodec.h>
}

template<typename Item>
class SafeQueue
{
public:
    SafeQueue(size_t maxSize) : maxSize_(maxSize ? maxSize : 1){}
    ~SafeQueue(){
        abort();
        clear();
    }

    void push(Item item){
        {
            std::unique_lock<std::mutex> lock(mutex_);
            notFull_.wait(lock, [this]() {
                return queue_.size() < maxSize_ || abort_;
            });
            if (abort_) {
                return;
            }
            queue_.push(std::move(item));
        }
        notEmpty_.notify_one();
    }

    std::optional<Item> pop(){
        std::unique_lock<std::mutex> lock(mutex_);
        const auto time = std::chrono::milliseconds(2);
        notEmpty_.wait_for(lock, time, [this](){
            return !queue_.empty() || abort_;
        });
        if (queue_.empty()) {
            return std::nullopt;
        }
        auto item = std::move(queue_.front());
        queue_.pop();
        notFull_.notify_one();
        return std::move(item);
    }

    void abort(){
        {
            std::lock_guard<std::mutex> lock(mutex_);
            abort_ = true;
        }
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

    void clear(){
        std::queue<Item> empty;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            std::swap(queue_, empty);
        }
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

    size_t size() const{
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    bool isAborted() const{
        std::lock_guard<std::mutex> lock(mutex_);
        return abort_;
    }

private:
    const size_t maxSize_;
    std::queue<Item> queue_;
    mutable std::mutex mutex_;
    std::condition_variable notEmpty_;
    std::condition_variable notFull_;
    bool abort_{};
};

#endif // SAFEQUEUE_H
