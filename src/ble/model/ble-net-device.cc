/*
 * Copyright (c) 2018 KU Leuven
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
 * Author: Stijn Geysen <stijn.geysen@student.kuleuven.be>
 * Modified by Pan Jinzhe <pjzklcb@gmail.com>
 */

#include "ble-net-device.h"

#include "ble-bb-manager.h"
#include "ble-link-controller.h"
#include "ble-link-layer-header.h"
#include "ble-link-manager.h"

#include "ns3/ble-phy.h"
#include "ns3/ble-queue-disc-item.h"
#include "ns3/boolean.h"
#include "ns3/channel.h"
#include "ns3/drop-tail-queue.h"
#include "ns3/enum.h"
#include "ns3/generic-phy.h"
#include "ns3/llc-snap-header.h"
#include "ns3/log.h"
#include "ns3/pointer.h"
#include "ns3/queue.h"
#include "ns3/simulator.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/uinteger.h"
#include "ns3/random-variable-stream.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleNetDevice");

NS_OBJECT_ENSURE_REGISTERED(BleNetDevice);

TypeId
BleNetDevice::GetTypeId(void)
{
    static TypeId tid =
        TypeId("ns3::BleNetDevice")
            .SetParent<NetDevice>()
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
            // .AddAttribute(
            //     "BBManager",
            //     "The BroadBand manager attached to this device.",
            //     PointerValue(),
            //     MakePointerAccessor(&BleNetDevice::GetBBManager, &BleNetDevice::SetBBManager),
            //     MakePointerChecker<BleBBManager>())
            // .AddAttribute(
            //     "LinkManager",
            //     "The link manager attached to this device.",
            //     PointerValue(),
            //     MakePointerAccessor(&BleNetDevice::GetLinkManager,
            //     &BleNetDevice::SetLinkManager), MakePointerChecker<BleLinkManager>())
            // .AddAttribute("LinkController",
            //               "The link controller attached to this device.",
            //               PointerValue(),
            //               MakePointerAccessor(&BleNetDevice::GetLinkController,
            //                                   &BleNetDevice::SetLinkController),
            //               MakePointerChecker<BleLinkController>())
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
            .AddTraceSource("MacRxBroadcast",
                            "A broadcast packet has been received by this device, "
                            "has been passed up from the physical layer "
                            "and is being forwarded up the local protocol stack.  "
                            "This is a non-promiscuous trace,",
                            MakeTraceSourceAccessor(&BleNetDevice::m_llRxBroadcastTrace),
                            "ns3::Packet::TracedCallback")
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
                            "ns3::BleNetDevice::TracedCallback")

        ;
    return tid;
}

BleNetDevice::BleNetDevice()
{
    NS_LOG_FUNCTION(this);
    
    Ptr<BleNetDevice> nd_pointer = Ptr<BleNetDevice>(this);

    m_bbManager = CreateObject<BleBBManager>();
    m_bbManager->SetNetDevice(nd_pointer);

    Ptr<BlePhy> phy = CreateObject<BlePhy>();
    phy->SetDevice(nd_pointer);
    m_bbManager->SetPhy(phy);
    SetPhy(phy);
    SetLinkController(CreateObject<BleLinkController>());
    GetLinkController()->SetNetDevice(nd_pointer);

    Ptr<DropTailQueue<QueueItem>> packetQueue = Create<DropTailQueue<QueueItem>>();
    packetQueue->SetMaxSize(QueueSize(QUEUE_SIZE_PACKETS));
    SetQueue(packetQueue);

    // NS_LOG_INFO ("BleNetDevice constructor done");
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
    if (m_phy)
    {
        m_phy->Dispose();
        m_phy = nullptr;
    }
    if (m_bbManager)
    {
        m_bbManager->Dispose();
        m_bbManager = nullptr;
    }
    if (m_linkManager)
    {
        m_linkManager->Dispose();
        m_linkManager = nullptr;
    }
    if (m_linkController)
    {
        m_linkController->Dispose();
        m_linkController = nullptr;
    }
    m_rxCallback =
        MakeNullCallback<bool, Ptr<NetDevice>, Ptr<const Packet>, uint16_t, const Address&>();
    m_promiscRxCallback = MakeNullCallback<bool,
                                           Ptr<NetDevice>,
                                           Ptr<const Packet>,
                                           uint16_t,
                                           const Address&,
                                           const Address&,
                                           PacketType>();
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
    if (m_linkManager)
    {
        m_linkManager->Initialize();
    }
    if (m_linkController)
    {
        m_linkController->Initialize();
    }
    NetDevice::DoInitialize();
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
}

void
BleNetDevice::SetBBManager(Ptr<BleBBManager> bbManager)
{
    m_bbManager = bbManager;
}

void
BleNetDevice::SetLinkManager(Ptr<BleLinkManager> linkManager)
{
    m_linkManager = linkManager;
}

void
BleNetDevice::SetLinkController(Ptr<BleLinkController> linkController)
{
    m_linkController = linkController;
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
    NS_LOG_FUNCTION(this);
    return m_phy;
}

Ptr<BleBBManager>
BleNetDevice::GetBBManager() const
{
    return m_bbManager;
}

Ptr<BleLinkManager>
BleNetDevice::GetLinkManager() const
{
    return m_linkManager;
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
    m_address = Mac48Address::ConvertFrom(address);
}

Address
BleNetDevice::GetAddress() const
{
    NS_LOG_FUNCTION(this);
    return m_address;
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
    return BleAccessAddress::GetBroadcast();
}

// Returns tur if this device supports multicast
//  False for BLE
bool
BleNetDevice::IsMulticast() const
{
    NS_LOG_FUNCTION(this);
    // return false;
    //  In this case, multicast equals broadcast

    return true;
}

