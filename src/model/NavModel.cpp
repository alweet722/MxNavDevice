#include "NavModel.h"
#include "util/NameParser.h"

NameParser n;

NavModel::NavModel()
{
    _st.type = LEFT;
    _st.dist = 0;
    _st.exit = 0;
    _st.flag = NORMAL;
    _st.eta = {0, 0};
    _st.distLeft = 0;
    _st.color = 0;
    _st.name = "";
}

void NavModel::setConnected(bool c)
{
    portENTER_CRITICAL(&_mux);
    _connected = c;
    portEXIT_CRITICAL(&_mux);
}

bool NavModel::getConnected() const
{
    portENTER_CRITICAL(&_mux);
    bool c = _connected;
    portEXIT_CRITICAL(&_mux);
    return c;
}

void NavModel::setCurrentPage(Page p)
{
    portENTER_CRITICAL(&_mux);
    _currentPage = p;
    portEXIT_CRITICAL(&_mux);
}

Page NavModel::getCurrentPage() const
{
    portENTER_CRITICAL(&_mux);
    Page p = _currentPage;
    portEXIT_CRITICAL(&_mux);
    return p;
}

void NavModel::setColor(uint16_t c)
{
    portENTER_CRITICAL(&_mux);
    _st.color = c;
    portEXIT_CRITICAL(&_mux);
}

uint16_t NavModel::getColor() const
{
    portENTER_CRITICAL(&_mux);
    uint16_t c = _st.color;
    portEXIT_CRITICAL(&_mux);
    return c;
}

NavSnapshot NavModel::getSnapshot() const
{
    portENTER_CRITICAL(&_mux);
    NavSnapshot s = _st;
    portEXIT_CRITICAL(&_mux);
    return s;
}

Page NavModel::applyMessage(const uint8_t *data, size_t len)
{
    if (!data || len < 1)
        return getCurrentPage();

    Page data_page = DEF_PAGE;
    MessageType type = getMessageType(data);

    portENTER_CRITICAL(&_mux);
    switch (type)
    {
    case RESET:
        data_page = _currentPage = DEF_PAGE;
        break;
    case NAV:
        data_page = NAV_PAGE;
        _st.type = (Instruction)data[1];
        _st.dist = (uint32_t)data[2] | ((uint32_t)data[3] << 8) | ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 24);
        _st.exit = (uint8_t)data[6];
        break;
    case ETA:
        data_page = ETA_PAGE;
        _st.eta.Hours = (uint8_t)data[1];
        _st.eta.Minutes = (uint8_t)data[2];
        break;
    case DIST:
        data_page = DIST_PAGE;
        _st.distLeft = (uint32_t)data[1] | ((uint32_t)data[2] << 8) | ((uint32_t)data[3] << 16) | ((uint32_t)data[4] << 24);
        break;
    case STATE:
    {
        data_page = WARNING_PAGE;
        _st.flag = (Flag)data[1];
        if (_st.flag != NORMAL)
            _currentPage = WARNING_PAGE;
        else
            _currentPage = (Page)_pageIndex;
        break;
    }
    case PARAMETER:
    {
        ParameterType _paramType = (ParameterType)data[1];
        switch (_paramType)
        {
        case NAME:
            if (n.pushPacket(data) && n.isComplete())
                _st.name = n.getName();
            break;
        case COLOR:
            _st.color = (uint16_t)data[2] | ((uint16_t)data[3] << 8);
            break;
        }
        break;
    }
    }
    portEXIT_CRITICAL(&_mux);

    return data_page;
}

void NavModel::nextUserPage()
{
    portENTER_CRITICAL(&_mux);
    if (_currentPage == DEF_PAGE)
        return;
    ++_pageIndex;
    if (_pageIndex > 2)
        _pageIndex = 0;
    _currentPage = (Page)_pageIndex;
    portEXIT_CRITICAL(&_mux);
}

void NavModel::prevUserPage()
{
    portENTER_CRITICAL(&_mux);
    if (_currentPage == DEF_PAGE)
        return;
    --_pageIndex;
    if (_pageIndex < 0)
        _pageIndex = 2;
    _currentPage = (Page)_pageIndex;
    portEXIT_CRITICAL(&_mux);
}

MessageType NavModel::getMessageType(const uint8_t *data) const
{
    return (MessageType)data[0];
}

ParameterType NavModel::getParameterType(const uint8_t *data) const
{
    if (getMessageType(data) != PARAMETER)
        return ERROR;
    return (ParameterType)data[1];
}
