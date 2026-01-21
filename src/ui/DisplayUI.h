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
    void _allocateMem();
    void _loadFonts();
    void _initDisplay();

    void _setStartupDisplay();
    void _setDisplayConnected(bool connected);

    void _updateDirections(Instruction type, uint32_t dist, uint8_t exit, uint16_t color);
    void _updateEta(Time eta, uint16_t color);
    void _updateDistanceLeft(uint32_t distLeft, uint16_t color);
    void _updateState(Flag flag, uint16_t color);

private:
    int _colorDepth =
#ifdef BOARD_HAS_PSRAM
        16;
#else
        8;
#endif

    TFT_eSPI _display;
    TFT_eSprite _mainSprite = TFT_eSprite(&_display);
    TFT_eSprite _exitSprite = TFT_eSprite(&_display);
    TFT_eSprite _connSprite = TFT_eSprite(&_display);

    uint16_t *_pStateBuf = nullptr;
    uint16_t *_pLogoBuf = nullptr;
    uint16_t *_pBtBuf = nullptr;
    uint16_t *_pDirBuf = nullptr;
};