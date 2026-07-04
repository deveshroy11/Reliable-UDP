#include "sender.h"
#include "packet.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>

Sender::Sender(const std::string& destIP, uint16_t port, int windowSize, int dropPercent)
    : destIP_(destIP), port_(port), windowSize_(windowSize), lossSim_(dropPercent),
      sockfd_(-1), window_(windowSize), timeoutDuration_(200) {}

Sender::~Sender() {
    closeSocket();
}

bool Sender::initSocket() {
    sockfd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd_ < 0) {
        std::cerr << "Failed to create socket\n";
        return false;
    }

    // Set non-blocking
    int flags = fcntl(sockfd_, F_GETFL, 0);
    if (flags < 0 || fcntl(sockfd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "Failed to set socket to non-blocking\n";
        return false;
    }
    return true;
}

void Sender::closeSocket() {
    if (sockfd_ >= 0) {
        close(sockfd_);
        sockfd_ = -1;
    }
}

bool Sender::sendFile(const std::string& filePath) {
    if (!initSocket()) return false;

    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filePath << "\n";
        return false;
    }

    // Read file chunks into memory
    std::vector<std::vector<uint8_t>> chunks;
    char buffer[MAX_PAYLOAD_SIZE];
    while (file.read(buffer, MAX_PAYLOAD_SIZE) || file.gcount() > 0) {
        chunks.push_back(std::vector<uint8_t>(buffer, buffer + file.gcount()));
    }
    file.close();

    uint32_t totalDataPackets = chunks.size();
    uint32_t finSeq = totalDataPackets; // FIN has seqNum = totalDataPackets
    uint32_t totalPackets = totalDataPackets + 1; // data packets + 1 FIN packet

    std::cout << "Sender: Read " << totalDataPackets << " chunks from file. Starting transfer to " 
              << destIP_ << ":" << port_ << "...\n";

    struct sockaddr_in destAddr;
    std::memset(&destAddr, 0, sizeof(destAddr));
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(port_);
    if (inet_pton(AF_INET, destIP_.c_str(), &destAddr.sin_addr) <= 0) {
        std::cerr << "Invalid destination IP address\n";
        return false;
    }

    bool finSent = false;
    bool finAcked = false;

    auto lastProgressLog = std::chrono::steady_clock::now();

    while (!finAcked) {
        // 1. Send packets while window is not full and we have packets to send
        while (window_.canSend() && window_.getNextSeqNum() < totalPackets) {
            uint32_t seq = window_.getNextSeqNum();
            Packet pkt;
            pkt.seqNum = seq;
            pkt.ackNum = 0;

            if (seq < totalDataPackets) {
                pkt.flags = FLAG_DATA;
                pkt.payloadLen = chunks[seq].size();
                pkt.payload = chunks[seq];
            } else {
                pkt.flags = FLAG_FIN;
                pkt.payloadLen = 0;
            }

            std::vector<uint8_t> serialized = serializePacket(pkt);
            window_.addPacket(seq, serialized);

            ssize_t sent = lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                               (struct sockaddr*)&destAddr, sizeof(destAddr));
            if (sent < 0) {
                std::cerr << "Failed to send packet " << seq << "\n";
            } else {
                if (seq == finSeq) {
                    std::cout << "[SEND] FIN packet. Seq=" << seq << "\n";
                    finSent = true;
                } else {
                    // Periodic log to avoid spamming terminal on huge files
                    auto now = std::chrono::steady_clock::now();
                    if (std::chrono::duration_cast<std::chrono::seconds>(now - lastProgressLog).count() >= 1 || seq % 100 == 0) {
                        std::cout << "[SEND] Data packet. Seq=" << seq << "/" << totalDataPackets << "\n";
                        lastProgressLog = now;
                    }
                }
            }
        }

        // 2. Poll socket for ACKs
        struct pollfd pfd;
        pfd.fd = sockfd_;
        pfd.events = POLLIN;
        int pollRet = poll(&pfd, 1, 10); // 10ms wait time

        if (pollRet > 0 && (pfd.revents & POLLIN)) {
            uint8_t rxBuffer[PACKET_HEADER_SIZE + MAX_PAYLOAD_SIZE + 64];
            struct sockaddr_in srcAddr;
            socklen_t addrLen = sizeof(srcAddr);
            ssize_t bytesRecv = recvfrom(sockfd_, rxBuffer, sizeof(rxBuffer), 0,
                                         (struct sockaddr*)&srcAddr, &addrLen);
            if (bytesRecv > 0) {
                auto parsed = deserializePacket(rxBuffer, bytesRecv);
                if (parsed.has_value() && (parsed->flags & FLAG_ACK)) {
                    uint32_t ackNum = parsed->ackNum;
                    
                    if (ackNum > window_.getBase()) {
                        window_.markAcked(ackNum);
                        std::cout << "[RCV ACK] Cumulative ACK. AckNum=" << ackNum << ", window base advanced to " << window_.getBase() << "\n";
                        if (ackNum == totalPackets) {
                            finAcked = true;
                            std::cout << "Sender: FIN ACK received. Transfer complete!\n";
                            break;
                        }
                    }
                }
            }
        }

        // 3. Timeout checking and Go-Back-N Retransmission
        std::vector<uint32_t> unacked = window_.getUnackedSeqs();
        bool triggerRetransmit = false;
        
        for (uint32_t seq : unacked) {
            if (window_.hasTimedOut(seq, timeoutDuration_)) {
                std::cout << "[TIMEOUT] Packet " << seq << " timed out. Triggering GBN retransmission from base " << window_.getBase() << "...\n";
                triggerRetransmit = true;
                break; // One timeout triggers retransmission of all unacked
            }
        }

        if (triggerRetransmit) {
            for (uint32_t seq : unacked) {
                // Fetch the original serialized packet data from window entries
                // We will implement a helper or read it from a method. Since we saved standard serialized in addPacket:
                // Let's modify Window class or just serialize again?
                // Wait! In window.cpp, `entries_[seq].data` holds the serialized data! But we didn't expose a method to get `data` by seq.
                // Let's look at `window.h`: we have `entries_` private, and no public getter for `data`.
                // Let's add a public getter to `Window` class to get the serialized data of an entry.
                // Or we can just rebuild/re-serialize the packet in `sender.cpp`! Re-serializing is extremely simple and avoids complex getters:
                // We know if seq < totalDataPackets it's chunks[seq] else FIN.
                // But wait! Getting it from `Window` is cleaner, or we can just re-serialize. Re-serializing is very fast:
                Packet pkt;
                pkt.seqNum = seq;
                pkt.ackNum = 0;
                if (seq < totalDataPackets) {
                    pkt.flags = FLAG_DATA;
                    pkt.payloadLen = chunks[seq].size();
                    pkt.payload = chunks[seq];
                } else {
                    pkt.flags = FLAG_FIN;
                    pkt.payloadLen = 0;
                }
                std::vector<uint8_t> serialized = serializePacket(pkt);
                
                ssize_t sent = lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                                   (struct sockaddr*)&destAddr, sizeof(destAddr));
                if (sent >= 0) {
                    std::cout << "[RETRANSMIT] Seq=" << seq << "\n";
                }
                window_.resetSentTime(seq);
            }
        }
    }

    closeSocket();
    return true;
}
