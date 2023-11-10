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

#include "ble-net-device.h"

#include "ble-bb-manager.h"
#include "ble-gap.h"
#include "ble-l2cap.h"
#include "ble-link-controller.h"
#include "ble-link-manager.h"

#include "ns3/ble-phy.h"
#include "ns3/ble-queue-disc-item.h"
#include "ns3/boolean.h"
#include "ns3/channel.h"
#include "ns3/drop-tail-queue.h"
#include "ns3/enum.h"
#include "ns3/llc-snap-header.h"
#include "ns3/log.h"
#include "ns3/pointer.h"
#include "ns3/queue.h"
#include "ns3/random-variable-stream.h"
#include "ns3/simulator.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/uinteger.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleNetDevice");

NS_OBJECT_ENSURE_REGISTERED(BleNetDevice);

TypeId
BleNetDevice::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleNetDevice")
            .SetParent<NetDevice>()
            .SetGroupName("Ble")
            .AddConstructor<BleNetDevice>()
            .AddAttribute("Mtu",
                          "The Maximum Transmission Unit",
                          UintegerValue(255),
                          MakeUintegerAccessor(&BleNetDevice::SetMtu, &BleNetDevice::GetMtu),
                          MakeUintegerChecker<uint16_t>(1, 65535))
            .AddAttribute("Phy",
                          "The PHY layer attached to this device.",
                          PointerValue(),
                          MakePointerAccessor(&BleNetDevice::GetPhy, &BleNetDevice::SetPhy),
                          MakePointerChecker<BlePhy>())
            .AddAttribute("LinkController",
                          "The link controller attached to this device.",
                          PointerValue(),
                          MakePointerAccessor(&BleNetDevice::GetLinkController,
                                              &BleNetDevice::SetLinkController),
                          MakePointerChecker<BleLinkController>())
            .AddTraceSource("MacTx",
                            "Trace source indicating a packet has arrived "
                            "for transmission by this device",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llTxTrace),
                            "ns3::Packet::TracedCallback")
            .AddTraceSource("MacTxDrop",
                            "Trace source indicating a packet has been dropped "
                            "by the device before transmission",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llTxDropTrace),
                            "ns3::Packet::TracedCallback")
            .AddTraceSource("MacPromiscRx",
                            "A packet has been received by this device, has been "
                            "passed up from the physical layer "
                            "and is being forwarded up the local protocol stack.  "
                            "This is a promiscuous trace,",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llPromiscRxTrace),
                            "ns3::Packet::TracedCallback")
            .AddTraceSource("MonitorSnifferRx",
                            "Trace source simulating a BLE device in monitor mode "
                            "sniffing all received frames",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llMonitorSniffRxTrace),
                            "ns3::BlePhy::MonitorSnifferRxTracedCallback")
            .AddTraceSource("MacRx",
                            "A packet has been received by this device, "
                            "has been passed up from the physical layer "
                            "and is being forwarded up the local protocol stack.  "
                            "This is a non-promiscuous trace,",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llRxTrace),
                            "ns3::Packet::TracedCallback")
            .AddTraceSource(
                "MacRxError",
                "A packet has been received by this device, "
                "has been passed up from the physical layer "
                "and is being forwarded up the local protocol stack, But BER was too high  "
                "This is a non-promiscuous trace,",
                MakeTraceSourceAccessor(&BleNetDevice::m_llRxErrorTrace),
                "ns3::Packet::TracedCallback")
            .AddTraceSource("TXWindowSkipped",
                            "Two Link managers wanted to use the PHY at the same time, "
                            "so one of them needed to skip a TX window, ",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llTxWindowSkipped),
                            "ns3::BleNetDevice::TracedCallback");
    return tid;
}

BleNetDevice::BleNetDevice()
    : m_configComplete(false)
{
    NS_LOG_FUNCTION(this);
}

BleNetDevice::~BleNetDevice()
{
    NS_LOG_FUNCTION(this);
}

