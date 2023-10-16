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

#include "ble-queue-disc-item.h"

#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleQueueDiscItem");

BleQueueDiscItem::BleQueueDiscItem(Ptr<Packet> p, const Address& addr)
    : QueueDiscItem(p, addr, 0)
{
}

BleQueueDiscItem::BleQueueDiscItem(Ptr<Packet> p, const Address& addr, uint16_t protocol)
    : QueueDiscItem(p, addr, protocol)
{
}

BleQueueDiscItem::~BleQueueDiscItem()
{
    NS_LOG_FUNCTION(this);
}

uint32_t
BleQueueDiscItem::GetSize() const
{
    NS_LOG_FUNCTION(this);
    Ptr<Packet> p = GetPacket();
    NS_ASSERT(p);
    return p->GetSize() + GetAddress().GetLength();
}

void
BleQueueDiscItem::AddHeader()
{
    NS_FATAL_ERROR("The header is not present in this phase!");
}

void
BleQueueDiscItem::Print(std::ostream& os) const
{
    os << GetPacket() << " "
       << "Dst addr " << GetAddress() << " "
       << "proto " << (uint16_t)GetProtocol() << " "
       << "txq " << (uint8_t)GetTxQueueIndex();
}

bool
BleQueueDiscItem::Mark()
{
    NS_LOG_FUNCTION(this);
    return false;
}

} // namespace ns3
