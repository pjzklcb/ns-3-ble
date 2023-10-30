/*
 * Copyright (c) 2009 CTTC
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
 * Foundation, Include., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Authors: Nicola Baldo <nbaldo@cttc.es>
 *          Sébastien Deronne <sebastien.deronne@gmail.com>
 */

#ifndef NORDIC_BLE_HEADER_H
#define NORDIC_BLE_HEADER_H

#include <ns3/header.h>
#include <ns3/nstime.h>

namespace ns3
{

/**
 * \brief Implementation of pseudo-header of Nordic nRF Sniffer for BLE packet
 */
class NordicBleHeader : public Header
{
  public:
    NordicBleHeader();

    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;

    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    /**
     * Set the length of the payload.
     *
     * \param length the length of the payload
     */
    void SetPayloadLength(uint16_t length);
    /**
     * Set the number of messages sent from the Sniffer to the host or reverse.
     * 
     * \param count the index of the current packet
     */
    void SetPacketCounter(uint16_t count);

    /**
     * \brief Packet Type field
     */
    enum PacketType
    {
        REQ_FOLLOW = 0x00,
        //!< from host to Sniffer to only send packets received from a specific address;
        EVENT_FOLLOW = 0x01,
        //!< from Sniffer to host to indicate that it has entered the FOLLOW state;
        EVENT_CONNECT = 0x05,
        //!< from Sniffer to host to indicate that someone has connected to the unit we are
        //!< following;
        EVENT_PACKET = 0x06,
        //!< from Sniffer to host, containing a BLE packet captured by the Sniffer;
        REQ_SCAN_CONT = 0x07,
        //!< from host to Sniffer, telling it to scan continuously and hand over the packets ASAP;
        EVENT_DISCONNECT = 0x09,
        //!< from Sniffer to host, telling it that the connected address we were following has
        //!< received a disconnect packet;
        SET_TEMPORARY_KEY = 0x0C,
        //!< specifying a temporary key to use on encryption (for OOB and passkey);
        PING_REQ = 0x0D,
        PING_RESP = 0x0E,
        SWITCH_BAUD_RATE_REQ = 0x13,
        SWITCH_BAUD_RATE_RESP = 0x14,
        SET_ADV_CHANNEL_HOP_SEQ = 0X17,
        //!< from host to Sniffer, telling it which order to cycle through the channels when
        //!< following an advertiser;
        GO_IDLE = 0xFE
        //!< from the host to the Sniffer, telling it to stop sending UART traffic and listen for
        //!< new commands.
    };

    /**
     * Set the packet type.
     *
     * \param type the type of the packet
     */
    void SetPacketType(PacketType type);

    /**
     * \brief Flags field
     *
     * .... ...1 = CRC: Ok
     * .... ..0. = Reserved: 0
     * .... .0.. = Reserved: 0
     * .... 0... = Address Resolved: No
     * .000 .... = PHY: LE 1M (0)
     * 0... .... = Reserved: 0
     *
     * .... ...1 = CRC: Ok
     * .... ..1. = Direction: Master -> Slave
     * .... .1.. = Encrypted: Yes
     * .... 1... = MIC: Ok
     * .000 .... = PHY: LE 1M (0)
     * 0... .... = Reserved: 0
     */
    enum Flags
    {
        CRC_OK = 0x01,                     //!< checksum is OK;
        MASTER_TO_SLAVE = 0x02,            //!< direction is Master -> Slave;
        ENCRYPTED = 0x04,                  //!< packet is encrypted;
        ADDRESS_RESOLVED_OR_MIC_OK = 0x08, //!< address is resolved / MIC is OK
        LE_2M_PHY = 0x10,                  //!< LE 2M PHY
        LE_CODED_S2_PHY = 0x20,            //!< LE CODED S2 PHY
    };

    /**
     * Set the flags the packet.
     *
     * \param flags the flags the packet
     */
    void SetFlags(uint8_t flags);
    /**
     * Set the channel index of the packet.
     *
     * \param channelIndex the used channel index
     */
    void SetChannel(uint8_t channelIndex);
    /**
     * Set the absolute value of RSSI of the packet, in dBm; the actual RSSI is the negative of that
     * value.
     *
     * \param rssi absolute value of RSSI
     */
    void SetRSSI(uint8_t rssi);
    /**
     * Set the counter of the event.
     * 
     * \param count the index of the current event
     */
    void SetEventCounter(uint16_t count);
    /**
     * Set the time from the end of the previous received packet to the beginning of this packet in
     * microseconds.
     *
     * \param time the delta time
     */
    void SetDeltaTime(Time time);

  private:
    /// Header
    uint8_t m_boardId;          //!< Sniffer device the message is to or from
    uint16_t m_lengthOfPayload; //!< Length of the payload
    uint8_t m_protocolVersion;  //!< Version of this protocol
    uint16_t m_packetCounter; //!< A count of messages sent from the Sniffer to the host or reverse
    PacketType m_packetType;  //!< Indicates the type of the packet

    /// Payload header
    uint8_t m_lengthOfPayloadHeader; //!< Length of payload header
    uint8_t m_flags;                 //!< Indication of crc check, master to slave or encrypted
    uint8_t m_channel;               //!< BLE channel index
    uint8_t m_rssi;                  //!< Absolute value of RSSI of the packet, in dBm
    uint16_t
        m_eventCounter; //!< Counter of packets within the connection in little-endian byte order
    Time m_deltaTime;   //!< Time from the end of the previous received packet to the beginning of
                        //!< this packet in us
};

} // namespace ns3

#endif /*  NORDIC_BLE_HEADER_H */