void
BleNetDevice::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_queue = nullptr;
    m_node = nullptr;
    if (m_gap)
    {
        m_gap->Dispose();
        m_gap = nullptr;
    }
    if (m_l2cap)
    {
        m_l2cap->Dispose();
        m_l2cap = nullptr;
    }
    if (m_bbManager)
    {
        m_bbManager->Dispose();
        m_bbManager = nullptr;
    }
    if (m_linkController)
    {
        m_linkController->Dispose();
        m_linkController = nullptr;
    }
    if (m_phy)
    {
        m_phy->Dispose();
        m_phy = nullptr;
    }

    NetDevice::DoDispose();
}

void
BleNetDevice::DoInitialize()
{
    NS_LOG_FUNCTION_NOARGS();

    if (m_phy)
    {
        m_phy->Initialize();
    }
    if (m_bbManager)
    {
        m_bbManager->Initialize();
    }
    if (m_linkController)
    {
        m_linkController->Initialize();
    }
    if (m_gap)
    {
        m_gap->Initialize();
    }
    if (m_l2cap)
    {
        m_l2cap->Initialize();
    }
    NetDevice::DoInitialize();
}

void
BleNetDevice::CompleteConfig()
{
    if (!m_phy || !m_gap || !m_l2cap || !m_bbManager || !m_linkController || !m_node ||
        m_configComplete)
    {
        return;
    }
    m_phy->SetDevice(this);
    m_linkController->SetNetDevice(this);
    m_linkController->SetPhy(m_phy);
    m_bbManager->SetNetDevice(this);
    m_bbManager->SetGap(m_gap);
    m_bbManager->SetL2cap(m_l2cap);
    m_gap->SetNetDevice(this);
    m_gap->SetBBManager(m_bbManager);
    m_l2cap->SetNetDevice(this);
    m_l2cap->SetBBManager(m_bbManager);
    m_l2cap->SetForwardUpCallback(MakeCallback(&BleNetDevice::ForwardUp, this));

    Ptr<DropTailQueue<BleQueueDiscItem>> packetQueue = Create<DropTailQueue<BleQueueDiscItem>>();
    packetQueue->SetMaxSize(QueueSize(QUEUE_SIZE_PACKETS));
    SetQueue(packetQueue);

    m_configComplete = true;
}

void
BleNetDevice::SetQueue(Ptr<DropTailQueue<BleQueueDiscItem>> q)
{
    NS_LOG_FUNCTION(this << q);
    m_queue = q;
}

void
BleNetDevice::SetPhy(Ptr<BlePhy> phy)
{
    NS_LOG_FUNCTION(this << phy);
    m_phy = phy;
    CompleteConfig();
}

void
BleNetDevice::SetGap(Ptr<BleGap> gap)
{
    NS_LOG_FUNCTION(this << gap);
    m_gap = gap;
    CompleteConfig();
}

void 
BleNetDevice::SetL2cap(Ptr<BleL2cap> l2cap)
{
    NS_LOG_FUNCTION(this << l2cap);
    m_l2cap = l2cap;
    CompleteConfig();
}

void
BleNetDevice::SetBBManager(Ptr<BleBBManager> bbManager)
{
    m_bbManager = bbManager;
    CompleteConfig();
}

void
BleNetDevice::SetLinkController(Ptr<BleLinkController> linkController)
{
    m_linkController = linkController;
    CompleteConfig();
}

Ptr<DropTailQueue<BleQueueDiscItem>>
BleNetDevice::GetQueue() const
{
    NS_LOG_FUNCTION_NOARGS();
    return m_queue;
}

Ptr<BlePhy>
BleNetDevice::GetPhy() const
{
    return m_phy;
}

Ptr<BleGap>
BleNetDevice::GetGap() const
{
    return m_gap;
}

Ptr<BleL2cap>
BleNetDevice::GetL2cap() const
{
    return m_l2cap;
}

Ptr<BleBBManager>
BleNetDevice::GetBBManager() const
{
    return m_bbManager;
}

