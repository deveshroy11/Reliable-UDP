#include "sender.h"
#include "receiver.h"
#include <iostream>
#include <string>
#include <cstdlib>

void printUsage() {
    std::cout << "Usage:\n"
              << "  reliable_udp send <file> <host> <port> [--drop <percent>] [--window <size>]\n"
              << "  reliable_udp recv <output_file> <port> [--drop <percent>]\n";
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        printUsage();
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "send") {
        if (argc < 5) {
            printUsage();
            return 1;
        }
        std::string file = argv[2];
        std::string host = argv[3];
        int port = std::atoi(argv[4]);
        
        int dropPercent = 0;
        int windowSize = 16;

        for (int i = 5; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--drop" && i + 1 < argc) {
                dropPercent = std::atoi(argv[++i]);
            } else if (arg == "--window" && i + 1 < argc) {
                windowSize = std::atoi(argv[++i]);
            }
        }

        std::cout << "Starting sender mode...\n"
                  << "File: " << file << "\n"
                  << "Destination: " << host << ":" << port << "\n"
                  << "Drop rate: " << dropPercent << "%\n"
                  << "Window size: " << windowSize << "\n";

        Sender sender(host, port, windowSize, dropPercent);
        if (sender.sendFile(file)) {
            std::cout << "File sent successfully!\n";
            return 0;
        } else {
            std::cerr << "File transfer failed!\n";
            return 1;
        }

    } else if (mode == "recv") {
        std::string outputFile = argv[2];
        int port = std::atoi(argv[3]);
        
        int dropPercent = 0;

        for (int i = 4; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--drop" && i + 1 < argc) {
                dropPercent = std::atoi(argv[++i]);
            }
        }

        std::cout << "Starting receiver mode...\n"
                  << "Output File: " << outputFile << "\n"
                  << "Port: " << port << "\n"
                  << "Drop rate: " << dropPercent << "%\n";

        Receiver receiver(port, dropPercent);
        if (receiver.receiveFile(outputFile)) {
            std::cout << "File received successfully!\n";
            return 0;
        } else {
            std::cerr << "File receipt failed!\n";
            return 1;
        }

    } else {
        printUsage();
        return 1;
    }

    return 0;
}
