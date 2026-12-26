#pragma once
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <vector>

namespace novarix::media {

struct VideoPacket {
    std::vector<uint8_t> data;
    uint64_t pts_us = 0;
    bool is_keyframe = false;
};

class VideoQueue {
public:
    explicit VideoQueue(size_t capacity = 30) : capacity_(capacity > 0 ? capacity : 1) {}

    bool push(VideoPacket packet) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return false;
        if (queue_.size() >= capacity_) {
            queue_.pop_front();
            ++dropped_;
        }
        queue_.push_back(std::move(packet));
        cv_.notify_one();
        return true;
    }

    std::optional<VideoPacket> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return closed_ || !queue_.empty(); });
        if (queue_.empty()) return std::nullopt;
        VideoPacket pkt = std::move(queue_.front());
        queue_.pop_front();
        return pkt;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        cv_.notify_all();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.clear();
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
    std::deque<VideoPacket> queue_;
    uint64_t dropped_ = 0;
    bool closed_ = false;
};

}
