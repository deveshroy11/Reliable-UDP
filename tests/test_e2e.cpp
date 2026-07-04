#include "sender.h"
#include "receiver.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <thread>
#include <cassert>
#include <random>
#include <chrono>
#include <cstring>

// Helper to generate a dummy file with random bytes
void generateDummyFile(const std::string& filename, size_t size) {
    std::ofstream file(filename, std::ios::binary);
    std::mt19937 rng(1337); // stable seed
    std::uniform_int_distribution<int> dist(0, 255);

    std::vector<char> buffer(size);
    for (size_t i = 0; i < size; ++i) {
        buffer[i] = static_cast<char>(dist(rng));
    }
    file.write(buffer.data(), size);
    file.close();
}

// Helper to check if two files are identical
bool filesAreEqual(const std::string& file1, const std::string& file2) {
    std::ifstream f1(file1, std::ios::binary | std::ios::ate);
    std::ifstream f2(file2, std::ios::binary | std::ios::ate);

    if (f1.tellg() != f2.tellg()) {
        std::cerr << "Sizes differ: " << f1.tellg() << " vs " << f2.tellg() << "\n";
        return false;
    }

    f1.seekg(0, std::ios::beg);
    f2.seekg(0, std::ios::beg);

    std::vector<char> buf1(1024);
    std::vector<char> buf2(1024);

    while (f1 && f2) {
        f1.read(buf1.data(), buf1.size());
        f2.read(buf2.data(), buf2.size());

        if (f1.gcount() != f2.gcount()) return false;
        if (std::memcmp(buf1.data(), buf2.data(), f1.gcount()) != 0) return false;
    }

    return true;
}

void runE2ETest(const std::string& inputPath, const std::string& outputPath,
                uint16_t port, int senderDrop, int receiverDrop) {
    std::cout << "\n============================================\n";
    std::cout << "Running E2E Test: Sender Drop=" << senderDrop 
              << "%, Receiver Drop=" << receiverDrop << "%\n";
    std::cout << "============================================\n";

    // Clean old output file if exists
    std::remove(outputPath.c_str());

    // Start receiver in a background thread
    std::thread receiverThread([port, outputPath, receiverDrop]() {
        Receiver receiver(port, receiverDrop);
        receiver.receiveFile(outputPath);
    });

    // Give receiver a moment to spin up and bind
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Run sender
    Sender sender("127.0.0.1", port, 8, senderDrop); // Use small window size 8 to stress flow control
    bool sendResult = sender.sendFile(inputPath);

    assert(sendResult == true);

    // Wait for receiver to finish
    receiverThread.join();

    // Verify files are identical
    bool matched = filesAreEqual(inputPath, outputPath);
    if (matched) {
        std::cout << "E2E Test Passed!\n";
    } else {
        std::cerr << "E2E Test Failed: files do not match!\n";
        std::exit(1);
    }
}

int main() {
    std::string inputPath = "test_input.bin";
    std::string outputPath = "test_output.bin";

    // Create 100 KB test file (approx 100 packets)
    std::cout << "Generating test file...\n";
    generateDummyFile(inputPath, 100 * 1024);

    // Test 1: No loss
    runE2ETest(inputPath, outputPath, 9001, 0, 0);

    // Test 2: 10% Sender Loss
    runE2ETest(inputPath, outputPath, 9002, 10, 0);

    // Test 3: 30% Sender Loss (High Loss/GBN stress test)
    runE2ETest(inputPath, outputPath, 9003, 30, 0);

    // Cleanup temp files
    std::remove(inputPath.c_str());
    std::remove(outputPath.c_str());

    std::cout << "\nAll E2E tests completed successfully!\n";
    return 0;
}
