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

#include "l2cap-header.h"

#include "ns3/log.h"

#include <list>
#include <tuple>

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(L2capHeader);

TypeId
L2capHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::L2capHeader")
                            .SetParent<Header>()
                            .SetGroupName("Ble")
                            .AddConstructor<L2capHeader>();
    return tid;
}

TypeId
L2capHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

L2capHeader::L2capHeader()
{
}

L2capHeader::~L2capHeader()
{
}

void
L2capHeader::SetChannelId(uint16_t channelId)
{
    m_channelId = channelId;
}

uint16_t 
L2capHeader::GetChannelId() const
{
    return m_channelId;
}

void
L2capHeader::SetLength(uint16_t length)
{
    m_length = length;
}

uint16_t
L2capHeader::GetLength() const
{
    return m_length;
}

void
L2capHeader::Print(std::ostream& os) const
{
    os << "L2CAP header CID = " << int(m_channelId);
}

uint32_t
L2capHeader::GetSerializedSize() const
{
    return 4;
}

void
L2capHeader::Serialize(Buffer::Iterator start) const
{
    start.WriteHtolsbU16(m_length);
    start.WriteHtolsbU16(m_channelId);
}

uint32_t
L2capHeader::Deserialize(Buffer::Iterator start)
{
    Buffer::Iterator i = start;
    m_length = i.ReadLsbtohU16();
    m_channelId = i.ReadLsbtohU16();

    return i.GetDistanceFrom(start);
}

} // namespace ns3
