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

#ifndef BLE_AIR_INTERFACE_PACKET_H
#define BLE_AIR_INTERFACE_PACKET_H

#include "ble-link-layer-trailer.h"
#include "ble-link-layer-header.h"

#include "ns3/ble-access-address.h"

namespace ns3
{

class BlePhyChannelPdu;

enum BlePhyType
{
    LE_1M_PHY,
    LE_2M_PHY,
    LE_CODED_S2_PHY,
    LE_CODED_S8_PHY
};

enum BlePreamble
{
    PREAMBLE_LE_1M_0,
    PREAMBLE_LE_1M_1,
    PREAMBLE_LE_2M_0,
    PREAMBLE_LE_2M_1,
    PREAMBLE_LE_CODED
};

/**
 * \ingroup ble
 *
 * BleAirInterfacePacket stores a preamble, an Access Address, Physical Channel PDU and CRC.
 *
 * TODO:
 * - Only LE 1M PHY is supported.
 */
class BleAirInterfacePacket : public SimpleRefCount<BleAirInterfacePacket>
{
  public:
    /**
     * Create a BLE air interface packet storing a physical channel PDU.
     *
     * \param pdu the physical channel PDU
     * \param accessAddress the Access Address
     * \param phy the BLE PHY
     */
    BleAirInterfacePacket(Ptr<const BlePhyChannelPdu> pdu,
                          const BleLLPacketHeader& pHeader,
                          const BlePhyType& phy);
    /**
     * Destructor for WifiPpdu.
     */
    virtual ~BleAirInterfacePacket();

    /**
     * Get the Access Address of the packet.
     *
     * \return the Access Address of the packet.
     */
    BleAccessAddress GetBleAccessAddress() const;

    /**
     * Get the payload of the packet.
     *
     * \return the BLE Physical Channel PDU
     */
    Ptr<const BlePhyChannelPdu> GetBlePhyChannelPdu() const;

    /**
     * Get the preamble of the packet.
     * \return the preamble of the packet
     */
    BlePreamble GetPreamble() const;

    /**
     * \brief Get the trailer stored in this item
     * \return the trailer stored in this item.
     */
    const BleLinkLayerTrailer& GetTrailer() const;

    /**
     * \brief Get the trailer stored in this item
     * \return the trailer stored in this item.
     */
    BleLinkLayerTrailer& GetTrailer();

    /**
     * \brief Return the size of the packet stored by this item, including trailer
     *        size
     *
     * \return the size of the PDU stored by this item in bytes.
     */
    uint32_t GetSize() const;

    /**
     * \brief Return the size in bytes of the packet or Advertising header or Data
     *        header stored by this item.
     *
     * \return the size in bytes of the packet or Advertising header or Data header
     *         stored by this item
     */
    uint32_t GetPacketSize() const;

    /**
     * \brief Get the packet except the preamble part.
     *
     * \return the packet without preamble corresponding to this item.
     */
    Ptr<Packet> GetProtocolDataUnit() const;

    /**
     * \brief Print the packet contents.
     * \param os output stream in which the data should be printed.
     */
    void Print(std::ostream& os) const;
    /**
     * \brief Copy this instance.
     * \return a Ptr to a copy of this instance.
     */
    virtual Ptr<BleAirInterfacePacket> Copy() const;

    /**
     * Return the BLE PHY type
     * \return the BLE PHY type
     */
    BlePhyType GetBlePhyType() const;

  private:
    /**
     * \brief Print the payload of the packet.
     * \return information on the payload part of the packet
     */
    virtual std::string PrintPayload() const;

    BlePreamble m_preamble;            //!< the packet preamble
    BleLLPacketHeader m_pHeader;       //!< the Access Address of the packet
    Ptr<const BlePhyChannelPdu> m_pdu; //!< the physical channel PDU contained in this packet
    BlePhyType m_phy;                  //!< the BLE PHY type
    BleLinkLayerTrailer m_crc;         //!< the 24-bit CRC trailer
};

/**
 * \brief Stream insertion operator.
 *
 * \param os the stream
 * \param pdu the const pointer to the BLE air interface packet
 * \returns a reference to the stream
 */
std::ostream& operator<<(std::ostream& os, const Ptr<const BleAirInterfacePacket>& pdu);

} // namespace ns3

#endif /* BLE_AIR_INTERFACE_PACKET_H */
