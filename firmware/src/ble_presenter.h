#pragma once

#include <Arduino.h>
#include <BLEHIDDevice.h>
#include <BLESecurity.h>
#include <BLEServer.h>
#include <host/ble_hs.h>
#include <atomic>

class BlePresenter : private BLEServerCallbacks, private BLESecurityCallbacks {
public:
    bool begin(const String& deviceName, int batteryLevel = -1);
    void stop();
    bool active() const { return server_ != nullptr; }
    bool connected() const { return connected_.load(); }
    bool sendKey(uint8_t keycode, uint8_t modifiers = 0);
    void setBattery(int level);

private:
    void onConnect(BLEServer* server, ble_gap_conn_desc* desc) override;
    void onDisconnect(BLEServer* server, ble_gap_conn_desc* desc) override;
    uint32_t onPassKeyRequest() override { return 0; }
    void onPassKeyNotify(uint32_t) override {}
    bool onSecurityRequest() override { return true; }
    bool onConfirmPIN(uint32_t) override { return true; }
    bool onAuthorizationRequest(uint16_t, uint16_t, bool) override { return true; }
    void onAuthenticationComplete(ble_gap_conn_desc*) override {}

    BLEServer* server_ = nullptr;
    BLEHIDDevice* hid_ = nullptr;
    BLECharacteristic* input_ = nullptr;
    std::atomic<uint16_t> connHandle_{BLE_HS_CONN_HANDLE_NONE};
    std::atomic<bool> connected_{false};
};
