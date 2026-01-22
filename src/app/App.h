#pragma once
#include <Preferences.h>
#include "model/NavModel.h"
#include "ble/BleNavServer.h"
#include "ui/DisplayUI.h"

class App
{
public:
    void begin();
    void loop();

private:
    static void uiTaskTrampoline(void *arg);
    void uiTask();

    static void IRAM_ATTR nextPageISR();
    static void IRAM_ATTR prevPageISR();

    void notifyUI();
    void notifyUIFromISR();

private:
    Preferences m_prefs;
    std::string m_serverName;

    NavModel m_model;
    BleNavServer m_server;
    DisplayUI m_ui;

    TaskHandle_t m_uiTaskHandle = nullptr;
    volatile bool m_dirtyFlag = false;

    uint16_t m_currentColor = TFT_GREENYELLOW;

    void m_processRxMessage(const uint8_t *, size_t);

    static App *m_self;
};