#pragma once
#include <Arduino.h>
#include <Preferences.h>

enum Flag : uint8_t
{
    NORMAL,
    WRONG_WAY,
    OFF_ROUTE,
    REROUTE
};

enum Instruction : uint8_t
{
    LEFT,
    RIGHT,
    SHARP_LEFT,
    SHARP_RIGHT,
    SLIGHT_LEFT,
    SLIGHT_RIGHT,
    STRAIGHT,
    ENTER_ROUNDABOUT,
    EXIT_ROUNDABOUT,
    U_TURN,
    GOAL,
    DEPART,
    KEEP_LEFT,
    KEEP_RIGHT,
    END
};

enum MessageType
{
    RESET = 0xFF,
    NAV = 0x01,
    ETA = 0x02,
    DIST = 0x04,
    STATE = 0x08,
    PARAMETER = 0x10
};

enum ParameterType
{
    NAME = 0x01,
    COLOR = 0x02,
    ERROR = 0xFF
};

enum Page
{
    NAV_PAGE,
    ETA_PAGE,
    DIST_PAGE,
    DEF_PAGE,
    WARNING_PAGE
};

typedef struct
{
    uint8_t Hours;
    uint8_t Minutes;
} Time;

typedef struct
{
    Instruction type;
    uint32_t dist;
    uint8_t exit;
    Flag flag;
    Time eta;
    uint32_t distLeft;
    uint16_t color;
    std::string name;
} NavSnapshot;

class NavModel
{
public:
    NavModel();

    Page applyMessage(const uint8_t *data, size_t len);

    void setConnected(bool c);
    bool getConnected(void) const;

    NavSnapshot getSnapshot(void) const;

    void setCurrentPage(Page p);
    Page getCurrentPage(void) const;

    void setColor(uint16_t);
    uint16_t getColor(void) const;

    void setName(std::string);
    std::string getName(void) const;

    bool getNameReceived(void) const;

    void nextUserPage(void);
    void prevUserPage(void);

    MessageType getMessageType(const uint8_t *data) const;
    ParameterType getParameterType(const uint8_t *data) const;

private:
    NavSnapshot m_st;
    bool m_connected = false;

    Page m_currentPage = DEF_PAGE;
    int m_pageIndex = 0;

    mutable portMUX_TYPE m_mux = portMUX_INITIALIZER_UNLOCKED;
};