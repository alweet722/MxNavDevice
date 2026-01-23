#include "NavModel.h"
#include "util/NameParser.h"

NameParser n;

NavModel::NavModel()
{
    m_st.type = LEFT;
    m_st.dist = 0;
    m_st.exit = 0;
    m_st.flag = NORMAL;
    m_st.eta = {0, 0};
    m_st.distLeft = 0;
    m_st.color = 0;
    m_st.name = "";
}

void NavModel::setConnected(bool c)
{
    portENTER_CRITICAL(&m_mux);
    m_connected = c;
    portEXIT_CRITICAL(&m_mux);
}

bool NavModel::getConnected() const
{
    portENTER_CRITICAL(&m_mux);
    bool c = m_connected;
    portEXIT_CRITICAL(&m_mux);
    return c;
}

void NavModel::setCurrentPage(Page p)
{
    portENTER_CRITICAL(&m_mux);
    m_currentPage = p;
    portEXIT_CRITICAL(&m_mux);
}

Page NavModel::getCurrentPage() const
{
    portENTER_CRITICAL(&m_mux);
    Page p = m_currentPage;
    portEXIT_CRITICAL(&m_mux);
    return p;
}

void NavModel::setColor(uint16_t c)
{
    portENTER_CRITICAL(&m_mux);
    m_st.color = c;
    portEXIT_CRITICAL(&m_mux);
}

uint16_t NavModel::getColor() const
{
    portENTER_CRITICAL(&m_mux);
    uint16_t c = m_st.color;
    portEXIT_CRITICAL(&m_mux);
    return c;
}

void NavModel::setName(std::string n)
{
    portENTER_CRITICAL(&m_mux);
    m_st.name = n;
    portEXIT_CRITICAL(&m_mux);
}

std::string NavModel::getName(void) const
{
    portENTER_CRITICAL(&m_mux);
    std::string n = m_st.name;
    portEXIT_CRITICAL(&m_mux);
    return n;
}

bool NavModel::getNameReceived(void) const
{
    portENTER_CRITICAL(&m_mux);
    bool r = n.isComplete();
    portEXIT_CRITICAL(&m_mux);
    return r;
}

NavSnapshot NavModel::getSnapshot() const
{
    portENTER_CRITICAL(&m_mux);
    NavSnapshot s = m_st;
    portEXIT_CRITICAL(&m_mux);
    return s;
}

Page NavModel::applyMessage(const uint8_t *data, size_t len)
{
    if (!data || len < 1)
        return getCurrentPage();

    Page data_page = DEF_PAGE;
    MessageType type = getMessageType(data);

    portENTER_CRITICAL(&m_mux);
    switch (type)
    {
    case RESET:
        data_page = m_currentPage = DEF_PAGE;
        break;
    case NAV:
        data_page = NAV_PAGE;
        m_st.type = (Instruction)data[1];
        m_st.dist = (uint32_t)data[2] | ((uint32_t)data[3] << 8) | ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 24);
        m_st.exit = (uint8_t)data[6];
        break;
    case ETA:
        data_page = ETA_PAGE;
        m_st.eta.Hours = (uint8_t)data[1];
        m_st.eta.Minutes = (uint8_t)data[2];
        break;
    case DIST:
        data_page = DIST_PAGE;
        m_st.distLeft = (uint32_t)data[1] | ((uint32_t)data[2] << 8) | ((uint32_t)data[3] << 16) | ((uint32_t)data[4] << 24);
        break;
    case STATE:
    {
        data_page = WARNING_PAGE;
        m_st.flag = (Flag)data[1];
        if (m_st.flag != NORMAL)
            m_currentPage = WARNING_PAGE;
        else
            m_currentPage = (Page)m_pageIndex;
        break;
    }
    case PARAMETER:
    {
        ParameterType m_paramType = (ParameterType)data[1];
        switch (m_paramType)
        {
        case NAME:
            if (n.pushPacket(data) && n.isComplete())
            {
                std::string m_rxName = n.trimName();
                if (m_st.name != m_rxName)
                    m_st.name = m_rxName;
            }
            break;
        case COLOR:
            m_st.color = (uint16_t)data[2] | ((uint16_t)data[3] << 8);
            break;
        }
        break;
    }
    }
    portEXIT_CRITICAL(&m_mux);

    return data_page;
}

void NavModel::nextUserPage()
{
    portENTER_CRITICAL(&m_mux);
    if (m_currentPage == DEF_PAGE)
        return;
    ++m_pageIndex;
    if (m_pageIndex > 2)
        m_pageIndex = 0;
    m_currentPage = (Page)m_pageIndex;
    portEXIT_CRITICAL(&m_mux);
}

void NavModel::prevUserPage()
{
    portENTER_CRITICAL(&m_mux);
    if (m_currentPage == DEF_PAGE)
        return;
    --m_pageIndex;
    if (m_pageIndex < 0)
        m_pageIndex = 2;
    m_currentPage = (Page)m_pageIndex;
    portEXIT_CRITICAL(&m_mux);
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
