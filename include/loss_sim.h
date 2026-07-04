#ifndef LOSS_SIM_H
#define LOSS_SIM_H

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <random>

class LossSimulator {
private:
    int dropPercent_;
    std::mt19937 rng_;

public:
    LossSimulator(int dropPercent = 0, uint32_t seed = 42);
    
    void setDropPercent(int dropPercent);

    ssize_t sendto_sim(int sockfd, const void* buf, size_t len, int flags,
                       const struct sockaddr* dest_addr, socklen_t addrlen);

    ssize_t recvfrom_sim(int sockfd, void* buf, size_t len, int flags,
                         struct sockaddr* src_addr, socklen_t* addrlen);
};

#endif // LOSS_SIM_H
