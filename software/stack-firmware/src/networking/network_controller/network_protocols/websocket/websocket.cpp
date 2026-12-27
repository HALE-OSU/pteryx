#include "websocket.h"
#include "serial_logger/serial_logger.h"
#include <vector>

void Websocket::setup() {
    // Setup windows socket
#ifdef _WIN32
    INT rc;
    WSADATA wsaData;

    rc = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (rc) {
        printf("WSAStartup Failed.\n");
        SerialLogger::logError("Websockets started failed");
        return;
    }
#endif

    ws = easywsclient::WebSocket::from_url("ws://localhost:8080");
    if (!ws) {
        // TODO: error log
        SerialLogger::logError(
            "Failed to connect to websockets at ws://localhost:8080.");

        return;
    }

    // ws->send("hello from native sim");
}

void Websocket::loop(
    const std::function<void(const uint8_t*, size_t)>& onPacket) {
    if (!ws) return;

    if (ws->getReadyState() != WebSocket::CLOSED) {
        ws->poll(100);  // ms timeout
        ws->dispatchBinary([&](const std::vector<uint8_t>& packet) {
            onPacket(packet.data(), packet.size());
        });
    }
}

void Websocket::send(const uint8_t* data, size_t packetSize) {
    if (!ws) return;

    // easywsclient takes a vector, so the packet has to be copied out of the
    // packet builder's buffer to be sent
    // TODO: move to shared scope
    std::vector<uint8_t> dataVec(data, data + packetSize);

    ws->sendBinary(dataVec);
}
