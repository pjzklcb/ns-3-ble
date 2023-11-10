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

#include "ble-application.h"

#include "ble-link-layer-header.h"
#include "ble-net-device.h"

#include "ns3/ble-access-address.h"
#include "ns3/log.h"
#include "ns3/node.h"
#include "ns3/nstime.h"
#include "ns3/packet-socket-address.h"
#include "ns3/packet-socket.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/uinteger.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleApplication");

NS_OBJECT_ENSURE_REGISTERED(BleApplication);

// Application Methods

TypeId
BleApplication::GetTypeId(void)
{
    static TypeId tid = TypeId("ns3::BleApplication")
                            .SetParent<Application>()
                            .SetGroupName("Ble")
                            .AddAttribute("InterPacketTime",
                                          "Time between each burst of data",
                                          TimeValue(Seconds(6.0)),
                                          MakeTimeAccessor(&BleApplication::m_interPacketTime),
                                          MakeTimeChecker())
                            .AddAttribute("TimeOffset",
                                          "Time before first packet is send",
                                          TimeValue(MicroSeconds(0)),
                                          MakeTimeAccessor(&BleApplication::m_timeOffset),
                                          MakeTimeChecker())
                            .AddAttribute("DataSize",
                                          "Data size of each packet",
                                          UintegerValue(50),
                                          MakeUintegerAccessor(&BleApplication::m_dataSize),
                                          MakeUintegerChecker<uint8_t>())
                            .AddAttribute("Port",
                                          "Port number to be used",
                                          UintegerValue(0),
                                          MakeUintegerAccessor(&BleApplication::m_port),
                                          MakeUintegerChecker<uint8_t>());
    return tid;
}

BleApplication::BleApplication()
    : m_senseEvent(EventId()),
      m_socket(nullptr)

{
    NS_LOG_FUNCTION(this);
}

BleApplication::~BleApplication()
{
    NS_LOG_FUNCTION(this);
}

void
BleApplication::DoDispose()
{
    NS_LOG_FUNCTION(this);
    if (m_socket)
    {
        m_socket = nullptr;
    }
    Application::DoDispose();
    m_senseEvent.Cancel();
}

void
BleApplication::DoInitialize()
{
    Ptr<BleNetDevice> nd = DynamicCast<BleNetDevice>(m_device);
    nd->GetBBManager()->SetCentralConnSetupCallback(
        MakeCallback(&BleApplication::ConnectAsCentral, this));
    nd->GetBBManager()->SetPeripheralConnSetupCallback(
        MakeCallback(&BleApplication::ConnectAsPeripheral, this));

    Application::DoInitialize();
}

void
BleApplication::StartApplication()
{
    NS_LOG_FUNCTION(this);
    // if there is no socket, generate one
    if (!m_socket)
    {
        m_socket = CreateObject<PacketSocket>();
        StaticCast<PacketSocket>(m_socket)->SetNode(m_node);
        // We bind it directly to the netdevice
        m_socket->BindToNetDevice(m_device);
        m_socket->Listen();
        m_socket->SetRecvCallback(MakeCallback(&BleApplication::HandleBle, this));
        m_socket->SetAllowBroadcast(true);
    }
}

void
BleApplication::SetNetDevice(Ptr<NetDevice> device)
{
    NS_LOG_FUNCTION(this << device);
    m_device = device;
}

void
BleApplication::HandleBle(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    Ptr<Packet> pkt;
    while (pkt = socket->Recv())
    {
        NS_LOG_INFO("Receive a packet!");
        // Ptr<Packet> pack = pkt->Copy();
        // BleLinkLayerHeader header;
        // pack->PeekHeader(header);
        // PacketSocketAddress destination;
        // destination.SetProtocol(0);
        // destination.SetSingleDevice(false);
        // destination.SetPhysicalAddress(header.GetDestAddr());
    }
}

void
BleApplication::StopApplication()
{
    NS_LOG_FUNCTION(this);
    // Stop sensing
    m_senseEvent.Cancel();
}

void
BleApplication::Sense()
{
    NS_LOG_FUNCTION(this);
    // Create a sensor reading of some size ...
    Ptr<Packet> packet = Create<Packet>(m_dataSize);
    // ... and send it.
    m_socket->Send(packet, 0);

    // Schedule a new event
    m_senseEvent = Simulator::Schedule(m_interPacketTime, &BleApplication::Sense, this);
}

void
BleApplication::ConnectAsCentral(Mac48Address dest)
{
    NS_LOG_FUNCTION(this);

    m_destination = dest;

    PacketSocketAddress addr;
    addr.SetSingleDevice(false);
    addr.SetProtocol(0);
    addr.SetPhysicalAddress(dest);
    m_socket->Bind(addr);

    m_socket->Connect(addr);

    // Start sensing as a sensor
    NS_LOG_INFO(" Time Offset for this node = " << m_timeOffset);
    m_senseEvent = Simulator::Schedule(m_timeOffset, &BleApplication::Sense, this);
}

void
BleApplication::ConnectAsPeripheral(Mac48Address dest)
{
    NS_LOG_FUNCTION(this);

    m_destination = dest;

    PacketSocketAddress addr;
    addr.SetSingleDevice(false);
    addr.SetProtocol(0);
    addr.SetPhysicalAddress(dest);
    m_socket->Bind(addr);

    m_socket->Connect(addr);

    // Start sensing as a sensor
    NS_LOG_INFO(" Time Offset for this node = " << m_timeOffset);
    m_senseEvent = Simulator::Schedule(m_timeOffset, &BleApplication::Sense, this);
}

} // namespace ns3
