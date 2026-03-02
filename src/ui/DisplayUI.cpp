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

void DisplayUI::m_allocateMem()
{
#ifdef BOARD_HAS_PSRAM
    p_stateBuf = (uint16_t *)ps_malloc(150 * 150 * 2);
    p_logoBuf = (uint16_t *)ps_malloc(200 * car_bitmap_height * 2);
    p_btBuf = (uint16_t *)ps_malloc(200 * car_bitmap_height * 2);
    p_dirBuf = (uint16_t *)ps_malloc(100 * 100 * 2);
#else
    p_stateBuf = (uint16_t *)malloc(150 * 150 * 2);
    p_logoBuf = (uint16_t *)malloc(200 * car_bitmap_height * 2);
    p_btBuf = (uint16_t *)malloc(200 * car_bitmap_height * 2);
    p_dirBuf = (uint16_t *)malloc(100 * 100 * 2);
#endif
}

void DisplayUI::m_loadFonts()
{
#ifdef BOARD_HAS_PSRAM
    m_mainSprite.loadFont("/fonts/SF-Automaton48", LittleFS);
    m_exitSprite.loadFont("/fonts/SF-Automaton36", LittleFS);
#else
    m_mainSprite.setFreeFont(&FreeSans24pt7b);
    m_exitSprite.setFreeFont(&FreeSans18pt7b);
#endif
}

void DisplayUI::m_initDisplay()
{
    m_loadFonts();

    m_mainSprite.fillSprite(TFT_BLACK);
    m_mainSprite.setTextSize(1);
    m_mainSprite.setTextDatum(MC_DATUM);

    m_exitSprite.setTextSize(1);
    m_exitSprite.setTextDatum(MC_DATUM);
}

void DisplayUI::begin()
{
    LittleFS.begin();
    m_allocateMem();

    m_display.init();
    m_display.setRotation(1);
    m_display.fillScreen(TFT_BLACK);

    m_mainSprite.setColorDepth(_colorDepth);
    m_mainSprite.createSprite(m_display.width(), m_display.height());
    m_mainSprite.fillSprite(TFT_BLACK);

    m_exitSprite.setColorDepth(_colorDepth);
    m_exitSprite.createSprite(m_display.width(), m_display.height());
    m_exitSprite.fillSprite(TFT_BLACK);

    m_connSprite.setColorDepth(_colorDepth);
    m_connSprite.createSprite(15, 30);
    m_connSprite.fillSprite(TFT_BLACK);

    m_initDisplay();
}

void DisplayUI::m_setStartupDisplay()
{
    m_mainSprite.fillSprite(TFT_BLACK);
    File f = LittleFS.open(car_bitmap, "r");
    f.read((uint8_t *)p_logoBuf, 200 * car_bitmap_height * 2);
    f.close();
}

void DisplayUI::m_setDisplayConnected(bool connected)
{
    m_connSprite.fillSprite(TFT_BLACK);
    if (!connected)
        return;

    File f = LittleFS.open("/icons/bt.bin", "r");
    f.read((uint8_t *)p_btBuf, 15 * 30 * 2);
    f.close();
}

void DisplayUI::m_updateDirections(Instruction type, uint32_t dist, uint8_t exit, uint16_t color)
{
    char dist_text[16];
    char exit_text[16];

    m_mainSprite.fillSprite(TFT_BLACK);
    m_mainSprite.setTextColor(color, TFT_BLACK);
    m_exitSprite.setTextColor(color, TFT_BLACK);

    if (exit > 0)
    {
        m_exitSprite.fillSprite(TFT_BLACK);
        sprintf(exit_text, "Exit %d", exit);
        m_exitSprite.drawString(exit_text, 120, MAIN_TEXT_POS_Y - 40);
        m_exitSprite.pushToSprite(&m_mainSprite, 0, 0);
    }
    File f = LittleFS.open(paths_directions[type], "r");
    f.read((uint8_t *)p_dirBuf, 100 * 100 * 2);
    f.close();
    m_mainSprite.drawBitmap(70, 50, (uint8_t *)p_dirBuf, 100, 100, color);

    if (type == END || dist > 1e6)
        return;
    if (dist >= 10000)
        sprintf(dist_text, "%.0f km", dist / 1000.0);
    else if (dist >= 1000)
        sprintf(dist_text, "%.1f km", dist / 1000.0);
    else
        sprintf(dist_text, "%d m", dist);
    m_mainSprite.drawString(dist_text, 120, MAIN_TEXT_POS_Y);
}

void DisplayUI::m_updateEta(Time eta, uint16_t color)
{
    char eta_text[16];

    m_mainSprite.fillSprite(TFT_BLACK);
    m_mainSprite.setTextColor(color, TFT_BLACK);

    sprintf(eta_text, "%u:%02u", eta.Hours, eta.Minutes);
    m_mainSprite.drawString("ETA", 120, 90);
    m_mainSprite.drawString(eta_text, 120, MAIN_TEXT_POS_Y - 40);
}

void DisplayUI::m_updateDistanceLeft(uint32_t distLeft, uint16_t color)
{
    char dist_left_text[16];

    m_mainSprite.fillSprite(TFT_BLACK);
    m_mainSprite.setTextColor(color, TFT_BLACK);

    if (distLeft >= 10000)
        sprintf(dist_left_text, "%d km", distLeft / 1000.0);
    else if (distLeft >= 1000)
        sprintf(dist_left_text, "%.1f km", distLeft / 1000.0);
    else
        sprintf(dist_left_text, "%d m", distLeft);
    m_mainSprite.drawString("Dist.", 120, 90);
    m_mainSprite.drawString(dist_left_text, 120, MAIN_TEXT_POS_Y - 40);
}

void DisplayUI::m_updateState(Flag flag, uint16_t color)
{
    if (flag == NORMAL)
        return;

    m_mainSprite.fillSprite(TFT_BLACK);
    File f = LittleFS.open(paths_states[flag], "r");
    f.read((uint8_t *)p_stateBuf, 150 * 150 * 2);
    f.close();
    m_mainSprite.drawBitmap(50, 40, (uint8_t *)p_stateBuf, 150, 150, color);
}

void DisplayUI::render(Page page, const NavSnapshot &s, bool connected)
{
    const uint16_t color = (s.color != 0) ? s.color : TFT_GREENYELLOW;

    switch (page)
    {
    case DEF_PAGE:
    {
        m_setStartupDisplay();
        m_mainSprite.drawBitmap(20, 100, (uint8_t *)p_logoBuf, 200, car_bitmap_height, color);
        break;
    }
    case NAV_PAGE:
        m_updateDirections(s.type, s.dist, s.exit, color);
        break;
    case ETA_PAGE:
        m_updateEta(s.eta, color);
        break;
    case DIST_PAGE:
        m_updateDistanceLeft(s.distLeft, color);
        break;
    case WARNING_PAGE:
        m_updateState(s.flag, color);
        break;
    }

    m_connSprite.fillSprite(TFT_BLACK);
    if (connected)
    {
        File f = LittleFS.open("/icons/bt.bin", "r");
        f.read((uint8_t *)p_btBuf, 15 * 30 * 2);
        f.close();
        m_connSprite.drawBitmap(0, 0, (uint8_t *)p_btBuf, 15, 30, color);
        m_connSprite.pushToSprite(&m_mainSprite, 112, 10);
    }

    m_mainSprite.pushSprite(0, 0);
}

void DisplayUI::fadeInBacklight(int pin)
{
    for (int i = 0; i < 127; i++)
    {
        analogWrite(pin, i);
        delay(5);
    }
}
