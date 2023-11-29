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

#include "ble-gap.h"

#include "adv-header.h"
#include "ble-link-controller.h"
#include "ble-net-device.h"

#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/string.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleGap");

NS_OBJECT_ENSURE_REGISTERED(BleGap);

TypeId
BleGap::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleGap")
            .SetParent<Object>()
            .SetGroupName("Ble")
            .AddConstructor<BleGap>()
            .AddAttribute("GapRole",
                          "Generic Access Profile role",
                          EnumValue(BleGap::PERIPHERAL),
                          MakeEnumAccessor(&BleGap::m_role),
                          MakeEnumChecker(BleGap::BROADCASTER,
                                          "Broadcaster",
                                          BleGap::OBSERVER,
                                          "Observer",
                                          BleGap::PERIPHERAL,
                                          "Peripheral",
                                          BleGap::CENTRAL,
                                          "Central"))
            .AddAttribute("DiscoveryMode",
                          "Discovery mode of the device",
                          EnumValue(BleGap::NON_DISCOVERABLE_MODE),
                          MakeEnumAccessor(&BleGap::m_discMode),
                          MakeEnumChecker(BleGap::NON_DISCOVERABLE_MODE,
                                          "Non-discoverable mode",
                                          BleGap::LIMITED_DISCOVERABLE_MODE,
                                          "Limited discoverable mode",
                                          BleGap::GENERAL_DISCOVERABLE_MODE,
                                          "General discoverable mode"))
            .AddAttribute("ConnectionMode",
                          "Connection mode of the device",
                          EnumValue(BleGap::NON_CONNECTABLE_MODE),
                          MakeEnumAccessor(&BleGap::m_connMode),
                          MakeEnumChecker(BleGap::NON_CONNECTABLE_MODE,
                                          "Non-connectable mode",
                                          BleGap::DIRECTED_CONNECTABLE_MODE,
                                          "Directed connectable mode",
                                          BleGap::UNDIRECTED_CONNECTABLE_MODE,
                                          "Undirected connectable mode"))
            .AddAttribute("DiscoveryProcedure",
                          "Discovery procedure of the device",
                          EnumValue(BleGap::GENERAL_DISCOVERY_PROCEDURE),
                          MakeEnumAccessor(&BleGap::m_discProcedure),
                          MakeEnumChecker(BleGap::LIMITED_DISCOVERY_PROCEDURE,
                                          "Limited discovery procedure",
                                          BleGap::GENERAL_DISCOVERY_PROCEDURE,
                                          "General discovery procedure",
                                          BleGap::NAME_DISCOVERY_PROCEDURE,
                                          "Name discovery procedure"))
            .AddAttribute("ConnectionProcedure",
                          "Connection procedure of the device",
                          EnumValue(BleGap::GENERAL_CONNECTION_ESTABLISHMENT_PROCEDURE),
                          MakeEnumAccessor(&BleGap::m_connProcedure),
                          MakeEnumChecker(BleGap::AUTO_CONNECTION_ESTABLISHMENT_PROCEDURE,
                                          "Auto-connection establishment procedure",
                                          BleGap::GENERAL_CONNECTION_ESTABLISHMENT_PROCEDURE,
                                          "General connection establishment procedure",
                                          BleGap::SELECTIVE_CONNECTION_ESTABLISHMENT_PROCEDURE,
                                          "Selective connection establishment procedure",
                                          BleGap::DIRECT_CONNECTION_ESTABLISHMENT_PROCEDURE,
                                          "Directed connection establishment procedure"))
            .AddAttribute("AdvInterval",
                          "Delay between two ADV_INDs",
                          TimeValue(MicroSeconds(20000)),
                          MakeTimeAccessor(&BleGap::GetAdvInterval, &BleGap::SetAdvInterval),
                          MakeTimeChecker())
            .AddAttribute("AdvWindowSize",
                          "Advertising window size",
                          TimeValue(Seconds(0)),
                          MakeTimeAccessor(&BleGap::m_advWindow),
                          MakeTimeChecker())
            .AddAttribute("AdvWindowPeriod",
                          "Advertising window period",
                          TimeValue(Seconds(0)),
                          MakeTimeAccessor(&BleGap::m_advPeriod),
                          MakeTimeChecker())
            .AddAttribute("AdvJitter",
                          "A uniform random variable to cause the initial ADV_IND starting time "
                          "(after simulation time 0) "
                          "to be distributed between 0 and the AdvInterval.",
                          StringValue("ns3::UniformRandomVariable[Min=0|Max=600]"),
                          MakePointerAccessor(&BleGap::m_advJitter),
                          MakePointerChecker<UniformRandomVariable>())
            .AddAttribute("EnableAdvJitter",
                          "If advertising are enabled, whether to jitter the initial send event.",
                          BooleanValue(true),
                          MakeBooleanAccessor(&BleGap::m_enableAdvJitter),
                          MakeBooleanChecker())
            .AddAttribute("ScanInterval",
                          "Delay between two scan windows",
                          TimeValue(MicroSeconds(600000)),
                          MakeTimeAccessor(&BleGap::GetScanInterval, &BleGap::SetScanInterval),
                          MakeTimeChecker())
            .AddAttribute("ScanWindow",
                          "The size of the scan window",
                          TimeValue(MicroSeconds(60000)),
                          MakeTimeAccessor(&BleGap::GetScanWindow, &BleGap::SetScanWindow),
                          MakeTimeChecker())
            .AddAttribute("InitConnectionDelay",
                          "Delay (in milliseconds) to be used prior to initiate a connection.",
                          StringValue("ns3::UniformRandomVariable[Min=3000|Max=3600]"),
                          MakePointerAccessor(&BleGap::m_initConnDelay),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute("InitConnectionManually",
                          "Mannually initiate the connection instead of automatically connect "
                          "after a random delay.",
                          BooleanValue(false),
                          MakeBooleanAccessor(&BleGap::m_initConnMannually),
                          MakeBooleanChecker());
    return tid;
}

