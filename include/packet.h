#ifndef PACKET_H
#define PACKET_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

constexpr size_t MAX_PAYLOAD_SIZE = 1024;
constexpr size_t HEADER_SIZE = 13; // 4 + 4 + 1 + 2 + 2 -> wait!
// Let's count bytes in our header:
// uint32_t seqNum (4 bytes)
// uint32_t ackNum (4 bytes)
// uint8_t flags (1 byte)
// uint16_t payloadLen (2 bytes)
// uint32_t checksum (4 bytes)
// Total header size = 4 + 4 + 1 + 2 + 4 = 15 bytes. Let's make sure this is
// consistent!
constexpr size_t PACKET_HEADER_SIZE = 15;

// Flags definitions
constexpr uint8_t FLAG_DATA = 0x01;
constexpr uint8_t FLAG_ACK = 0x02;
constexpr uint8_t FLAG_FIN = 0x04;
constexpr uint8_t FLAG_SYN = 0x08;

struct Packet {
  uint32_t seqNum = 0;
  uint32_t ackNum = 0;
  uint8_t flags = 0;
  uint16_t payloadLen = 0;
  uint32_t checksum = 0;
  std::vector<uint8_t> payload;
};

// CRC32 utility
uint32_t computeCRC32(const uint8_t *data, size_t len);

// Serialization and Deserialization
std::vector<uint8_t> serializePacket(const Packet &pkt);
std::optional<Packet> deserializePacket(const uint8_t *buffer, size_t size);

#endif // PACKET_H
