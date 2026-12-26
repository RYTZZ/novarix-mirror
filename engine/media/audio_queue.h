#pragma once
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <vector>

namespace novarix::media {

struct AudioFrame {
    std::vector<uint8_t> pcm_data;
    uint64_t pts_us = 0;
};

class AudioQueue {
public:
    explicit AudioQueue(size_t capacity = 64) : capacity_(capacity > 0 ? capacity : 1) {}

    bool push(AudioFrame frame) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return false;
        if (queue_.size() >= capacity_) {
            queue_.pop_front();
            ++dropped_;
        }
        queue_.push_back(std::move(frame));
        cv_.notify_one();
        return true;
    }

    std::optional<AudioFrame> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;
        AudioFrame frame = std::move(queue_.front());
        queue_.pop_front();
        return frame;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        cv_.notify_all();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

    uint64_t dropped_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return dropped_;
    }

private:
    size_t capacity_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<AudioFrame> queue_;
    uint64_t dropped_ = 0;
    bool closed_ = false;
};

}