BleGap::BleGap()
{
    NS_LOG_FUNCTION(this);
}

BleGap::~BleGap()
{
    NS_LOG_FUNCTION(this);
}

void
BleGap::DoDispose()
{
    NS_LOG_FUNCTION_NOARGS();
    m_netDevice = nullptr;
    m_bbManager = nullptr;
}

void
BleGap::DoInitialize()
{
    NS_LOG_FUNCTION(this);

    if (IsDiscoverable())
    {
        uint64_t jitterMs =
            m_enableAdvJitter ? static_cast<uint64_t>(m_advJitter->GetInteger()) : 0;
        NS_LOG_DEBUG("Scheduling initial advertising event for device "
                     << GetAddress() << " at time " << jitterMs << "ms");
        Simulator::Schedule(MilliSeconds(jitterMs), &BleGap::InitAdvEvent, this);
    }
    else if (m_role == CENTRAL)
    {
        InitScanEvent();
        if (!m_initConnMannually)
        {
            uint64_t delayMs = m_initConnDelay->GetInteger();
            NS_LOG_INFO("Try to setup connection with a device in the scanned list in " << delayMs
                                                                                        << "ms");
            Simulator::Schedule(MilliSeconds(delayMs), &BleGap::InitConnection, this);
        }
    }
}

int64_t
BleGap::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    uint64_t currentStream = stream;
    m_advJitter->SetStream(currentStream++);
    m_initConnDelay->SetStream(currentStream++);
    return currentStream - stream;
}

/**********************
 * GETTERS AND SETTER *
 **********************/

void
BleGap::SetRole(Role role)
{
    m_role = role;
}

BleGap::Role
BleGap::GetRole() const
{
    return m_role;
}

void
BleGap::SetNetDevice(Ptr<BleNetDevice> netDevice)
{
    NS_LOG_FUNCTION(this);
    m_netDevice = netDevice;
}

Ptr<BleNetDevice>
BleGap::GetNetDevice() const
{
    return m_netDevice;
}

void
BleGap::SetBBManager(Ptr<BleBBManager> bbManager)
{
    NS_LOG_FUNCTION(this);
    m_bbManager = bbManager;
}

Ptr<BleBBManager>
BleGap::GetBBManager() const
{
    return m_bbManager;
}

void
BleGap::SetAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    m_bbManager->SetAddress(address);
}

Mac48Address
BleGap::GetAddress() const
{
    return m_bbManager->GetAddress();
}

BlePhy::State
BleGap::GetPhyState() const
{
    return GetPhy()->GetState();
}

Ptr<BlePhy>
BleGap::GetPhy() const
{
    return m_netDevice->GetPhy();
}

Ptr<DropTailQueue<BleQueueDiscItem>>
BleGap::GetQueue() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetQueue();
}

