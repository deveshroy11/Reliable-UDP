#include "loss_sim.h"
#include <iostream>

LossSimulator::LossSimulator(int dropPercent, uint32_t seed)
    : dropPercent_(dropPercent), rng_(seed) {}

void LossSimulator::setDropPercent(int dropPercent) {
    dropPercent_ = dropPercent;
}

ssize_t LossSimulator::sendto_sim(int sockfd, const void* buf, size_t len, int flags,
                                  const struct sockaddr* dest_addr, socklen_t addrlen) {
    if (dropPercent_ > 0) {
        std::uniform_int_distribution<int> dist(0, 99);
        if (dist(rng_) < dropPercent_) {
            // Simulated drop - return len to indicate success to caller, but don't transmit
            return len;
        }
    }
    return ::sendto(sockfd, buf, len, flags, dest_addr, addrlen);
}

ssize_t LossSimulator::recvfrom_sim(int sockfd, void* buf, size_t len, int flags,
                                    struct sockaddr* src_addr, socklen_t* addrlen) {
    // We don't drop on recvfrom to avoid blocking issues, sender drops are sufficient.
    return ::recvfrom(sockfd, buf, len, flags, src_addr, addrlen);
}
