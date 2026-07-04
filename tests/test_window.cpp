#include "window.h"
#include <iostream>
#include <cassert>
#include <thread>

void test_basic_window() {
    Window win(4); // window size of 4

    assert(win.canSend() == true);
    assert(win.getBase() == 0);
    assert(win.getNextSeqNum() == 0);

    win.addPacket(0, {1, 2, 3});
    assert(win.getNextSeqNum() == 1);
    assert(win.canSend() == true);

    win.addPacket(1, {4, 5});
    win.addPacket(2, {6});
    win.addPacket(3, {7, 8});
    
    assert(win.getNextSeqNum() == 4);
    assert(win.canSend() == false); // reached window limit (0, 1, 2, 3 in flight)

    // Cumulative ACK for 2 (means 0 and 1 are acked)
    win.markAcked(2);
    assert(win.getBase() == 2);
    assert(win.canSend() == true);

    win.addPacket(4, {9});
    assert(win.canSend() == true);
    win.addPacket(5, {10});
    assert(win.canSend() == false); // base=2, max=6 (2, 3, 4, 5)

    std::cout << "test_basic_window passed!\n";
}

void test_window_timeout() {
    Window win(4);
    win.addPacket(0, {1});
    
    assert(win.hasTimedOut(0, std::chrono::milliseconds(50)) == false);
    
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    assert(win.hasTimedOut(0, std::chrono::milliseconds(50)) == true);

    win.resetSentTime(0);
    assert(win.hasTimedOut(0, std::chrono::milliseconds(50)) == false);

    win.markAcked(1);
    assert(win.hasTimedOut(0, std::chrono::milliseconds(50)) == false); // acked, so no timeout

    std::cout << "test_window_timeout passed!\n";
}

int main() {
    test_basic_window();
    test_window_timeout();
    std::cout << "All window tests passed!\n";
    return 0;
}
