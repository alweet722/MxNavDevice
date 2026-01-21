#include "BleNavServer.h"

static constexpr const char *NAV_UUID = "6b7b3c94-1fdc-4f5b-97be-14adb4ffbf4d";
static constexpr const char *SERVICE_UUID = "6b7b3c93-1fdc-4f5b-97be-14adb4ffbf4d";

class BleNavServer::NavCallbacks : public NimBLECharacteristicCallbacks
{
public:
    explicit NavCallbacks(BleNavServer *parent) : _parent(parent) {}
    void onWrite(NimBLECharacteristic *ch, NimBLEConnInfo &) override
    {
        std::string v = ch->getValue();
        if (_parent && _parent->_rxCb)
            _parent->_rxCb((const uint8_t *)v.data(), v.size());
    };

private:
    BleNavServer *_parent;
};

class BleNavServer::ServerCallbacks : public NimBLEServerCallbacks
{
public:
    explicit ServerCallbacks(BleNavServer *parent) : _parent(parent) {}
    void onConnect(NimBLEServer *, NimBLEConnInfo &) override
    {
        if (_parent && _parent->_connCb)
            _parent->_connCb(true);
    }
    void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override
    {
        if (_parent && _parent->_connCb)
            _parent->_connCb(false);
        NimBLEDevice::startAdvertising();
    }

private:
    BleNavServer *_parent;
};

void BleNavServer::begin(const std::string &deviceName)
{
    NimBLEDevice::setDeviceName(deviceName);
    NimBLEDevice::init(deviceName);
    NimBLEDevice::setPower(ESP_PWR_LVL_P6);

    NimBLEServer *server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks(this));

    NimBLEService *svc = server->createService(SERVICE_UUID);

    NimBLECharacteristic *navChar = svc->createCharacteristic(
        NAV_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);

    navChar->setCallbacks(new NavCallbacks(this));
    svc->start();

    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    adv->addServiceUUID(SERVICE_UUID);

    NimBLEAdvertisementData scan;
    scan.setName(deviceName);
    adv->setScanResponseData(scan);
    adv->enableScanResponse(true);
    adv->start();
}