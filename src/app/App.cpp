#include "App.h"
#include <Arduino.h>
#include <cstring>

#ifdef CONFIG_IDF_TARGET_ESP32S3
#define DISPLAY_BLK 42
#define UP_PIN 14
#define PW_PIN 15
#define DOWN_PIN 16
#else
#define DISPLAY_BLK 33
#endif

App *App::m_self = nullptr;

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
    if (m_uiTaskHandle)
        notify(m_uiTaskHandle);
}

void App::notifyUIFromISR()
{
    if (m_uiTaskHandle)
        notifyFromISR(m_uiTaskHandle);
}

void App::m_processRxMessage(const uint8_t *data, size_t len)
{
    if (m_model.getMessageType(data) == PARAMETER)
    {
        m_model.applyMessage(data, len);
        switch (m_model.getParameterType(data))
        {
        case NAME:
            if (m_model.getNameReceived())
            {
                m_prefs.putString("dev_id", m_model.getName().c_str());
                ESP.restart();
            }
            return;
        case COLOR:
            m_model.setCurrentPage(DEF_PAGE);
            m_prefs.putUShort("color", m_model.getColor());
            m_dirtyFlag = true;
            notifyUI();
            return;
        }
    }

    if (m_model.getCurrentPage() == DEF_PAGE)
        m_model.setCurrentPage(NAV_PAGE);

    Page dataPage = m_model.applyMessage(data, len);
    (void)dataPage;
    if (m_dirtyFlag || dataPage != m_model.getCurrentPage())
        return;

    m_dirtyFlag = true;
    notifyUI();
}

void IRAM_ATTR App::nextPageISR()
{
    if (!m_self)
        return;
    if (m_self->m_model.getCurrentPage() == DEF_PAGE)
        return;
    m_self->m_model.nextUserPage();
    m_self->m_dirtyFlag = true;
    m_self->notifyUIFromISR();
}

void IRAM_ATTR App::prevPageISR()
{
    if (!m_self)
        return;
    if (m_self->m_model.getCurrentPage() == DEF_PAGE)
        return;
    m_self->m_model.prevUserPage();
    m_self->m_dirtyFlag = true;
    m_self->notifyUIFromISR();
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
        const Page p = m_model.getCurrentPage();
        const NavSnapshot s = m_model.getSnapshot();
        const bool c = m_model.getConnected();

        m_ui.render(p, s, c);
        m_dirtyFlag = false;
    }
}

void App::begin()
{
    m_self = this;

    pinMode(DISPLAY_BLK, OUTPUT);
#ifdef CONFIG_IDF_TARGET_ESP32S3
    pinMode(UP_PIN, INPUT_PULLUP);
    pinMode(DOWN_PIN, INPUT_PULLUP);
    attachInterrupt(UP_PIN, nextPageISR, FALLING);
    attachInterrupt(DOWN_PIN, prevPageISR, FALLING);
#endif

    Serial.begin(115200);

    m_ui.begin();

    xTaskCreatePinnedToCore(uiTaskTrampoline, "uiTask", 8192, this, 10, &m_uiTaskHandle, 1);

    m_prefs.begin("mx_nav", false);

    if (!m_prefs.isKey("dev_id"))
    {
        String name = "MX-NAV_" + String(random(0xFFFF), HEX);
        m_prefs.putString("dev_id", name);
    }
    m_serverName = m_prefs.getString("dev_id").c_str();
    m_model.setName(m_serverName.c_str());

    if (!m_prefs.isKey("color"))
    {
        m_prefs.putUShort("color", TFT_GREENYELLOW);
    }
    m_model.setColor(m_prefs.getUShort("color"));

    m_server.onConnection([this](bool connected)
                          {
    m_model.setConnected(connected);
    if (!connected) 
        m_model.setCurrentPage(DEF_PAGE);
    m_dirtyFlag = true;
    notifyUI(); });

    m_server.onRx([this](const uint8_t *data, size_t len)
                  {
    if (len != 8) 
    {
        m_model.setCurrentPage(DEF_PAGE);
        m_dirtyFlag = true;
        notifyUI();
        return;
    }

    m_processRxMessage(data, len); });

    m_server.begin(m_serverName);

    m_model.setCurrentPage(DEF_PAGE);
    m_dirtyFlag = true;
    notifyUI();

    m_ui.fadeInBacklight(DISPLAY_BLK);
}

void App::loop()
{
    vTaskDelay(portMAX_DELAY);
}