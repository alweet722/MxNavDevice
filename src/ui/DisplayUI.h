#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <TFT_eSPI.h>
#include "model/NavModel.h"

class DisplayUI
{
public:
    void begin();
    void render(Page page, const NavSnapshot &s, bool connected);

    void fadeInBacklight(int pin);

private:
    void m_allocateMem(void);
    void m_loadFonts(void);
    void m_initDisplay(void);

    void m_setStartupDisplay(void);
    void m_setDisplayConnected(bool connected);

    void m_updateDirections(Instruction type, uint32_t dist, uint8_t exit, uint16_t color);
    void m_updateEta(Time eta, uint16_t color);
    void m_updateDistanceLeft(uint32_t distLeft, uint16_t color);
    void m_updateState(Flag flag, uint16_t color);

private:
    int _colorDepth =
#ifdef BOARD_HAS_PSRAM
        16;
#else
        8;
#endif

    TFT_eSPI m_display;
    TFT_eSprite m_mainSprite = TFT_eSprite(&m_display);
    TFT_eSprite m_exitSprite = TFT_eSprite(&m_display);
    TFT_eSprite m_connSprite = TFT_eSprite(&m_display);

    uint16_t *p_stateBuf = nullptr;
    uint16_t *p_logoBuf = nullptr;
    uint16_t *p_btBuf = nullptr;
    uint16_t *p_dirBuf = nullptr;
};