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

#include "ble-air-interface-packet.h"

#include "ble-phy-channel-pdu.h"

#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleAirInterfacePacket");

BleAirInterfacePacket::BleAirInterfacePacket(Ptr<const BlePhyChannelPdu> pdu,
                                             const BleAccessAddress& accessAddress,
                                             const BlePhy& phy)
    : m_pdu(pdu),
      m_accessAddress(accessAddress),
      m_phy(phy)
{
    NS_LOG_FUNCTION(this << *pdu << accessAddress << phy);
}

BleAirInterfacePacket::~BleAirInterfacePacket()
{
    if (m_pdu)
    {
        m_pdu = nullptr;
    }
}

BleAccessAddress
BleAirInterfacePacket::GetAccessAddress() const
{
    return m_accessAddress;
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

BlePhy
BleAirInterfacePacket::GetBlePhy() const
{
    return m_phy;
}

void
BleAirInterfacePacket::Print(std::ostream& os) const
{
    os << "[ preamble=" << m_preamble << ", Access Address=" << m_accessAddress << ", phy=" << m_phy
       << ", " << PrintPayload() << "]";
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
