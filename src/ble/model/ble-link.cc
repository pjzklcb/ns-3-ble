/*
 * Copyright (c) 2018 KULeuven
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

#include "ble-link.h"

#include "ble-bb-manager.h"

#include "ns3/ble-net-device.h"
#include "ns3/log.h"
#include "ns3/nstime.h"

#include <iostream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleLink");

NS_OBJECT_ENSURE_REGISTERED(BleLink);

TypeId
BleLink::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleLink")
            .SetParent<Object>()
            .SetGroupName("Ble")
            .AddConstructor<BleLink>()
            .AddAttribute("LinkType",
                          "The current type of the link.",
                          EnumValue(UNCONNECTED),
                          MakeEnumAccessor(&BleLink::m_currentLinkType),
                          MakeEnumChecker(UNCONNECTED,
                                          "the link is unconnected",
                                          BROADCAST,
                                          "the link is used for broadcast",
                                          POINT_TO_POINT,
                                          "this is a P2P link",
                                          MULTICAST,
                                          "Not supported in BLE",
                                          SCANNER,
                                          "the link is used for scanning"))
            .AddAttribute("ConnInterval",
                          "The connection interval of the link.",
                          TimeValue(MilliSeconds(500)),
                          MakeTimeAccessor(&BleLink::SetConnInterval, &BleLink::GetConnInterval),
                          MakeTimeChecker())
            .AddAttribute("ConnSupervisionTimeout",
                          "The connection supervision timeout of the link.",
                          TimeValue(MilliSeconds(200)),
                          MakeTimeAccessor(&BleLink::SetConnSupervisionTimeout,
                                           &BleLink::GetConnSupervisionTimeout),
                          MakeTimeChecker())
            .AddAttribute("ConnPeripheralLatency",
                          "The connection Peripheral latency of the link.",
                          UintegerValue(0),
                          MakeUintegerAccessor(&BleLink::SetConnPeripheralLatency,
                                               &BleLink::GetConnPeripheralLatency),
                          MakeUintegerChecker<uint16_t>())
            .AddAttribute(
                "ConnEventCounter",
                "The connection event counter of the link.",
                UintegerValue(0),
                MakeUintegerAccessor(&BleLink::SetConnEventCounter, &BleLink::GetConnEventCounter),
                MakeUintegerChecker<uint16_t>())
            .AddAttribute("TxWindowSize",
                          "The transmit window size of the link.",
                          TimeValue(MilliSeconds(5)),
                          MakeTimeAccessor(&BleLink::SetTxWindowSize, &BleLink::GetTxWindowSize),
                          MakeTimeChecker())
            .AddAttribute(
                "TxWindowOffset",
                "The transmit window offset of the link.",
                TimeValue(MicroSeconds(2500)),
                MakeTimeAccessor(&BleLink::SetTxWindowOffset, &BleLink::GetTxWindowOffset),
                MakeTimeChecker());

    return tid;
}

BleLink::BleLink()
{
    NS_LOG_FUNCTION(this);
}

BleLink::~BleLink()
{
    NS_LOG_FUNCTION(this);

    m_channel = nullptr;
    m_master = nullptr;
    for (auto& slave : m_slaves)
    {
        slave = nullptr;
    }
    m_slaves.clear();
}

BleLink::LinkType
BleLink::GetLinkType()
{
    NS_LOG_FUNCTION(this);
    return m_currentLinkType;
}

void
BleLink::SetLinkType(BleLink::LinkType linkType)
{
    NS_LOG_FUNCTION(this);
    m_currentLinkType = linkType;
}

void 
BleLink::SetAccessAddress(BleAccessAddress address)
{
    m_address = address;
}

BleAccessAddress 
BleLink::GetAccessAddress()
{
    return m_address;
}

void
BleLink::SetChannel(Ptr<SpectrumChannel> channel)
{
    NS_LOG_FUNCTION(this);
    m_channel = channel;
    // For all devices in this link (this is a hack for now
    // //if time allows / in the future:
    //    change this way of setting channel)

    for (auto bbm : GetLinkedDevices())
    {
        bbm->GetPhy()->SetChannel(channel);
    }
}

Ptr<SpectrumChannel>
BleLink::GetChannel()
{
    return m_channel;
}

void
BleLink::AddSlave(Ptr<BleBBManager> bleBBManager)
{
    NS_ASSERT(bleBBManager);
    m_slaves.push_back(bleBBManager);
}

void
BleLink::SetMaster(Ptr<BleBBManager> bleBBManager)
{
    NS_ASSERT(bleBBManager);
    // If there already is a master, make that master a slave
    if (m_master)
    {
        AddSlave(m_master);
    }
    m_master = bleBBManager;
}

Ptr<BleBBManager>
BleLink::GetMaster()
{
    return m_master;
}

std::list<Ptr<BleBBManager>>
BleLink::GetLinkedDevices()
{
    std::list<Ptr<BleBBManager>> all_devices = m_slaves;
    all_devices.push_back(m_master);

    return all_devices;
}

Ptr<BleBBManager>
BleLink::GetLinkedDevice(Address addr)
{
    NS_LOG_FUNCTION(this);
    for (Ptr<BleBBManager> bbm : GetLinkedDevices())
    {
        Ptr<BleNetDevice> nd = bbm->GetNetDevice();
        Address ndAddress = nd->GetAddress();
        if (ndAddress == addr)
        {
            return bbm;
        }
    }
    return nullptr;
}

void
BleLink::SetConnInterval(Time connInterval)
{
    NS_LOG_FUNCTION(this);
    if (connInterval >= MicroSeconds(7500) && connInterval <= Seconds(4))
    {
        m_connInterval = connInterval;
    }
    else
    {
        NS_ASSERT("Connection interval will now be set to a value that is outside the range that "
                  "the BLE standard accepts!");
        m_connInterval = connInterval;
    }
}

void
BleLink::SetConnPeripheralLatency(uint16_t connPeripheraLatency)
{
    NS_LOG_FUNCTION(this);
    if (connPeripheraLatency > (GetConnSupervisionTimeout() / GetConnInterval() - 1) ||
        connPeripheraLatency > 500)
    {
        NS_ASSERT("Connection Slave Latency will be set to an invalid value!");
    }
    m_connPeripheralLatency = connPeripheraLatency;
}

void
BleLink::SetConnSupervisionTimeout(Time connSupervisionTimeout)
{
    NS_LOG_FUNCTION(this);
    if ((connSupervisionTimeout < MilliSeconds(100)) || (connSupervisionTimeout > Seconds(32)))
    {
        NS_ASSERT("Connection Supervision timout will be set to an invalid value!");
    }
    m_connSupervisionTimeout = connSupervisionTimeout;
}

void
BleLink::SetConnEventCounter(uint16_t connEventCounter)
{
    NS_LOG_FUNCTION(this);
    m_connEventCounter = connEventCounter;
}

void
BleLink::SetTxWindowOffset(Time txWindowOffset)
{
    NS_LOG_FUNCTION(this);
    if (txWindowOffset > GetConnInterval())
    {
        NS_ASSERT("Transmit Window Offset will be set to an invalid value!");
    }
    m_txWindowOffset = txWindowOffset;
}

void
BleLink::SetTxWindowSize(Time txWindowSize)
{
    NS_LOG_FUNCTION(this);
    if ((txWindowSize > GetConnInterval() - MicroSeconds(1250)) ||
        (txWindowSize > MilliSeconds(10)))
    {
        NS_ASSERT("Transmit Window Size will be set to an invalid value!");
    }
    m_txWindowSize = txWindowSize;
}

Time
BleLink::GetConnInterval() const
{
    return m_connInterval;
}

uint16_t
BleLink::GetConnPeripheralLatency() const
{
    return m_connPeripheralLatency;
}

Time
BleLink::GetConnSupervisionTimeout() const
{
    return m_connSupervisionTimeout;
}

uint16_t
BleLink::GetConnEventCounter() const
{
    return m_connEventCounter;
}

Time
BleLink::GetTxWindowOffset() const
{
    return m_txWindowOffset;
}

Time
BleLink::GetTxWindowSize() const
{
    return m_txWindowSize;
}

} // namespace ns3
