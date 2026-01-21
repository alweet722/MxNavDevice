#include "DisplayUI.h"
#include "assets/glyphs.h"

static constexpr int MAIN_TEXT_POS_Y = 190;

#ifdef MX_5
static constexpr const char *car_bitmap = "/icons/mx-5-nanb.bin";
static constexpr const int car_bitmap_height = 37;
#endif

#ifdef MIATA
static constexpr const char *car_bitmap = "/icons/miata.bin";
static constexpr const int car_bitmap_height = 44;
#endif

void DisplayUI::_allocateMem()
{
#ifdef BOARD_HAS_PSRAM
    _pStateBuf = (uint16_t *)ps_malloc(150 * 150 * 2);
    _pLogoBuf = (uint16_t *)ps_malloc(200 * car_bitmap_height * 2);
    _pBtBuf = (uint16_t *)ps_malloc(200 * car_bitmap_height * 2);
    _pDirBuf = (uint16_t *)ps_malloc(100 * 100 * 2);
#else
    _pStateBuf = (uint16_t *)malloc(150 * 150 * 2);
    _pLogoBuf = (uint16_t *)malloc(200 * car_bitmap_height * 2);
    _pBtBuf = (uint16_t *)malloc(200 * car_bitmap_height * 2);
    _pDirBuf = (uint16_t *)malloc(100 * 100 * 2);
#endif
}

void DisplayUI::_loadFonts()
{
#ifdef BOARD_HAS_PSRAM
    _mainSprite.loadFont("/fonts/SF-Automaton48", LittleFS);
    _exitSprite.loadFont("/fonts/SF-Automaton36", LittleFS);
#else
    _mainSprite.setFreeFont(&FreeSans24pt7b);
    _exitSprite.setFreeFont(&FreeSans18pt7b);
#endif
}

void DisplayUI::_initDisplay()
{
    _loadFonts();

    _mainSprite.fillSprite(TFT_BLACK);
    _mainSprite.setTextSize(1);
    _mainSprite.setTextDatum(MC_DATUM);

    _exitSprite.setTextSize(1);
    _exitSprite.setTextDatum(MC_DATUM);
}

void DisplayUI::begin()
{
    LittleFS.begin();
    _allocateMem();

    _display.init();
    _display.setRotation(0);
    _display.fillScreen(TFT_BLACK);

    _mainSprite.setColorDepth(_colorDepth);
    _mainSprite.createSprite(_display.width(), _display.height());
    _mainSprite.fillSprite(TFT_BLACK);

    _exitSprite.setColorDepth(_colorDepth);
    _exitSprite.createSprite(_display.width(), _display.height());
    _exitSprite.fillSprite(TFT_BLACK);

    _connSprite.setColorDepth(_colorDepth);
    _connSprite.createSprite(15, 30);
    _connSprite.fillSprite(TFT_BLACK);

    _initDisplay();
}

void DisplayUI::_setStartupDisplay()
{
    _mainSprite.fillSprite(TFT_BLACK);
    File f = LittleFS.open(car_bitmap, "r");
    f.read((uint8_t *)_pLogoBuf, 200 * car_bitmap_height * 2);
    f.close();
}

void DisplayUI::_setDisplayConnected(bool connected)
{
    _connSprite.fillSprite(TFT_BLACK);
    if (!connected)
        return;

    File f = LittleFS.open("/icons/bt.bin", "r");
    f.read((uint8_t *)_pBtBuf, 15 * 30 * 2);
    f.close();
}

