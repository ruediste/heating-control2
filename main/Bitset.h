#pragma once

#include <cstdint>
#include <memory>
#include <cstring>

class Bitset
{
public:
    // Constructor: allocates a bitset of 'size' bits
    explicit Bitset(uint16_t size) : m_size(size)
    {
        m_numBytes = (size + 7) / 8;
        m_bitset = std::unique_ptr<uint8_t[]>(new uint8_t[m_numBytes]);
        if (m_bitset)
        {
            // Initialize all bits to 0 (cleared)
            memset(m_bitset.get(), 0, m_numBytes);
        }
    }

    // Destructor is implicitly handled by std::unique_ptr

    // Copy constructor
    Bitset(const Bitset &other) : m_size(other.m_size), m_numBytes(other.m_numBytes)
    {
        m_bitset = std::unique_ptr<uint8_t[]>(new uint8_t[m_numBytes]);
        if (m_bitset)
        {
            memcpy(m_bitset.get(), other.m_bitset.get(), m_numBytes);
        }
    }

    // Copy assignment operator
    Bitset &operator=(const Bitset &other)
    {
        if (this != &other)
        {
            m_size = other.m_size;
            m_numBytes = other.m_numBytes;
            m_bitset = std::unique_ptr<uint8_t[]>(new uint8_t[m_numBytes]);
            if (m_bitset)
            {
                memcpy(m_bitset.get(), other.m_bitset.get(), m_numBytes);
            }
        }
        return *this;
    }

    // Move constructor
    Bitset(Bitset &&other) noexcept = default;

    // Move assignment operator
    Bitset &operator=(Bitset &&other) noexcept = default;

    // Set a bit at the given index
    void set(uint16_t index)
    {
        if (index < m_size)
        {
            m_bitset[index / 8] |= (1 << (index % 8));
        }
    }

    // Clear a bit at the given index
    void clear(uint16_t index)
    {
        if (index < m_size)
        {
            m_bitset[index / 8] &= ~(1 << (index % 8));
        }
    }

    // Check if a bit at the given index is set
    bool isSet(uint16_t index) const
    {
        if (index < m_size)
        {
            return (m_bitset[index / 8] & (1 << (index % 8))) != 0;
        }
        return false; // Out of bounds
    }

    // Check if a bit at the given index is cleared
    bool isCleared(uint16_t index) const
    {
        return !isSet(index);
    }

    // Find the first cleared bit
    int16_t findFirstCleared() const
    {
        for (uint16_t byteIndex = 0; byteIndex < m_numBytes; ++byteIndex)
        {
            if (m_bitset[byteIndex] != 0xff)
            {
                for (uint8_t bitOffset = 0; bitOffset < 8; ++bitOffset)
                {
                    uint16_t currentBitIndex = byteIndex * 8 + bitOffset;
                    if (currentBitIndex < m_size && !isSet(currentBitIndex))
                    {
                        return currentBitIndex;
                    }
                }
            }
        }
        return -1; // No cleared bit found
    }

    // Find the first set bit
    int16_t findFirstSet() const
    {
        for (uint16_t byteIndex = 0; byteIndex < m_numBytes; ++byteIndex)
        {
            if (m_bitset[byteIndex] != 0x00)
            {
                for (uint8_t bitOffset = 0; bitOffset < 8; ++bitOffset)
                {
                    uint16_t currentBitIndex = byteIndex * 8 + bitOffset;
                    if (currentBitIndex < m_size && isSet(currentBitIndex))
                    {
                        return currentBitIndex;
                    }
                }
            }
        }
        return -1; // No set bit found
    }

    // Count the number of cleared bits
    uint16_t countCleared() const
    {
        uint16_t count = 0;
        for (uint16_t i = 0; i < m_size; ++i)
        {
            if (!isSet(i))
            {
                count++;
            }
        }
        return count;
    }

    // Get a pointer to the underlying buffer
    uint8_t *data() const { return m_bitset.get(); }

    // Get the size of the bitset in bits
    uint16_t size() const { return m_size; }

    // Get the size of the underlying buffer in bytes
    uint16_t numBytes() const { return m_numBytes; }

    // Set all bits to 1
    void setAll()
    {
        memset(m_bitset.get(), 0xff, m_numBytes);
    }

    // Clear all bits to 0
    void clearAll()
    {
        memset(m_bitset.get(), 0x00, m_numBytes);
    }

private:
    std::unique_ptr<uint8_t[]> m_bitset;
    uint16_t m_size;     // Size in bits
    uint16_t m_numBytes; // Size of the underlying byte array
};
