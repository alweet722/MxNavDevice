#include "App.h"
#include <Arduino.h>
#include <sstream>
#include <iomanip>

#ifdef CONFIG_IDF_TARGET_ESP32S3
#define DISPLAY_BLK 42
#define UP_PIN 14
#define PW_PIN 15
#define DOWN_PIN 16
#else
#define DISPLAY_BLK 33
#endif

App *App::_self = nullptr;

static inline void notify(TaskHandle_t h)
{
    xTaskGenericNotify(h, 0, 0, eIncrement, __null);
}

static inline void notifyFromISR(TaskHandle_t h)
{
    BaseType_t hpTaskWoken = pdFALSE;
    vTaskGenericNotifyGiveFromISR(h, 0, &hpTaskWoken);
    if (hpTaskWoken)
        vPortEvaluateYieldFromISR(0);
}

void App::notifyUI()
{
    if (_uiTaskHandle)
        notify(_uiTaskHandle);
}

void App::notifyUIFromISR()
{
    if (_uiTaskHandle)
        notifyFromISR(_uiTaskHandle);
}

void IRAM_ATTR App::nextPageISR()
{
    if (!_self)
        return;
    if (_self->_model.getCurrentPage() == DEF_PAGE)
        return;
    _self->_model.nextUserPage();
    _self->_dirtyFlag = true;
    _self->notifyUIFromISR();
}

void IRAM_ATTR App::prevPageISR()
{
    if (!_self)
        return;
    if (_self->_model.getCurrentPage() == DEF_PAGE)
        return;
    _self->_model.prevUserPage();
    _self->_dirtyFlag = true;
    _self->notifyUIFromISR();
}

void App::uiTaskTrampoline(void *arg)
{
    static_cast<App *>(arg)->uiTask();
}

void App::uiTask()
{
    for (;;)
    {
        ulTaskGenericNotifyTake(0, pdTRUE, portMAX_DELAY);
        const Page p = _model.getCurrentPage();
        const NavSnapshot s = _model.getSnapshot();
        const bool c = _model.getConnected();

        _ui.render(p, s, c);
        _dirtyFlag = false;
    }
}

void App::begin()
{
    _self = this;

    pinMode(DISPLAY_BLK, OUTPUT);
#ifdef CONFIG_IDF_TARGET_ESP32S3
    pinMode(UP_PIN, INPUT_PULLUP);
    pinMode(DOWN_PIN, INPUT_PULLUP);
    attachInterrupt(UP_PIN, nextPageISR, FALLING);
    attachInterrupt(DOWN_PIN, prevPageISR, FALLING);
#endif

    Serial.begin(115200);

    _ui.begin();

    xTaskCreatePinnedToCore(uiTaskTrampoline, "uiTask", 8192, this, 10, &_uiTaskHandle, 1);

    _prefs.begin("mx_nav", false);
    if (!_prefs.isKey("uuid"))
    {
        uint32_t uuid = random(0xFFFF);
        _prefs.putUInt("uuid", uuid);
    }

    std::stringstream s;
    s << std::hex << _prefs.getUInt("uuid");
    _serverName = _serverName + "_" + s.str();

    if (!_prefs.isKey("color"))
    {
        _prefs.putUShort("color", TFT_GREENYELLOW);
    }
    _model.setColor(_prefs.getUShort("color"));

    _server.onConnection([this](bool connected)
                         {
    _model.setConnected(connected);
    if (!connected) 
        _model.setCurrentPage(DEF_PAGE);
    _dirtyFlag = true;
    notifyUI(); });

    _server.onRx([this](const uint8_t *data, size_t len)
                 {
    if (len != 8) 
    {
        _model.setCurrentPage(DEF_PAGE);
        _dirtyFlag = true;
        notifyUI();
        return;
    }

    if (_model.getMessageType(data) == PARAMETER && _model.getParameterType(data) == COLOR)
    {   
        _model.setCurrentPage(DEF_PAGE); 
        _model.applyMessage(data, len);
        _prefs.putUShort("color", _model.getColor());
        _dirtyFlag = true;
        notifyUI();
        return;
    }

    if (_model.getCurrentPage() == DEF_PAGE)
        _model.setCurrentPage(NAV_PAGE);

    Page dataPage = _model.applyMessage(data, len);
    (void)dataPage;
    if (_dirtyFlag || dataPage != _model.getCurrentPage())
        return;

    _dirtyFlag = true;
    notifyUI(); });

    _server.begin(_serverName);

    _model.setCurrentPage(DEF_PAGE);
    _dirtyFlag = true;
    notifyUI();

    _ui.fadeInBacklight(DISPLAY_BLK);
}

void App::loop()
{
    vTaskDelay(portMAX_DELAY);
}