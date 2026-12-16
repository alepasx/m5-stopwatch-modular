#include "ble_presenter.h"
#include <new>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <host/ble_hs.h>
#include <services/gatt/ble_svc_gatt.h>

namespace {
const uint8_t kKeyboardReportMap[] = {
    0x05, 0x01,       // Usage Page (Generic Desktop)
    0x09, 0x06,       // Usage (Keyboard)
    0xA1, 0x01,       // Collection (Application)
    0x85, 0x01,       //   Report ID (1)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0xE0,       //   Usage Minimum (224)
    0x29, 0xE7,       //   Usage Maximum (231)
    0x15, 0x00,       //   Logical Minimum (0)
    0x25, 0x01,       //   Logical Maximum (1)
    0x75, 0x01,       //   Report Size (1)
    0x95, 0x08,       //   Report Count (8)
    0x81, 0x02,       //   Input (Data, Variable, Absolute) - Modifier byte
    0x95, 0x01,       //   Report Count (1)
    0x75, 0x08,       //   Report Size (8)
    0x81, 0x01,       //   Input (Constant) - Reserved byte
    0x95, 0x06,       //   Report Count (6)
    0x75, 0x08,       //   Report Size (8)
    0x15, 0x00,       //   Logical Minimum (0)
    0x25, 0x65,       //   Logical Maximum (101)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0x00,       //   Usage Minimum (0)
    0x29, 0x65,       //   Usage Maximum (101)
    0x81, 0x00,       //   Input (Data, Array) - Key array (6 keys)
    0xC0              // End Collection
};
}

bool BlePresenter::begin(const String& deviceName, int batteryLevel) {
    if (server_) return true;
    connected_ = false;
    connHandle_ = BLE_HS_CONN_HANDLE_NONE;
    const String advName = deviceName.isEmpty() ? String("StopWatch Slide") : deviceName;
    if (!BLEDevice::init(advName)) return false;
    BLESecurity::resetSecurity();
    BLEDevice::setSecurityCallbacks(this);
    BLESecurity::setCapability(ESP_IO_CAP_NONE);
    BLESecurity::setAuthenticationMode(true, false, true);
    BLESecurity::setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    BLESecurity::setRespEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    ble_hs_cfg.sm_sc_only = 0;

    server_ = BLEDevice::createServer();
    if (!server_) {
        BLEDevice::setSecurityCallbacks(nullptr);
        BLESecurity::resetSecurity();
        BLEDevice::deinit(false);
        return false;
    }
    server_->setCallbacks(this);
    server_->advertiseOnDisconnect(true);

    hid_ = new (std::nothrow) BLEHIDDevice(server_);
    if(!hid_) {stop();return false;}
    hid_->manufacturer()->setValue("M5Stack");
    hid_->pnp(0x02, 0xe502, 0xa111, 0x0210);
    hid_->hidInfo(0x00, 0x01);
    hid_->reportMap(const_cast<uint8_t*>(kKeyboardReportMap), sizeof(kKeyboardReportMap));
    input_ = hid_->inputReport(1);
    if (batteryLevel >= 0) {
        hid_->setBatteryLevel(static_cast<uint8_t>(batteryLevel > 100 ? 100 : batteryLevel));
    }
    hid_->startServices();

    auto* advertising = BLEDevice::getAdvertising();
    if (!advertising) {
        stop();
        return false;
    }
    advertising->setAppearance(HID_KEYBOARD);
    advertising->addServiceUUID(hid_->hidService()->getUUID());
    advertising->setScanResponse(true);
    advertising->setMinPreferred(0x06);
    advertising->setMaxPreferred(0x12);
    if (!advertising->start()) {
        stop();
        return false;
    }
    ble_svc_gatt_changed(1, 0xffff);
    return true;
}

void BlePresenter::stop() {
    if (!server_) return;
    server_->advertiseOnDisconnect(false);
    BLEDevice::stopAdvertising();
    if (connected_.load()) {
        const uint16_t handle = connHandle_.load();
        if (handle != BLE_HS_CONN_HANDLE_NONE) server_->disconnect(handle);
        const uint32_t deadline = millis() + 250;
        while (connected_.load() && int32_t(millis() - deadline) < 0) delay(5);
    }
    server_->setCallbacks(nullptr);
    BLEDevice::setSecurityCallbacks(nullptr);
    BLESecurity::resetSecurity();
    connected_ = false;
    connHandle_ = BLE_HS_CONN_HANDLE_NONE;
    BLEDevice::deinit(false);
    delete hid_;
    hid_ = nullptr;
    input_ = nullptr;
    server_ = nullptr;
}

bool BlePresenter::sendKey(uint8_t keycode, uint8_t modifiers) {
    if (!connected_.load() || !input_ || !keycode) return false;
    uint8_t report[8] = {modifiers, 0, keycode, 0, 0, 0, 0, 0};
    input_->setValue(report, sizeof(report));
    input_->notify();
    delay(12);
    uint8_t release[8] = {};
    input_->setValue(release, sizeof(release));
    input_->notify();
    return true;
}

void BlePresenter::setBattery(int level) {
    if (!hid_ || level < 0) return;
    hid_->setBatteryLevel(static_cast<uint8_t>(level > 100 ? 100 : level));
}

void BlePresenter::onConnect(BLEServer*, ble_gap_conn_desc* desc) {
    connHandle_ = desc ? desc->conn_handle : BLE_HS_CONN_HANDLE_NONE;
    connected_ = true;
}

void BlePresenter::onDisconnect(BLEServer*, ble_gap_conn_desc*) {
    connected_ = false;
    connHandle_ = BLE_HS_CONN_HANDLE_NONE;
}