Ptr<BleLinkController>
BleNetDevice::GetLinkController() const
{
    return m_linkController;
}

void
BleNetDevice::SetIfIndex(const uint32_t index)
{
    NS_LOG_FUNCTION(index);
    m_ifIndex = index;
}

uint32_t
BleNetDevice::GetIfIndex() const
{
    NS_LOG_FUNCTION(this);
    return m_ifIndex;
}

//  the maximum transmission unit (MTU) is the size of the largest
//  protocol data unit (PDU) that can be communicated in a single,
//  network layer, transaction.
bool
BleNetDevice::SetMtu(uint16_t mtu)
{
    NS_LOG_FUNCTION(mtu);
    m_mtu = mtu;
    return true;
}

uint16_t
BleNetDevice::GetMtu() const
{
    NS_LOG_FUNCTION(this);
    return m_mtu;
}

void
BleNetDevice::SetAddress(Address address)
{
    NS_LOG_FUNCTION(this << address);
    m_bbManager->SetAddress(Mac48Address::ConvertFrom(address));
}

Address
BleNetDevice::GetAddress() const
{
    NS_LOG_FUNCTION(this);
    return m_bbManager->GetAddress().ConvertTo();
}

bool
BleNetDevice::IsBroadcast() const
{
    NS_LOG_FUNCTION(this);
    return true;
}

Address
BleNetDevice::GetBroadcast() const
{
    NS_LOG_FUNCTION(this);
    return BleAccessAddress::GetBroadcast().ConvertTo();
}

bool
BleNetDevice::IsMulticast() const
{
    NS_LOG_FUNCTION(this);
    return false;
}

Address
BleNetDevice::GetMulticast(Ipv4Address addr) const
{
    NS_ASSERT("BLE does not support multicast!");
    return GetBroadcast();
}

Address
BleNetDevice::GetMulticast(Ipv6Address addr) const
{
    NS_ASSERT("BLE does not support multicast!");
    return GetBroadcast();
}

bool
BleNetDevice::IsPointToPoint() const
{
    return false;
}

bool
BleNetDevice::IsBridge() const
{
    return false;
}

Ptr<Node>
BleNetDevice::GetNode() const
{
    return m_node;
}

void
BleNetDevice::SetNode(Ptr<Node> node)
{
    m_node = node;
    CompleteConfig();
}

Ptr<Channel>
BleNetDevice::GetChannel() const
{
    NS_LOG_FUNCTION(this);
    return m_phy->GetChannel();
}

bool
BleNetDevice::NeedsArp() const
{ // Returns true if Address Resolution Protocol is needed, false otherwise.
    return false;
}

bool
BleNetDevice::IsLinkUp() const
{
    NS_LOG_FUNCTION(this);
    return m_linkUp;
}

void
BleNetDevice::AddLinkChangeCallback(Callback<void> cb)
{
    NS_LOG_FUNCTION(this << &cb);
    m_linkChangeCallbacks.ConnectWithoutContext(cb);
}

void
BleNetDevice::SetReceiveCallback(NetDevice::ReceiveCallback cb)
{
    m_forwardUp = cb;
}

void
BleNetDevice::ForwardUp(Ptr<const Packet> packet, Mac48Address from, Mac48Address to)
{
    NS_LOG_FUNCTION(this << packet << from << to);

    m_forwardUp(this, packet, 0, from);
}

void
BleNetDevice::SetPromiscReceiveCallback(NetDevice::PromiscReceiveCallback cb)
{
    NS_LOG_FUNCTION(this << &cb);
    m_promiscRx = cb;
}

bool
BleNetDevice::SupportsSendFrom() const
{
    return true;
}

bool
BleNetDevice::Send(Ptr<Packet> packet, const Address& dest, uint16_t protocolNumber)
{
    NS_LOG_FUNCTION(packet << dest << protocolNumber);
    return SendFrom(packet, GetAddress(), dest, protocolNumber);
}

