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
    std::string trimName(void) const;
    void clear(void);

private:
    void reset(uint8_t);

    uint8_t m_expectedCount = 0;
    uint8_t m_receivedCount = 0;

    std::vector<uint8_t> m_buffer;
    std::vector<bool> m_received;
};