#include "NameParser.h"

bool NameParser::pushPacket(const uint8_t *data)
{
    const uint8_t msgCount = data[2];
    const uint8_t msgIdx = data[3];

    if (msgCount == 0)
        return false;
    if (msgIdx >= msgCount)
        return false;

    if (m_expectedCount != msgCount)
        reset(msgCount);

    if (m_received[msgIdx])
        return isComplete();

    const size_t offset = static_cast<size_t>(msgIdx) * 4;
    for (int i = 0; i < 4; ++i)
    {
        m_buffer[offset + i] = data[i + 4];
    }

    m_received[msgIdx] = true;
    m_receivedCount++;

    return isComplete();
}

bool NameParser::isComplete() const
{
    return m_expectedCount > 0 && m_receivedCount == m_expectedCount;
}

std::string NameParser::trimName() const
{
    std::string s(m_buffer.begin(), m_buffer.end());
    while (!s.empty() && s.back() == '\0')
        s.pop_back();
    return s;
}

void NameParser::clear()
{
    reset(0);
}

void NameParser::reset(uint8_t count)
{
    m_expectedCount = count;
    m_receivedCount = 0;

    m_buffer.assign(static_cast<size_t>(count) * 4, 0);
    m_received.assign(count, false);
}