void DisplayUI::_updateDirections(Instruction type, uint32_t dist, uint8_t exit, uint16_t color)
{
    char dist_text[16];
    char exit_text[16];

    _mainSprite.fillSprite(TFT_BLACK);
    _mainSprite.setTextColor(color, TFT_BLACK);
    _exitSprite.setTextColor(color, TFT_BLACK);

    if (exit > 0)
    {
        sprintf(exit_text, "Exit %d", exit);
        _exitSprite.drawString(exit_text, 120, MAIN_TEXT_POS_Y - 40);
        _exitSprite.pushToSprite(&_mainSprite, 0, 0);
    }
    File f = LittleFS.open(paths_directions[type], "r");
    f.read((uint8_t *)_pDirBuf, 100 * 100 * 2);
    f.close();
    _mainSprite.drawBitmap(70, 50, (uint8_t *)_pDirBuf, 100, 100, color);

    if (type == END || dist > 1e6)
        return;
    if (dist >= 10000)
        sprintf(dist_text, "%d km", dist / 1000.0);
    else if (dist >= 1000)
        sprintf(dist_text, "%.1f km", dist / 1000.0);
    else
        sprintf(dist_text, "%d m", dist);
    _mainSprite.drawString(dist_text, 120, MAIN_TEXT_POS_Y);
}

void DisplayUI::_updateEta(Time eta, uint16_t color)
{
    char eta_text[16];

    _mainSprite.fillSprite(TFT_BLACK);
    _mainSprite.setTextColor(color, TFT_BLACK);

    sprintf(eta_text, "%u:%02u", eta.Hours, eta.Minutes);
    _mainSprite.drawString("ETA", 120, 90);
    _mainSprite.drawString(eta_text, 120, MAIN_TEXT_POS_Y - 40);
}

void DisplayUI::_updateDistanceLeft(uint32_t distLeft, uint16_t color)
{
    char dist_left_text[16];

    _mainSprite.fillSprite(TFT_BLACK);
    _mainSprite.setTextColor(color, TFT_BLACK);

    if (distLeft >= 10000)
        sprintf(dist_left_text, "%d km", distLeft / 1000.0);
    else if (distLeft >= 1000)
        sprintf(dist_left_text, "%.1f km", distLeft / 1000.0);
    else
        sprintf(dist_left_text, "%d m", distLeft);
    _mainSprite.drawString("Dist.", 120, 90);
    _mainSprite.drawString(dist_left_text, 120, MAIN_TEXT_POS_Y - 40);
}

void DisplayUI::_updateState(Flag flag, uint16_t color)
{
    if (flag == NORMAL)
        return;

    _mainSprite.fillSprite(TFT_BLACK);
    File f = LittleFS.open(paths_states[flag], "r");
    f.read((uint8_t *)_pStateBuf, 150 * 150 * 2);
    f.close();
    _mainSprite.drawBitmap(50, 40, (uint8_t *)_pStateBuf, 150, 150, color);
}

void DisplayUI::render(Page page, const NavSnapshot &s, bool connected)
{
    const uint16_t color = (s.color != 0) ? s.color : TFT_GREENYELLOW;

    switch (page)
    {
    case DEF_PAGE:
    {
        _setStartupDisplay();
        _mainSprite.drawBitmap(20, 100, (uint8_t *)_pLogoBuf, 200, car_bitmap_height, color);
        break;
    }
    case NAV_PAGE:
        _updateDirections(s.type, s.dist, s.exit, color);
        break;
    case ETA_PAGE:
        _updateEta(s.eta, color);
        break;
    case DIST_PAGE:
        _updateDistanceLeft(s.distLeft, color);
        break;
    case WARNING_PAGE:
        _updateState(s.flag, color);
        break;
    }

    _connSprite.fillSprite(TFT_BLACK);
    if (connected)
    {
        File f = LittleFS.open("/icons/bt.bin", "r");
        f.read((uint8_t *)_pBtBuf, 15 * 30 * 2);
        f.close();
        _connSprite.drawBitmap(0, 0, (uint8_t *)_pBtBuf, 15, 30, color);
        _connSprite.pushToSprite(&_mainSprite, 112, 10);
    }

    _mainSprite.pushSprite(0, 0);
}

void DisplayUI::fadeInBacklight(int pin)
{
    for (int i = 0; i < 127; i++)
    {
        analogWrite(pin, i);
        delay(5);
    }
}
