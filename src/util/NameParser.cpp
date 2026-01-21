#include "NameParser.h"

bool NameParser::pushPacket(const uint8_t *data)
{
    const uint8_t _msgCount = data[2];
    const uint8_t _msgIdx = data[3];

    if (_msgCount == 0)
        return false;
    if (_msgIdx >= _msgCount)
        return false;

    if (_expectedCount != _msgCount)
        reset(_msgCount);

    if (_received[_msgIdx])
        return isComplete();

    const size_t offset = static_cast<size_t>(_msgIdx) * 4;
    for (int i = 0; i < 4; ++i)
    {
        _buffer[offset + i] = data[i + 4];
    }

    _received[_msgIdx] = true;
    _receivedCount++;

    return isComplete();
}

bool NameParser::isComplete() const
{
    return _expectedCount > 0 && _receivedCount == _expectedCount;
}

std::string NameParser::getName() const
{
    std::string s(_buffer.begin(), _buffer.end());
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
    _expectedCount = count;
    _receivedCount = 0;

    _buffer.assign(static_cast<size_t>(count) * 4, 0);
    _received.assign(count, false);
}
