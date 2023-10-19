/*
 * Copyright (c) 2023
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

#ifndef BLE_LINK_LAYER_TRAILER_H
#define BLE_LINK_LAYER_TRAILER_H

// Includes
#include "ns3/ble-access-address.h"
#include "ns3/trailer.h"
#include "ns3/packet.h"

#include <string>

namespace ns3
{

/**
 * The CRCInit for Advertising Physical Channel PDUs
 */
static const uint32_t BLE_LL_ADV_PDU_CRC_INIT = 0x555555;

/**
 * \ingroup ble
 *
 * \brief Implements the LL Physical Channel CRC24 trailer
 *
 */
class BleLinkLayerTrailer : public Trailer
{
  public:
    BleLinkLayerTrailer();
    ~BleLinkLayerTrailer() override;

    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    void Print(std::ostream& os) const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator end) const override;
    uint32_t Deserialize(Buffer::Iterator end) override;

    /**
     * Calculate 24-bit CRC value for the packet
     *
     * \param p the packet to add CRC trailer
     */
    void SetCrc24(Ptr<const Packet> p);
    /**
     * Set initial CRC value for CRC calculation.
     *
     * \param initVal 24-bit integer
     */
    void SetCrcInit(uint32_t initVal);

    /**
     * Check CRC of received packet with the trailer of the packet.
     *
     * \param p the payload of the packet with CRC trailer
     * \return successfully check or not
     */
    bool CheckCrc24(Ptr<const Packet> p);
    /**
     * Return the CRC trailer of the packet
     *
     * \return the generated CRC trailer
     */
    uint32_t GetCrc24() const;

  private:
    /**
     * Calculate the 24-bit CRC value.
     * Generator Polynomial = x^24 + x^10 + x^9 + x^6 + x^4 + x^3 + x^1 + 1
     * Initial value = m_crcInitVal
     * 
     * \param data the buffer of payload
     * \param length the length of the payload in byte
     * \return the calculated 24-bit CRC
     */
    uint32_t CRC24Calculate(uint8_t* data, int length);

    uint32_t m_crcInitVal; //!< Initial value of CRC
    uint32_t m_crcVal;     //!< Value of generated CRC
};

} // namespace ns3

#endif /* BLE_LINK_LAYER_TRAILER_H */
