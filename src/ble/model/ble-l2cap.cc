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

#include "ble-l2cap.h"

#include "adv-header.h"
#include "ble-link-controller.h"
#include "ble-net-device.h"

#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/string.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleL2cap");

NS_OBJECT_ENSURE_REGISTERED(BleL2cap);

TypeId
BleL2cap::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleL2cap").SetParent<Object>().SetGroupName("Ble").AddConstructor<BleL2cap>();
    return tid;
}

BleL2cap::BleL2cap()
{
    NS_LOG_FUNCTION(this);
}

BleL2cap::~BleL2cap()
{
    NS_LOG_FUNCTION(this);
}

void
BleL2cap::DoDispose()
{
    NS_LOG_FUNCTION_NOARGS();
    m_netDevice = nullptr;
    m_bbManager = nullptr;
}

/**********************
 * GETTERS AND SETTER *
 **********************/

void
BleL2cap::SetNetDevice(Ptr<BleNetDevice> netDevice)
{
    NS_LOG_FUNCTION(this);
    m_netDevice = netDevice;
}

Ptr<BleNetDevice>
BleL2cap::GetNetDevice() const
{
    return m_netDevice;
}

void
BleL2cap::SetBBManager(Ptr<BleBBManager> bbManager)
{
    NS_LOG_FUNCTION(this);
    m_bbManager = bbManager;
}

Ptr<BleBBManager>
BleL2cap::GetBBManager() const
{
    return m_bbManager;
}

void
BleL2cap::SetAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    m_bbManager->SetAddress(address);
}

Mac48Address
BleL2cap::GetAddress() const
{
    return m_bbManager->GetAddress();
}

BlePhy::State
BleL2cap::GetPhyState() const
{
    return GetPhy()->GetState();
}

Ptr<BlePhy>
BleL2cap::GetPhy() const
{
    return m_netDevice->GetPhy();
}

Ptr<DropTailQueue<BleQueueDiscItem>>
BleL2cap::GetQueue() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetQueue();
}

Ptr<BleLinkController>
BleL2cap::GetLinkController() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetLinkController();
}

/******************************
 * END OF GETTERS AND SETTERS *
 ******************************/

void
BleL2cap::SetForwardUpCallback(ForwardUpCallback upCallback)
{
    NS_LOG_FUNCTION(this);
    m_forwardUp = upCallback;
}

void
BleL2cap::ForwardUp(Ptr<const Packet> packet, Mac48Address from, Mac48Address to)
{
    NS_LOG_FUNCTION(this << packet << from << to);
    m_forwardUp(packet, from, to);
}

void
BleL2cap::SendData()
{
    NS_LOG_FUNCTION(this);
    while (!m_netDevice->GetQueue()->IsEmpty())
    {
        NS_LOG_INFO("Queue is not empty");
        Ptr<BleQueueDiscItem> item = m_netDevice->GetQueue()->Dequeue();
        Ptr<Packet> packet = item->GetPacket();
        Mac48Address dest = Mac48Address::ConvertFrom(item->GetAddress());
        
        L2capHeader header;
        header.SetLength(packet->GetSize());
        packet->AddHeader(header);
        m_bbManager->SendPacket(packet, dest);
    } // Queue was not empty
    NS_LOG_INFO("Queue is empty");
}

void
BleL2cap::ReceiveData(Ptr<Packet> packet, Mac48Address from)
{
    NS_LOG_FUNCTION(this);
    Ptr<Packet> copy = packet->Copy();
    L2capHeader header;
    copy->RemoveHeader(header);
    m_forwardUp(copy, from, GetAddress());
}

} // namespace ns3
