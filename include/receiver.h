#ifndef RECEIVER_H
#define RECEIVER_H

#include "loss_sim.h"
#include <string>
#include <map>
#include <vector>

class Receiver {
private:
    uint16_t port_;
    LossSimulator lossSim_;
    int sockfd_;

    bool initSocket();
    void closeSocket();

public:
    Receiver(uint16_t port, int dropPercent = 0);
    ~Receiver();

    bool receiveFile(const std::string& outputPath);
};

#endif // RECEIVER_H
