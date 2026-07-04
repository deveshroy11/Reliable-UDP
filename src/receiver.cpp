#include "receiver.h"
#include "packet.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

Receiver::Receiver(uint16_t port, int dropPercent)
    : port_(port), lossSim_(dropPercent), sockfd_(-1) {}

Receiver::~Receiver() {
    closeSocket();
}

bool Receiver::initSocket() {
    sockfd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd_ < 0) {
        std::cerr << "Failed to create socket\n";
        return false;
    }

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);

    if (bind(sockfd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Failed to bind socket to port " << port_ << "\n";
        return false;
    }
    return true;
}

void Receiver::closeSocket() {
    if (sockfd_ >= 0) {
        close(sockfd_);
        sockfd_ = -1;
    }
}

bool Receiver::receiveFile(const std::string& outputPath) {
    if (!initSocket()) return false;

    std::ofstream file(outputPath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open output file: " << outputPath << "\n";
        return false;
    }

    std::cout << "Receiver: Listening on port " << port_ << "...\n";

    uint32_t expectedSeq = 0;
    std::map<uint32_t, std::vector<uint8_t>> outOfOrderBuffer;

    struct sockaddr_in clientAddr;
    socklen_t clientAddrLen = sizeof(clientAddr);
    uint8_t rxBuffer[PACKET_HEADER_SIZE + MAX_PAYLOAD_SIZE + 64];

    bool finished = false;

    while (!finished) {
        ssize_t bytesRecv = recvfrom(sockfd_, rxBuffer, sizeof(rxBuffer), 0,
                                     (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (bytesRecv < 0) {
            std::cerr << "recvfrom error\n";
            continue;
        }

        auto parsed = deserializePacket(rxBuffer, bytesRecv);
        if (!parsed.has_value()) {
            std::cout << "[CORRUPT] Received corrupted packet. Discarded.\n";
            continue;
        }

        uint32_t seq = parsed->seqNum;
        uint8_t flags = parsed->flags;

        if (flags & FLAG_FIN) {
            if (seq == expectedSeq) {
                std::cout << "[RCV] FIN packet. Seq=" << seq << ". Sending FIN ACK...\n";
                // Send cumulative ACK for FIN (seq + 1)
                Packet ackPkt;
                ackPkt.seqNum = 0;
                ackPkt.ackNum = seq + 1;
                ackPkt.flags = FLAG_ACK;
                ackPkt.payloadLen = 0;

                std::vector<uint8_t> serialized = serializePacket(ackPkt);
                // Send the ACK back
                lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                    (struct sockaddr*)&clientAddr, clientAddrLen);
                finished = true;
            } else {
                std::cout << "[RCV] FIN packet out-of-order. Seq=" << seq << ", Expected=" << expectedSeq << ". Replying with ACK=" << expectedSeq << "\n";
                Packet ackPkt;
                ackPkt.seqNum = 0;
                ackPkt.ackNum = expectedSeq;
                ackPkt.flags = FLAG_ACK;
                ackPkt.payloadLen = 0;

                std::vector<uint8_t> serialized = serializePacket(ackPkt);
                lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                    (struct sockaddr*)&clientAddr, clientAddrLen);
            }
        } else if (flags & FLAG_DATA) {
            if (seq == expectedSeq) {
                // Write payload
                if (parsed->payloadLen > 0) {
                    file.write((const char*)parsed->payload.data(), parsed->payloadLen);
                }
                expectedSeq++;

                // Process buffered contiguous packets
                while (outOfOrderBuffer.count(expectedSeq)) {
                    const auto& bufferedPayload = outOfOrderBuffer[expectedSeq];
                    if (!bufferedPayload.empty()) {
                        file.write((const char*)bufferedPayload.data(), bufferedPayload.size());
                    }
                    std::cout << "[BUFFER FLUSH] Writing buffered packet Seq=" << expectedSeq << "\n";
                    outOfOrderBuffer.erase(expectedSeq);
                    expectedSeq++;
                }

                // Send cumulative ACK
                Packet ackPkt;
                ackPkt.seqNum = 0;
                ackPkt.ackNum = expectedSeq;
                ackPkt.flags = FLAG_ACK;
                ackPkt.payloadLen = 0;

                std::vector<uint8_t> serialized = serializePacket(ackPkt);
                lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                    (struct sockaddr*)&clientAddr, clientAddrLen);

                if (seq % 100 == 0) {
                    std::cout << "[RCV] Expected packet received. Seq=" << seq << ". AckNum=" << expectedSeq << "\n";
                }
            } else if (seq > expectedSeq) {
                // Out-of-order packet: buffer it
                if (outOfOrderBuffer.find(seq) == outOfOrderBuffer.end()) {
                    outOfOrderBuffer[seq] = parsed->payload;
                    std::cout << "[RCV OUT-OF-ORDER] Seq=" << seq << ", Expected=" << expectedSeq << ". Buffered. Buffer size=" << outOfOrderBuffer.size() << "\n";
                }

                // Send duplicate cumulative ACK for expectedSeq
                Packet ackPkt;
                ackPkt.seqNum = 0;
                ackPkt.ackNum = expectedSeq;
                ackPkt.flags = FLAG_ACK;
                ackPkt.payloadLen = 0;

                std::vector<uint8_t> serialized = serializePacket(ackPkt);
                lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                    (struct sockaddr*)&clientAddr, clientAddrLen);
            } else {
                // Duplicate/old packet
                std::cout << "[RCV DUP] Seq=" << seq << ", Expected=" << expectedSeq << ". Sending ACK=" << expectedSeq << "\n";
                Packet ackPkt;
                ackPkt.seqNum = 0;
                ackPkt.ackNum = expectedSeq;
                ackPkt.flags = FLAG_ACK;
                ackPkt.payloadLen = 0;

                std::vector<uint8_t> serialized = serializePacket(ackPkt);
                lossSim_.sendto_sim(sockfd_, serialized.data(), serialized.size(), 0,
                                    (struct sockaddr*)&clientAddr, clientAddrLen);
            }
        }
    }

    file.close();
    closeSocket();
    std::cout << "Receiver: Finished receiving file successfully!\n";
    return true;
}
