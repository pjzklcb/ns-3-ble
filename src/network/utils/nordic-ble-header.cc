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

#include "nordic-ble-header.h"

#include "ns3/log.h"

#include <cmath>
#include <iomanip>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("NordicBleHeader");

NS_OBJECT_ENSURE_REGISTERED(NordicBleHeader);

uint16_t NordicBleHeader::m_eventCounter = 0;
uint16_t NordicBleHeader::m_packetCounter = 0;

NordicBleHeader::NordicBleHeader()
    : m_boardId(3),
      m_lengthOfPayload(10),
      m_protocolVersion(2),
      m_packetType(EVENT_PACKET),
      m_lengthOfPayloadHeader(10),
      m_flags(0),
      m_channel(0),
      m_rssi(0),
      m_deltaTime(MicroSeconds(0))
{
    NS_LOG_FUNCTION(this);
}

TypeId
NordicBleHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::NordicBleHeader")
                            .SetParent<Header>()
                            .SetGroupName("Ble")
                            .AddConstructor<NordicBleHeader>();
    return tid;
}

TypeId
NordicBleHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

uint32_t
NordicBleHeader::GetSerializedSize() const
{
    NS_LOG_FUNCTION(this);
    return 1 + 6 + m_lengthOfPayloadHeader;
}

void
NordicBleHeader::Serialize(Buffer::Iterator start) const
{
    NS_LOG_FUNCTION(this << &start);

    start.WriteU8(m_boardId);
    start.WriteHtolsbU16(m_lengthOfPayload);
    start.WriteU8(m_protocolVersion);
    start.WriteHtolsbU16(m_packetCounter);
    start.WriteU8(m_packetType);

    start.WriteU8(m_lengthOfPayloadHeader);
    start.WriteU8(m_flags);
    start.WriteU8(m_channel);
    start.WriteU8(m_rssi);
    start.WriteHtolsbU16(m_eventCounter);
    start.WriteHtolsbU32(uint32_t(m_deltaTime.GetMicroSeconds()));
}

uint32_t
NordicBleHeader::Deserialize(Buffer::Iterator start)
{
    NS_LOG_FUNCTION(this << &start);

    Buffer::Iterator i = start;
    m_boardId = i.ReadU8();
    m_lengthOfPayload = i.ReadLsbtohU16();
    m_protocolVersion = i.ReadU8();
    m_packetCounter = i.ReadLsbtohU16();
    switch (i.ReadU8())
    {
    case 0x00:
        m_packetType = REQ_FOLLOW;
        break;
    case 0x01:
        m_packetType = EVENT_FOLLOW;
        break;
    case 0x05:
        m_packetType = EVENT_CONNECT;
        break;
    case 0x06:
        m_packetType = EVENT_PACKET;
        break;
    case 0x07:
        m_packetType = REQ_SCAN_CONT;
        break;
    case 0x09:
        m_packetType = EVENT_DISCONNECT;
        break;
    case 0x0C:
        m_packetType = SET_TEMPORARY_KEY;
        break;
    case 0x0D:
        m_packetType = PING_REQ;
        break;
    case 0x0E:
        m_packetType = PING_RESP;
        break;
    case 0x13:
        m_packetType = SWITCH_BAUD_RATE_REQ;
        break;
    case 0x14:
        m_packetType = SWITCH_BAUD_RATE_RESP;
        break;
    case 0x17:
        m_packetType = SET_ADV_CHANNEL_HOP_SEQ;
        break;
    case 0xFE:
        m_packetType = GO_IDLE;
        break;
    default:
        NS_ASSERT("Unrecognized Nordic BLE packet type!");
        break;
    }

    m_lengthOfPayloadHeader = i.ReadU8();
    m_flags = i.ReadU8();
    m_channel = i.ReadU8();
    m_rssi = i.ReadU8();
    m_eventCounter = i.ReadLsbtohU16();
    m_deltaTime = MicroSeconds(i.ReadLsbtohU32());

    return i.GetDistanceFrom(start);
}

void
NordicBleHeader::Print(std::ostream& os) const
{
    NS_LOG_FUNCTION(this << &os);
    os << "Board ID=" << m_boardId;
}

void 
NordicBleHeader::SetPayloadLength(uint16_t length)
{
    m_lengthOfPayload = length;
}

void 
NordicBleHeader::IncrementPacketCounter()
{
    m_packetCounter = (m_packetCounter + 1) % 65536;
}

void 
NordicBleHeader::SetPacketType(PacketType type)
{
    m_packetType = type;
}

void 
NordicBleHeader::SetFlags(uint8_t flags)
{
    m_flags = flags;
}

void
NordicBleHeader::SetChannel(uint8_t channelIndex)
{
    m_channel = channelIndex;
}

void 
NordicBleHeader::SetRSSI(uint8_t rssi)
{
    m_rssi = rssi;
}

void 
NordicBleHeader::IncrementEventCounter()
{
    if (m_packetType == EVENT_CONNECT)
    {
        m_eventCounter = (m_eventCounter + 1) % 65536;
    }
}

void 
NordicBleHeader::SetDeltaTime(Time time)
{
    m_deltaTime = time;
}

} // namespace ns3