Address
BleNetDevice::GetMulticast(Ipv4Address addr) const
{
    //  No multicast supported, just return the broadcast address
    return GetBroadcast();
}

Address
BleNetDevice::GetMulticast(Ipv6Address addr) const
{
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
}

Ptr<Channel>
BleNetDevice::GetChannel() const
{
    NS_LOG_FUNCTION(this);
    return m_phy->GetChannel();
}

// Returns true if ARP is needed, false otherwise.
//  For your information: ARP = Address Resolution Protocol
bool
BleNetDevice::NeedsArp() const
{
    return false;
}

bool
BleNetDevice::IsLinkUp() const
{
    NS_LOG_FUNCTION(this);
    return m_linkUp;
}

void
BleNetDevice::AddLinkChangeCallback(Callback<void> callback)
{
    NS_LOG_FUNCTION(&callback);
    m_linkChangeCallbacks.ConnectWithoutContext(callback);
}

void
BleNetDevice::SetReceiveCallback(NetDevice::ReceiveCallback cb)
{
    NS_LOG_FUNCTION(&cb);
    NS_LOG_LOGIC("Receive callback set");
    m_rxCallback = cb;
}

void
BleNetDevice::SetPromiscReceiveCallback(NetDevice::PromiscReceiveCallback cb)
{
    NS_LOG_FUNCTION(&cb);
    NS_LOG_LOGIC("Promisc receive callback set");
    m_promiscRxCallback = cb;
}

void
BleNetDevice::SetGenericPhyTxStartCallback(GenericPhyTxStartCallback c)
{
    NS_LOG_FUNCTION(this);
    GetLinkController()->SetGenericPhyTxStartCallback(c);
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
    return this->SendFrom(packet, m_address, dest, protocolNumber);
}

bool
BleNetDevice::SendFrom(Ptr<Packet> packet,
                       const Address& src,
                       const Address& dest,
                       uint16_t protocolNumber)
{
    NS_LOG_FUNCTION(packet << src << dest << protocolNumber);
    NS_ASSERT(BleAccessAddress::IsMatchingType(src));

    BleAccessAddress accessAddress = BleAccessAddress::ConvertFrom(dest);

    // If the device is idle, transmission starts immediately. Otherwise,
    // the transmission will be started by NotifyTransmissionEnd
    NS_LOG_LOGIC("Enqueueing new packet of length " << packet->GetSize());
    Simulator::ScheduleNow(&BleBBManager::TryAgain, this->GetBBManager());
    NS_ASSERT(packet);

    Ptr<BleQueueDiscItem> item = Create<BleQueueDiscItem>(packet, accessAddress);
    NS_LOG_INFO("Max size of queue = " << m_queue->GetMaxSize());
    NS_LOG_INFO("Current size of queue = " << m_queue->GetCurrentSize());
    NS_LOG_INFO("Size of packet item = " << item->GetSize());

    bool sendOk = true;
    if (m_queue->Enqueue(item) == false)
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

    NS_ASSERT(packet != 0);
    BleLinkLayerHeader header;
    packet->PeekHeader(header);
    NS_LOG_LOGIC("packet : Source --> " << header.GetSrcAddr() << " Dest --> "
                                        << header.GetDestAddr() << "(here: " << m_address);
    m_phy->ChangeState(BlePhy::State::IDLE);

    PacketType packetType;
    if (header.GetDestAddr() == this->GetBroadcast())
    {
        packetType = PACKET_BROADCAST;
    }
    else if (header.GetDestAddr() == this->GetAddress16())
    {
        packetType = PACKET_HOST;
    }
    else
    {
        packetType = PACKET_OTHERHOST;
    }

    NS_LOG_LOGIC("packet type = " << packetType);
    Ptr<NetDevice> nd_pointer = Ptr<BleNetDevice>(this);
    Ptr<Packet> packet_copy1 = packet->Copy();
    short unsigned int protocol = header.GetProtocol();
    const Address src_addr = Address(header.GetSrcAddr());
    const Address dest_addr = Address(header.GetDestAddr());
    NS_LOG_LOGIC("packet size = " << packet_copy1->GetSize());
    BleLinkLayerHeader rmheader;
    packet_copy1->RemoveHeader(rmheader);
    Ptr<const Packet> packet_copy = packet_copy1->Copy();

    if (packetType == PACKET_BROADCAST)
    {
        m_llRxBroadcastTrace(packet, this);
        NS_ASSERT(packet_copy != 0);
        m_rxCallback(nd_pointer, packet_copy, protocol, src_addr);
    }
    else if (packetType != PACKET_OTHERHOST)
    {
        NS_LOG_LOGIC("packet : Source --> " << header.GetSrcAddr() << " Dest --> "
                                            << header.GetDestAddr() << "(here: " << m_address
                                            << ") protocol: " << header.GetProtocol());
        NS_ASSERT(src_addr.GetLength() > 0);
        NS_ASSERT(dest_addr.GetLength() > 0);
        NS_ASSERT(src_addr.GetLength() == 2);
        NS_ASSERT(dest_addr.GetLength() == 2);
        // NS_ASSERT(header.GetSrcAddr() == 0);
        // NS_ASSERT(header.GetDestAddr() == 0);
        NS_ASSERT(packet != 0);
        m_llRxTrace(packet);
        NS_ASSERT(packet_copy != 0);
        m_rxCallback(nd_pointer, packet_copy, protocol, src_addr);
        m_promiscRxCallback(nd_pointer, packet_copy, protocol, src_addr, dest_addr, packetType);
        Simulator::ScheduleNow(&BleBBManager::TryAgain, this->GetBBManager());
    }
    else // Received packet is not for me
    {
        NS_LOG_INFO("Arrived packet was not for me");
    }
}

} // namespace ns3
