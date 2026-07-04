#include "window.h"
#include <algorithm>

Window::Window(uint32_t windowSize)
    : base_(0), nextSeqNum_(0), windowSize_(windowSize) {}

bool Window::canSend() const {
    return nextSeqNum_ < base_ + windowSize_;
}

void Window::addPacket(uint32_t seq, const std::vector<uint8_t>& data) {
    entries_[seq] = {data, std::chrono::steady_clock::now(), false};
    if (seq >= nextSeqNum_) {
        nextSeqNum_ = seq + 1;
    }
}

void Window::markAcked(uint32_t ackNum) {
    // Cumulative ACK: all packets with seq < ackNum are successfully received.
    for (uint32_t seq = base_; seq < ackNum; ++seq) {
        auto it = entries_.find(seq);
        if (it != entries_.end()) {
            it->second.acked = true;
            entries_.erase(it);
        }
    }
    if (base_ < ackNum) {
        base_ = ackNum;
    }
}

bool Window::hasTimedOut(uint32_t seq, std::chrono::milliseconds timeoutDuration) const {
    auto it = entries_.find(seq);
    if (it != entries_.end() && !it->second.acked) {
        auto now = std::chrono::steady_clock::now();
        auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second.sentTime);
        return diff >= timeoutDuration;
    }
    return false;
}

void Window::resetSentTime(uint32_t seq) {
    auto it = entries_.find(seq);
    if (it != entries_.end()) {
        it->second.sentTime = std::chrono::steady_clock::now();
    }
}

std::vector<uint32_t> Window::getUnackedSeqs() const {
    std::vector<uint32_t> unacked;
    for (const auto& [seq, entry] : entries_) {
        if (!entry.acked) {
            unacked.push_back(seq);
        }
    }
    std::sort(unacked.begin(), unacked.end());
    return unacked;
}

void Window::advanceBase() {
    // Under GBN cumulative ACK, base_ is already advanced in markAcked.
    // In case we want to slide base based on deleted/acked entries:
    while (true) {
        auto it = entries_.find(base_);
        if (it != entries_.end() && it->second.acked) {
            entries_.erase(it);
            base_++;
        } else if (it == entries_.end() && base_ < nextSeqNum_) {
            // Already acked and removed
            base_++;
        } else {
            break;
        }
    }
}

bool Window::isComplete(uint32_t maxSeq) const {
    return base_ >= maxSeq;
}
