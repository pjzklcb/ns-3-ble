/*
 * Copyright (c) 2007 INRIA
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Author: Pan Jinzhe <pjzklcb@gmail.com>
 */
#ifndef BLE_ACCESS_ADDRESS_H
#define BLE_ACCESS_ADDRESS_H

#include "ns3/attribute-helper.h"
#include "ns3/attribute.h"
#include "ns3/random-variable-stream.h"

#include <ostream>
#include <stdint.h>

namespace ns3
{

class Address;

/**
 * \ingroup address
 *
 * This class can contain 32-bit BLE Access Addresses.
 *
 * TODO:
 * - To meet the requirements of BLE Access Address in Sec 2.1.2 of Bluetooth core spec v5.4.
 */
class BleAccessAddress
{
  public:
    BleAccessAddress();
    /**
     * \param str a string representing the new BleAccessAddress
     *
     * The format of the string is "xx:xx:xx:xx"
     */
    BleAccessAddress(const char* str);

    /**
     * Assign a fixed random variable stream number to the random variables
     * used by this model. Return the number of streams (possibly zero) that
     * have been assigned.
     *
     * \param stream first stream index to use
     * \return the number of stream indices assigned by this model
     */
    int64_t AssignStreams(int64_t stream);
    /**
     * \param buffer address in network order
     *
     * Copy the input address to our internal buffer.
     */
    void CopyFrom(const uint8_t buffer[4]);
    /**
     * \param buffer address in network order
     *
     * Copy the internal address to the input buffer.
     */
    void CopyTo(uint8_t buffer[4]) const;

    /**
     * \returns a new Address instance
     *
     * Convert an instance of this class to a polymorphic Address instance.
     */
    operator Address() const;
    /**
     * \param address a polymorphic address
     * \returns a new BleAccessAddress from the polymorphic address
     *
     * This function performs a type check and asserts if the
     * type of the input address is not compatible with an
     * BleAccessAddress.
     */
    static BleAccessAddress ConvertFrom(const Address& address);
    /**
     * \returns a new Address instance
     *
     * Convert an instance of this class to a polymorphic Address instance.
     */
    Address ConvertTo() const;

    /**
     * \param address address to test
     * \returns true if the address matches, false otherwise.
     */
    static bool IsMatchingType(const Address& address);
    /**
     * Allocate a new BleAccessAddress.
     * \returns newly allocated BleAccessAddress
     */
    static BleAccessAddress Allocate();

    /**
     * \returns true if this is a broadcast address, false otherwise.
     */
    bool IsBroadcast() const;

    /**
     * \returns true if LSB bit is 1, false otherwise.
     */
    bool GetLsb() const;

    /**
     * \returns the broadcast address
     */
    static BleAccessAddress GetBroadcast();

    /**
     * TracedCallback signature for BleAccessAddress
     *
     * \param [in] value Current value of the BleAccessAddress
     */
    typedef void (*TracedCallback)(BleAccessAddress value);

  private:
    /**
     * \brief Return the Type of address.
     * \return type of address
     */
    static uint8_t GetType();

    /**
     * \brief Equal to operator.
     *
     * \param a the first operand
     * \param b the first operand
     * \returns true if the operands are equal
     */
    friend bool operator==(const BleAccessAddress& a, const BleAccessAddress& b);

    /**
     * \brief Not equal to operator.
     *
     * \param a the first operand
     * \param b the first operand
     * \returns true if the operands are not equal
     */
    friend bool operator!=(const BleAccessAddress& a, const BleAccessAddress& b);

    /**
     * \brief Less than operator.
     *
     * \param a the first operand
     * \param b the first operand
     * \returns true if the operand a is less than operand b
     */
    friend bool operator<(const BleAccessAddress& a, const BleAccessAddress& b);

    /**
     * \brief Stream insertion operator.
     *
     * \param os the stream
     * \param address the address
     * \returns a reference to the stream
     */
    friend std::ostream& operator<<(std::ostream& os, const BleAccessAddress& address);

    /**
     * \brief Stream extraction operator.
     *
     * \param is the stream
     * \param address the address
     * \returns a reference to the stream
     */
    friend std::istream& operator>>(std::istream& is, BleAccessAddress& address);

    static Ptr<UniformRandomVariable> m_random; //!< Address allocation index
    uint8_t m_address[4];                       //!< address value
};

ATTRIBUTE_HELPER_HEADER(BleAccessAddress);

inline bool
operator==(const BleAccessAddress& a, const BleAccessAddress& b)
{
    return memcmp(a.m_address, b.m_address, 4) == 0;
}

inline bool
operator!=(const BleAccessAddress& a, const BleAccessAddress& b)
{
    return memcmp(a.m_address, b.m_address, 4) != 0;
}

inline bool
operator<(const BleAccessAddress& a, const BleAccessAddress& b)
{
    return memcmp(a.m_address, b.m_address, 4) < 0;
}

std::ostream& operator<<(std::ostream& os, const BleAccessAddress& address);
std::istream& operator>>(std::istream& is, BleAccessAddress& address);

} // namespace ns3

#endif /* BLE_ACCESS_ADDRESS_H */
