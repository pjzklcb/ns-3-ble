/*
 * Copyright (c) 2019 Orange Labs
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

#ifndef BLE_PHY_CHANNEL_PDU_H
#define BLE_PHY_CHANNEL_PDU_H

#include "ble-link-layer-header.h"

#include "ns3/ble-access-address.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"

namespace ns3
{

class BleAirInterfacePacket;

enum BleLLPduType
{
    ADVERTISING,
    DATA,
    ISOCHRONOUS
};

enum BleAdvPhyChannelPduType
{
    ADV_IND,
    ADV_DIRECT_IND,
    ADV_NONCONN_IND,
    SCAN_REQ,
    AUX_SCAN_REQ,
    SCAN_RSP,
    CONNECT_IND,
    AUX_CONNECT_REQ,
    ADV_SCAN_IND,
    ADV_EXT_IND,
    AUX_ADV_IND,
    AUX_SCAN_RSP,
    AUX_SYNC_IND,
    AUX_CHAIN_IND,
    AUX_SYNC_SUBEVENT_IND,
    AUX_SYNC_SUBEVENT_RSP,
    AUX_CONNECT_RSP
};

enum BleDataPhyChannelLLId
{
    // 0b00 is reserved
    LL_DATA_PDU_CONTINUE = 0b01,
    LL_DATA_PDU_START,
    LL_CONTROL_PDU
};

enum BleLLControlOpcode : uint8_t
{
    LL_CONNECTION_UPDATE_IND = 0x00,
    LL_CHANNEL_MAP_IND,
    LL_TERMINATE_IND,
    LL_ENC_REQ,
    LL_ENC_RSP
    // TODO
};

/**
 * \ingroup ble
 *
 * BlePhyChannelPdu stores a header and a payload.
 *
 * TODO:
 * - Isochoronous physical channel PDU needs to be done.
 */
class BlePhyChannelPdu : public SimpleRefCount<BlePhyChannelPdu>
{
  public:
    /**
     * Create a BLE physical channel PDU containing a packet and an LL header.
     *
     * \param p the const packet included in the created item
     * \param header the LL header included in the created item.
     */
    BlePhyChannelPdu(Ptr<const Packet> p, const BleLinkLayerHeader& header);
    /**
     * Destructor for BLE physical channel PDU.
     */
    virtual ~BlePhyChannelPdu();

    /**
     * \brief Get the packet stored in this item
     * \return the packet stored in this item.
     */
    Ptr<const Packet> GetPacket() const;

    /**
     * \brief Get the header stored in this item
     * \return the header stored in this item.
     */
    const BleLinkLayerHeader& GetHeader() const;

    /**
     * \brief Get the header stored in this item
     * \return the header stored in this item.
     */
    BleLinkLayerHeader& GetHeader();

    /**
     * \brief Return the size of the packet stored by this item, including header
     *        size and trailer size
     *
     * \return the size of the packet stored by this item in bytes.
     */
    uint32_t GetSize() const;

    /**
     * \brief Return the size in bytes of the packet or control header or management
     *        header stored by this item.
     *
     * \return the size in bytes of the packet or control header or management header
     *         stored by this item
     */
    uint32_t GetPacketSize() const;
    
    /**
     * \brief Get the MAC protocol data unit (MPDU) corresponding to this item
     *        (i.e. a copy of the packet stored in this item wrapped with MAC
     *        header and trailer)
     * \return the MAC protocol data unit corresponding to this item.
     */
    Ptr<Packet> GetProtocolDataUnit() const;

    /**
     * Set the sequence number of this MPDU (and of the original copy, if this is an alias)
     * to the given value. Also, record that a sequence number has been assigned to this MPDU.
     *
     * \param seqNo the given sequence number
     */
    void AssignSeqNo(uint16_t seqNo);
    /**
     * \return whether a sequence number has been assigned to this MPDU
     */
    bool HasSeqNoAssigned() const;
    /**
     * Record that a sequence number is no (longer) assigned to this MPDU.
     */
    void UnassignSeqNo();

    /**
     * \brief Print the item contents.
     * \param os output stream in which the data should be printed.
     */
    virtual void Print(std::ostream& os) const;

  private:
    BleLinkLayerHeader m_header; //!< BLE LL header associated with the packet
    Ptr<const Packet> packet;    //!< payload contained in this PDU
};

/**
 * \brief Stream insertion operator.
 *
 * \param os the output stream
 * \param item the BlePhyChannelPdu
 * \returns a reference to the stream
 */
std::ostream& operator<<(std::ostream& os, const BlePhyChannelPdu& item);

} // namespace ns3

#endif /* BLE_PHY_CHANNEL_PDU_H */
