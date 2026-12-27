#include "real_can_bus.h"

#include <cstring>

// FlexCAN_T4 keeps separate state in every file that includes it, so it can
// only be included here
#include <FlexCAN_T4.h>

// CAN3 is the only CAN FD bus on a Teensy 4.1 (TX: pin 31, RX: pin 30)
static FlexCAN_T4FD<CAN3, RX_SIZE_256, TX_SIZE_16> can;

// Frames are only guaranteed to be sent in order if they share one mailbox
static const int TX_MAILBOX = 13;

static CanFrame receivedFrame;
static bool frameReceived;

static void onReceive(const CANFD_message_t& message) {
    receivedFrame.id = message.id;
    receivedFrame.size = message.len;
    memcpy(receivedFrame.data, message.buf, CAN_FRAME_SIZE);
    frameReceived = true;
}

void CanBus::setup() {
    can.begin();
    can.setBaudRate(CAN_1M_2M);
    can.setRegions(CAN_FRAME_SIZE);

    for (int i = 0; i < TX_MAILBOX; i++) {
        can.setMB(static_cast<FLEXCAN_MAILBOX>(i), RX, STD);
    }
    cancelWrite();

    can.onReceive(onReceive);
    can.enableMBInterrupts();
}

bool CanBus::read(CanFrame& frameOut) {
    frameReceived = false;

    // events() is not safe against the receive interrupt
    noInterrupts();
    can.events();
    interrupts();

    if (frameReceived) frameOut = receivedFrame;
    return frameReceived;
}

bool CanBus::write(const CanFrame& frame) {
    CANFD_message_t message;
    message.id = frame.id;
    message.len = frame.size;
    memcpy(message.buf, frame.data, frame.size);
    message.seq = true;  // Return right away if the mailbox is busy

    return can.write(static_cast<FLEXCAN_MAILBOX>(TX_MAILBOX), message);
}

void CanBus::cancelWrite() {
    can.setMB(static_cast<FLEXCAN_MAILBOX>(TX_MAILBOX), TX);
}
