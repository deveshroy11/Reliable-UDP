#include "packet.h"
#include <iostream>
#include <cassert>

void test_basic_serialization() {
    Packet pkt;
    pkt.seqNum = 12345;
    pkt.ackNum = 54321;
    pkt.flags = FLAG_DATA | FLAG_SYN;
    pkt.payloadLen = 5;
    pkt.payload = {'h', 'e', 'l', 'l', 'o'};

    std::vector<uint8_t> buffer = serializePacket(pkt);
    assert(buffer.size() == PACKET_HEADER_SIZE + pkt.payloadLen);

    auto parsed = deserializePacket(buffer.data(), buffer.size());
    assert(parsed.has_value());
    assert(parsed->seqNum == pkt.seqNum);
    assert(parsed->ackNum == pkt.ackNum);
    assert(parsed->flags == pkt.flags);
    assert(parsed->payloadLen == pkt.payloadLen);
    assert(parsed->payload == pkt.payload);
    std::cout << "test_basic_serialization passed!\n";
}

void test_corrupt_packet() {
    Packet pkt;
    pkt.seqNum = 100;
    pkt.ackNum = 200;
    pkt.flags = FLAG_ACK;
    pkt.payloadLen = 4;
    pkt.payload = {'t', 'e', 's', 't'};

    std::vector<uint8_t> buffer = serializePacket(pkt);
    
    // Corrupt the payload byte
    buffer[PACKET_HEADER_SIZE] ^= 0xFF;

    auto parsed = deserializePacket(buffer.data(), buffer.size());
    assert(!parsed.has_value()); // Should fail checksum validation
    std::cout << "test_corrupt_packet passed!\n";
}

void test_corrupt_header() {
    Packet pkt;
    pkt.seqNum = 100;
    pkt.ackNum = 200;
    pkt.flags = FLAG_ACK;
    pkt.payloadLen = 4;
    pkt.payload = {'t', 'e', 's', 't'};

    std::vector<uint8_t> buffer = serializePacket(pkt);
    
    // Corrupt the seq number
    buffer[2] ^= 0xFF;

    auto parsed = deserializePacket(buffer.data(), buffer.size());
    assert(!parsed.has_value()); // Should fail checksum validation
    std::cout << "test_corrupt_header passed!\n";
}

int main() {
    test_basic_serialization();
    test_corrupt_packet();
    test_corrupt_header();
    std::cout << "All packet tests passed!\n";
    return 0;
}
