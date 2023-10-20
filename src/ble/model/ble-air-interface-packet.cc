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

#include "ble-air-interface-packet.h"

#include "ble-phy-channel-pdu.h"

#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleAirInterfacePacket");

BleAirInterfacePacket::BleAirInterfacePacket(Ptr<const BlePhyChannelPdu> pdu,
                                             const BleLLPacketHeader& pHeader,
                                             const BlePhyType& phy)
    : m_pHeader(pHeader),
      m_phy(phy)
{
    NS_LOG_FUNCTION(this << *pdu << pHeader << phy);

    m_preamble = pHeader.GetAccessAddress().GetLsb() ? PREAMBLE_LE_1M_1 : PREAMBLE_LE_1M_0;
    m_pdu = pdu;
    m_crc.SetCrc24(pdu->GetProtocolDataUnit());
}

BleAirInterfacePacket::~BleAirInterfacePacket()
{
    if (m_pdu)
    {
        m_pdu = nullptr;
    }
}

BleAccessAddress
BleAirInterfacePacket::GetBleAccessAddress() const
{
    return m_pHeader.GetAccessAddress();
}

Ptr<const BlePhyChannelPdu>
BleAirInterfacePacket::GetBlePhyChannelPdu() const
{
    return m_pdu;
}

BlePreamble
BleAirInterfacePacket::GetPreamble() const
{
    return m_preamble;
}

BlePhyType
BleAirInterfacePacket::GetBlePhyType() const
{
    return m_phy;
}

const BleLinkLayerTrailer&
BleAirInterfacePacket::GetTrailer() const
{
    return m_crc;
}

BleLinkLayerTrailer&
BleAirInterfacePacket::GetTrailer()
{
    return m_crc;
}

uint32_t
BleAirInterfacePacket::GetPacketSize() const
{
    return GetBlePhyChannelPdu()->GetSize();
}

Ptr<Packet>
BleAirInterfacePacket::GetProtocolDataUnit() const
{
    Ptr<Packet> pdu = GetBlePhyChannelPdu()->GetProtocolDataUnit()->Copy();
    pdu->AddHeader(m_pHeader);
    pdu->AddTrailer(m_crc);
    return pdu;
}

uint32_t
BleAirInterfacePacket::GetSize() const
{
    return 1 + 4 + GetPacketSize() + m_crc.GetSerializedSize();
}

void
BleAirInterfacePacket::Print(std::ostream& os) const
{
    os << m_pHeader << ", " << PrintPayload() << "]";
}

std::string
BleAirInterfacePacket::PrintPayload() const
{
    std::ostringstream ss;
    ss << "Physical Channel PDU=" << GetBlePhyChannelPdu() << " ";
    return ss.str();
}

Ptr<BleAirInterfacePacket>
BleAirInterfacePacket::Copy() const
{
    return Ptr<BleAirInterfacePacket>(new BleAirInterfacePacket(*this), false);
}

std::ostream&
operator<<(std::ostream& os, const Ptr<const BleAirInterfacePacket>& pdu)
{
    pdu->Print(os);
    return os;
}

} // namespace ns3
