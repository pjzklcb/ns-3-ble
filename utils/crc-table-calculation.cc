#include <cstdint>
#include <iostream>
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <array>

uint32_t Reverse(uint32_t value)
{
  value = ((value & 0xAAAAAAAA) >> 1) | ((value & 0x55555555) << 1);
  value = ((value & 0xCCCCCCCC) >> 2) | ((value & 0x33333333) << 2);
  value = ((value & 0xF0F0F0F0) >> 4) | ((value & 0x0F0F0F0F) << 4);
  value = ((value & 0xFF00FF00) >> 8) | ((value & 0x00FF00FF) << 8);
  value = (value >> 16) | (value << 16);

  return value;
}

void CrcTable(uint32_t* tableCRC, uint16_t LengthCRC, uint32_t poly, bool reverseIn, bool reverseOut)
{
    const uint32_t mask = (1 << (LengthCRC - 1));
    const uint32_t mask1 = (LengthCRC == 32) ? 0xffffffff : (1 << LengthCRC) - 1;

    for (int32_t i = 0; i < 256; i++)
    {
        uint32_t crc = reverseIn ? (Reverse(i) >> (32-LengthCRC)) >> (LengthCRC-8) : i;
        for (uint8_t bit = 0; bit < LengthCRC; bit++)
        {
            crc &= mask1;
            if (crc & mask)
                crc = (crc << 1) ^ poly;
            else
                crc <<= 1;
        }
        tableCRC[i] = reverseOut ? (Reverse(crc & mask1) >> (32 - LengthCRC)) : crc;
    }
}

void DisplayTable(uint32_t* tableCRC, uint16_t LengthCRC)
{
  int index = 0;

  for (int i = 0; i < 32; ++i)
  {
    for (int j = 0; j < 8; ++j)
    {
      std::cout << "0x" << std::uppercase << std::hex << std::setfill('0') << std::setw(LengthCRC/4) << tableCRC[index++] << ", ";
    }

    std::cout << "\n";
  }
}

int main()
{
    const uint16_t LengthCRC = 24;
    const uint32_t polynomial = 0x00065b; // 0x4C11DB7, 0x800063, 0x00065b, 0x1021
    const int32_t N = 256;
    bool reverseIn = true;
    bool reverseOut = true;

    uint32_t tableCRC[N];

    CrcTable(tableCRC, LengthCRC, polynomial, reverseIn, reverseOut);

    DisplayTable(tableCRC, LengthCRC);

    return 0;
}