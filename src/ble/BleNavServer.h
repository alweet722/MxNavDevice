#pragma once
#include <functional>
#include "NimBLEDevice.h"

class BleNavServer
{
public:
    using RxCallback = std::function<void(const uint8_t *data, size_t len)>;
    using ConnCallback = std::function<void(bool connected)>;

    void begin(const std::string &deviceName);
    void onRx(RxCallback cb) { _rxCb = std::move(cb); }
    void onConnection(ConnCallback cb) { _connCb = std::move(cb); }

private:
    RxCallback _rxCb;
    ConnCallback _connCb;

    class ServerCallbacks;
    class NavCallbacks;
};