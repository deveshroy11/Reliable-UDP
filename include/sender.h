#ifndef SENDER_H
#define SENDER_H

#include "window.h"
#include "loss_sim.h"
#include <string>
#include <vector>
#include <chrono>

class Sender {
private:
    std::string destIP_;
    uint16_t port_;
    int windowSize_;
    LossSimulator lossSim_;
    int sockfd_;
    Window window_;
    std::chrono::milliseconds timeoutDuration_;

    bool initSocket();
    void closeSocket();

public:
    Sender(const std::string& destIP, uint16_t port, int windowSize = 16, int dropPercent = 0);
    ~Sender();

    bool sendFile(const std::string& filePath);
};

#endif // SENDER_H
