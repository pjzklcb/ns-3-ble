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

#include "ble-phy-channel-pdu.h"

#include "ns3/log.h"
#include "ns3/packet.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BlePhyChannelPdu");

BlePhyChannelPdu::BlePhyChannelPdu(Ptr<const Packet> p, const BleLinkLayerHeader& header)
    : m_header(header)
{
    m_packet = p;
}

BlePhyChannelPdu::~BlePhyChannelPdu()
{
    if (m_packet)
    {
        m_packet = nullptr;
    }
}

Ptr<const Packet>
BlePhyChannelPdu::GetPacket() const
{
    return m_packet;
}

const BleLinkLayerHeader&
BlePhyChannelPdu::GetHeader() const
{
    return m_header;
}

BleLinkLayerHeader&
BlePhyChannelPdu::GetHeader()
{
    return m_header;
}

uint32_t
BlePhyChannelPdu::GetPacketSize() const
{
    return GetPacket()->GetSize();
}

uint32_t
BlePhyChannelPdu::GetSize() const
{
    return GetPacketSize() + m_header.GetSerializedSize();
}

Ptr<Packet>
BlePhyChannelPdu::GetProtocolDataUnit() const
{
    Ptr<Packet> pdu = GetPacket()->Copy();
    pdu->AddHeader(m_header);
    return pdu;
}

void
BlePhyChannelPdu::AssignSeqNo(bool seqNo)
{
    NS_LOG_FUNCTION(this << seqNo);
    m_header.SetSN(seqNo);
}

void
BlePhyChannelPdu::Print(std::ostream& os) const
{
    os << m_header << ", payloadSize=" << GetPacketSize() << ", packet=" << GetPacket();
}

Ptr<BlePhyChannelPdu>
BlePhyChannelPdu::Copy() const
{
    return Ptr<BlePhyChannelPdu>(new BlePhyChannelPdu(*this), false);
}

std::ostream&
operator<<(std::ostream& os, const BlePhyChannelPdu& item)
{
    item.Print(os);
    return os;
}

} // namespace ns3