Ptr<BleLinkController>
BleGap::GetLinkController() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetLinkController();
}

void
BleGap::SetDiscoveryMode(BleGap::DiscoveryMode mode)
{
    NS_LOG_FUNCTION(this << mode);
    if (m_role != PERIPHERAL && mode != NON_DISCOVERABLE_MODE)
    {
        NS_ABORT_MSG("Only Peripheral can be discoverable!");
    }
    m_discMode = mode;
}

BleGap::DiscoveryMode
BleGap::GetDiscoveryMode() const
{
    return m_discMode;
}

void
BleGap::SetDiscoveryProcedure(BleGap::DiscoveryProcedure procedure)
{
    NS_LOG_FUNCTION(this << procedure);

    NS_ASSERT_MSG(m_role == CENTRAL, "Only Central can do discovery!");
    m_discProcedure = procedure;
}

BleGap::DiscoveryProcedure
BleGap::GetDiscoveryProcedure() const
{
    return m_discProcedure;
}

void
BleGap::SetConnectionMode(BleGap::ConnectionMode mode)
{
    NS_LOG_FUNCTION(this << mode);

    if ((m_role == BROADCASTER || m_role == OBSERVER) && m_connMode != NON_CONNECTABLE_MODE)
    {
        NS_ABORT_MSG("Broadcaster or Observable cannot be connectable");
    }
    m_connMode = mode;
}

BleGap::ConnectionMode
BleGap::GetConnectionMode() const
{
    return m_connMode;
}

void
BleGap::SetConnectionProcedure(BleGap::ConnectionProcedure procedure)
{
    NS_LOG_FUNCTION(this << procedure);
    m_connProcedure = procedure;
}

BleGap::ConnectionProcedure
BleGap::GetConnectionProcedure() const
{
    return m_connProcedure;
}

void
BleGap::SetAdvInterval(Time interval)
{
    NS_LOG_FUNCTION(this << interval);
    if ((interval.GetMicroSeconds() % 625) != 0)
    {
        NS_FATAL_ERROR("Advertising interval should be multiple of 625us, see BLE Core v5.4!");
    }
    if (interval.GetMilliSeconds() < 20 || interval.GetSeconds() > 10485)
    {
        NS_FATAL_ERROR("Advertising interval should be in the range of 20 ms and 10,485.759375 s.");
    }
    m_advInterval = interval;
}

Time
BleGap::GetAdvInterval() const
{
    return m_advInterval;
}

void
BleGap::SetScanInterval(Time interval)
{
    NS_LOG_FUNCTION(this << interval);
    m_scanInterval = interval;
}

Time
BleGap::GetScanInterval() const
{
    return m_scanInterval;
}

void
BleGap::SetScanWindow(Time window)
{
    NS_LOG_FUNCTION(this << window);
    m_scanWindow = window;
}

Time
BleGap::GetScanWindow() const
{
    return m_scanWindow;
}

/******************************
 * END OF GETTERS AND SETTERS *
 ******************************/

Ptr<Packet>
BleGap::GenerateAdvData(BleLinkLayerHeader::BleAdvPduType type)
{
    NS_LOG_FUNCTION(this << type);

    Ptr<Packet> payload = Create<Packet>();
    switch (type)
    {
    case BleLinkLayerHeader::ADV_IND: {
        AdvIndHeader advInd;
        if (GetDiscoveryMode() == GENERAL_DISCOVERABLE_MODE)
        {
            advInd.SetGeneralDiscMode(1);
        }
        else if (GetDiscoveryMode() == LIMITED_DISCOVERABLE_MODE)
        {
            advInd.SetLimitedDiscMode(1);
        }
        advInd.SetTxPowerLevel(7);

        payload->AddHeader(advInd);
        break;
    }
    case BleLinkLayerHeader::CONNECT_IND: {
        // Connection parameters
        Time connInterval = MicroSeconds(125000); // 10*1250 in Microseconds
        uint16_t interval = connInterval.GetMicroSeconds() / 1250;

        ConnectIndHeader connectInd;
        connectInd.SetInterval(interval);
        connectInd.SetLatency(0);

        payload->AddHeader(connectInd);
        break;
    }
    default:
        NS_ASSERT("Unsupported advertising PDU type!");
        break;
    }
    return payload;
}

