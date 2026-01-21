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
    Preferences _prefs;
    std::string _serverName = "MX-NAV";

    NavModel _model;
    BleNavServer _server;
    DisplayUI _ui;

    TaskHandle_t _uiTaskHandle = nullptr;
    volatile bool _dirtyFlag = false;

    uint16_t _currentColor = TFT_GREENYELLOW;

    static App *_self;
};