bool
BleNetDevice::SendFrom(Ptr<Packet> packet,
                       const Address& src,
                       const Address& dest,
                       uint16_t protocolNumber)
{
    NS_LOG_FUNCTION(packet << src << dest << protocolNumber);
    NS_ASSERT(Mac48Address::IsMatchingType(src));

    // If the device is idle, transmission starts immediately. Otherwise,
    // the transmission will be started by NotifyTransmissionEnd
    NS_LOG_LOGIC("Enqueueing new packet of length " << packet->GetSize());
    Simulator::ScheduleNow(&BleL2cap::SendData, GetL2cap(), packet);

    Ptr<BleQueueDiscItem> item = Create<BleQueueDiscItem>(packet, dest);
    NS_LOG_INFO("Max size of queue = " << m_queue->GetMaxSize());
    NS_LOG_INFO("Current size of queue = " << m_queue->GetCurrentSize());
    NS_LOG_INFO("Size of packet item = " << item->GetSize());

    bool sendOk = true;
    if (!m_queue->Enqueue(item))
    {
        NS_LOG_LOGIC("Enqueueing new packet failed");
        m_llTxDropTrace(packet);
        sendOk = false;
    }
    else
    {
        m_llTxTrace(packet);
    }
    return sendOk;
}

void
BleNetDevice::NotifyTransmissionEnd(Ptr<const Packet>)
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT(m_queue);
}

void
BleNetDevice::NotifyReceptionStart()
{
    NS_LOG_FUNCTION(this);
}

void
BleNetDevice::NotifyTxWindowSkipped()
{
    NS_LOG_FUNCTION(this);
    m_llTxWindowSkipped(this);
}

void
BleNetDevice::NotifyReceptionEndError(Ptr<Packet> packet)
{
    NS_LOG_FUNCTION(this);
    m_llRxErrorTrace(packet);
}

void
BleNetDevice::NotifyReceptionEndOk(Ptr<Packet> packet)
{
    NS_LOG_FUNCTION(this << packet);

    m_phy->ChangeState(BlePhy::State::IDLE);

    PacketType packetType;
    // if (header.GetDestAddr() == this->GetBroadcast())
    // {
    packetType = PACKET_BROADCAST;
    // }
    // else if (header.GetDestAddr() == this->GetAddress16())
    // {
    //     packetType = PACKET_HOST;
    // }
    // else
    // {
    //     packetType = PACKET_OTHERHOST;
    // }

    NS_LOG_LOGIC("packet type = " << packetType);
    // Ptr<NetDevice> nd_pointer = Ptr<BleNetDevice>(this);
    Ptr<Packet> copy = packet->Copy();
    NS_LOG_LOGIC("packet size = " << copy->GetSize());
    // BleLinkLayerHeader rmheader;
    // copy->RemoveHeader(rmheader);

    // if (packetType == PACKET_BROADCAST)
    // {
    m_llMonitorSniffRxTrace(copy, 37);
    // NS_ASSERT(copy);
    // m_rxCallback(nd_pointer, copy, 0, GetBroadcast());
    // }
    // else if (packetType != PACKET_OTHERHOST)
    // {
    //     NS_LOG_LOGIC("packet : Source --> " << header.GetSrcAddr() << " Dest --> "
    //                                         << header.GetDestAddr() << "(here: " << m_address
    //                                         << ") protocol: " << header.GetProtocol());
    //     NS_ASSERT(packet != 0);
    //     m_llRxTrace(packet);
    //     NS_ASSERT(packet_copy != 0);
    //     m_rxCallback(nd_pointer, packet_copy, protocol, src_addr);
    //     m_promiscRxCallback(nd_pointer, packet_copy, protocol, src_addr, dest_addr, packetType);
    //     Simulator::ScheduleNow(&BleBBManager::TryAgain, this->GetBBManager());
    // }
    // else // Received packet is not for me
    // {
    //     NS_LOG_INFO("Arrived packet was not for me");
    // }
}

} // namespace ns3
