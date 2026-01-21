#include <cstdint>
#include <array>
#include <vector>
#include <string>
#include <algorithm>

class NameParser
{
public:
    bool pushPacket(const uint8_t *);
    bool isComplete(void) const;
    std::string getName(void) const;
    void clear(void);

private:
    void reset(uint8_t);

    uint8_t _expectedCount = 0;
    uint8_t _receivedCount = 0;

    std::vector<uint8_t> _buffer;
    std::vector<bool> _received;
};