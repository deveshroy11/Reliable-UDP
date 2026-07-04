# Reliable UDP File Transfer Protocol

A Go-Back-N reliable file transfer protocol over raw UDP sockets in C++17, featuring automated packet loss simulation and out-of-order buffering.

## Features
- **Packet Serialization**: Converts packet headers and payloads to network byte order.
- **CRC32 Checksum**: Integrity checking for packet header and payload.
- **Sliding Window Flow Control**: Sender-side sliding window using configurable size.
- **Go-Back-N (GBN) Retransmission**: Handles missing packets via timeout retransmissions.
- **Out-of-order Buffering**: Receivers buffer future packets to avoid unnecessary retransmission overhead.
- **Loss Simulator**: Simple drop rate simulation (`--drop <percent>`).

## How to Build

Configure using CMake (passing the required linker flag to specify standard BFD linker if needed):

```bash
mkdir build && cd build
cmake -DCMAKE_CXX_FLAGS="-fuse-ld=bfd" -DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=bfd" ..
make -j$(nproc)
```

## Running the Tests

To run the packet serialization, sliding window, and End-to-End simulation tests:

```bash
ctest --output-on-failure
```

## CLI Usage

### Start Receiver
Listens for incoming file transfer.
```bash
./reliable_udp recv <output_file> <port> [--drop <percent>]
```
Example:
```bash
./reliable_udp recv received.bin 9000 --drop 10
```

### Start Sender
Sends file to destination receiver.
```bash
./reliable_udp send <file> <host> <port> [--drop <percent>] [--window <size>]
```
Example:
```bash
./reliable_udp send input.bin 127.0.0.1 9000 --drop 10 --window 16
```
