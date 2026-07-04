#ifndef WINDOW_H
#define WINDOW_H

#include <cstdint>
#include <vector>
#include <unordered_map>
#include <chrono>

struct WindowEntry {
    std::vector<uint8_t> data;
    std::chrono::steady_clock::time_point sentTime;
    bool acked = false;
};

class Window {
private:
    uint32_t base_;
    uint32_t nextSeqNum_;
    uint32_t windowSize_;
    std::unordered_map<uint32_t, WindowEntry> entries_;

public:
    Window(uint32_t windowSize = 16);

    bool canSend() const;
    void addPacket(uint32_t seq, const std::vector<uint8_t>& data);
    void markAcked(uint32_t ackNum); // Cumulative ACK
    bool hasTimedOut(uint32_t seq, std::chrono::milliseconds timeoutDuration) const;
    void resetSentTime(uint32_t seq);
    
    std::vector<uint32_t> getUnackedSeqs() const;
    void advanceBase();

    uint32_t getBase() const { return base_; }
    uint32_t getNextSeqNum() const { return nextSeqNum_; }
    uint32_t getWindowSize() const { return windowSize_; }
    
    void setNextSeqNum(uint32_t seq) { nextSeqNum_ = seq; }
    void setBase(uint32_t base) { base_ = base; }
    
    bool isComplete(uint32_t maxSeq) const;
};

#endif // WINDOW_H