Ptr<Packet>
BleGap::GenerateLLControl(BleLLControlOpcode opCode)
{
    NS_LOG_FUNCTION(this << int(opCode));

    Ptr<Packet> payload = Create<Packet>();
    switch (opCode)
    {
    case BleLLControlOpcode::LL_TERMINATE_IND: {
        LLTerminateIndHeader llTerminateInd;
        llTerminateInd.SetErrorCode(LLTerminateIndHeader::CONNECTION_TERMINATED_BY_LOCAL_HOST);

        payload->AddHeader(llTerminateInd);
        break;
    }
    default:
        NS_ASSERT("Unsupported LL Control PDU OpCode!");
        break;
    }
    return payload;
}

bool
BleGap::IsDiscoverable()
{
    NS_LOG_FUNCTION(this);

    if (m_role == PERIPHERAL && m_discMode != NON_DISCOVERABLE_MODE)
    {
        return true;
    }
    return false;
}

bool
BleGap::IsConnectable(Mac48Address initAddr)
{
    NS_LOG_FUNCTION(this << initAddr);

    if (m_connMode == NON_CONNECTABLE_MODE)
    {
        return false;
    }

    return true;
}

bool
BleGap::IsTryToConnectWith(Mac48Address advAddr)
{
    NS_LOG_FUNCTION(this << advAddr);

    auto it = m_deviceList.find(advAddr);
    if (it != m_deviceList.end())
    {
        return true;
    }
    return false;
}

void
BleGap::AddDiscoverableDevice(Ptr<Packet> payload)
{
    NS_LOG_FUNCTION(this);

    // Parsing ADV_IND payload
    AdvIndHeader advInd;
    payload->PeekHeader(advInd);
    Mac48Address advAddr = advInd.GetAdvA();
    bool generalDiscMode = advInd.GetGeneralDiscMode();
    bool limitedDiscMode = advInd.GetLimitedDiscMode();

    if ((m_discProcedure == GENERAL_DISCOVERY_PROCEDURE && (generalDiscMode || limitedDiscMode)) ||
        (m_discProcedure == LIMITED_DISCOVERY_PROCEDURE && limitedDiscMode))
    {
        m_deviceList.insert(advAddr);
    }
}

void
BleGap::CheckDiscoverableDevice(Ptr<Packet> payload)
{
    NS_LOG_FUNCTION(this);

    // Parsing ADV_IND payload
    AdvIndHeader advInd;
    payload->PeekHeader(advInd);
    Mac48Address advAddr = advInd.GetAdvA();

    if (IsTryToConnectWith(advAddr))
    {
        // If receive an ADV_IND from the advertisier in the list,
        // 1. Generate CONNECT_IND
        Ptr<Packet> payload = GenerateAdvData(BleLinkLayerHeader::CONNECT_IND);
        // 2. Create a P2P link
        // 3. After TX done, switch to the CONNECTION STATE
        m_bbManager->SetupConnection(advAddr, payload);
    }
}

void
BleGap::InitAdvEvent()
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT(IsDiscoverable());

    // Generating advertising data
    Ptr<Packet> payload = GenerateAdvData(BleLinkLayerHeader::ADV_IND);

    // Set advInterval
    m_bbManager->SetupAdvEvent(m_advInterval, m_advWindow, m_advPeriod, payload);
}

void
BleGap::InitScanEvent()
{
    NS_LOG_FUNCTION(this);

    if (m_role == CENTRAL)
    {
        // Set scanInterval and scanWindow
        m_bbManager->SetupScanEvent(m_scanInterval, m_scanWindow, true);
    }
}

void
BleGap::InitConnection()
{
    NS_LOG_FUNCTION(this);

    if (m_role == CENTRAL && m_deviceList.size() != 0)
    {
        // Set scanInterval and scanWindow
        NS_LOG_INFO("Start scan windows of INITIATING.");
        m_bbManager->SetupScanEvent(m_scanInterval, m_scanWindow, false);
    }
    else
    {
        NS_LOG_INFO("Not in Central role or no device in the list.");
    }
}

void
BleGap::InitTermination(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);

    if (m_bbManager->LinkExists(address))
    {
        NS_LOG_INFO("Initiate a termination procedure with device with address = " << address);
        Ptr<Packet> payload = GenerateLLControl(BleLLControlOpcode::LL_TERMINATE_IND);
        m_bbManager->SetupTermination(address, payload);
    }
    else
    {
        NS_ABORT_MSG("No connection with the device with address = " << address);
    }
}

} // namespace ns3
