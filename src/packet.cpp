#include "packet.h"
#include <arpa/inet.h>
#include <cstring>
#include <array>

// CRC32 table generation
static std::array<uint32_t, 256> generateCRC32Table() {
    std::array<uint32_t, 256> table;
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t crc = i;
        for (uint32_t j = 0; j < 8; ++j) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xEDB88320;
            } else {
                crc >>= 1;
            }
        }
        table[i] = crc;
    }
    return table;
}

uint32_t computeCRC32(const uint8_t* data, size_t len) {
    static const auto table = generateCRC32Table();
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < len; ++i) {
        uint8_t lookupIndex = (crc ^ data[i]) & 0xFF;
        crc = (crc >> 8) ^ table[lookupIndex];
    }
    return crc ^ 0xFFFFFFFF;
}

std::vector<uint8_t> serializePacket(const Packet& pkt) {
    std::vector<uint8_t> buffer(PACKET_HEADER_SIZE + pkt.payloadLen);
    
    // Convert to network byte order
    uint32_t netSeqNum = htonl(pkt.seqNum);
    uint32_t netAckNum = htonl(pkt.ackNum);
    uint16_t netPayloadLen = htons(pkt.payloadLen);
    uint32_t netChecksum = 0; // Temp zero for calculation

    // Write to buffer
    std::memcpy(buffer.data() + 0, &netSeqNum, 4);
    std::memcpy(buffer.data() + 4, &netAckNum, 4);
    buffer[8] = pkt.flags;
    std::memcpy(buffer.data() + 9, &netPayloadLen, 2);
    std::memcpy(buffer.data() + 11, &netChecksum, 4);

    if (pkt.payloadLen > 0) {
        std::memcpy(buffer.data() + PACKET_HEADER_SIZE, pkt.payload.data(), pkt.payloadLen);
    }

    // Compute checksum over whole packet (with checksum field zeroed)
    uint32_t calculatedChecksum = computeCRC32(buffer.data(), buffer.size());
    
    // Write the checksum back in network byte order
    netChecksum = htonl(calculatedChecksum);
    std::memcpy(buffer.data() + 11, &netChecksum, 4);

    return buffer;
}

std::optional<Packet> deserializePacket(const uint8_t* buffer, size_t size) {
    if (size < PACKET_HEADER_SIZE) {
        return std::nullopt;
    }

    Packet pkt;
    
    // Extract fields
    uint32_t netSeqNum;
    uint32_t netAckNum;
    uint16_t netPayloadLen;
    uint32_t netChecksum;

    std::memcpy(&netSeqNum, buffer + 0, 4);
    std::memcpy(&netAckNum, buffer + 4, 4);
    pkt.flags = buffer[8];
    std::memcpy(&netPayloadLen, buffer + 9, 2);
    std::memcpy(&netChecksum, buffer + 11, 4);

    pkt.seqNum = ntohl(netSeqNum);
    pkt.ackNum = ntohl(netAckNum);
    pkt.payloadLen = ntohs(netPayloadLen);
    pkt.checksum = ntohl(netChecksum);

    // Validate size matches expected payload len
    if (size != PACKET_HEADER_SIZE + pkt.payloadLen) {
        return std::nullopt;
    }

    // Verify checksum
    // Create a copy of the buffer to compute checksum with checksum field set to 0
    std::vector<uint8_t> checkBuffer(buffer, buffer + size);
    uint32_t zeroChecksum = 0;
    std::memcpy(checkBuffer.data() + 11, &zeroChecksum, 4);

    uint32_t computed = computeCRC32(checkBuffer.data(), checkBuffer.size());
    if (computed != pkt.checksum) {
        return std::nullopt;
    }

    // Copy payload
    if (pkt.payloadLen > 0) {
        pkt.payload.assign(buffer + PACKET_HEADER_SIZE, buffer + size);
    }

    return pkt;
}
