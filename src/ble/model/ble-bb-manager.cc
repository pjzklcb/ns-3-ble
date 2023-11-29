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

#include "ble-bb-manager.h"

#include "adv-header.h"
#include "ble-gap.h"
#include "ble-l2cap.h"
#include "ble-link-controller.h"
#include "ble-net-device.h"
#include "ll-control-header.h"

#include "ns3/log.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/simulator.h"
#include "ns3/string.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleBBManager");

NS_OBJECT_ENSURE_REGISTERED(BleBBManager);

TypeId
BleBBManager::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleBBManager")
            .SetParent<Object>()
            .SetGroupName("Ble")
            .AddConstructor<BleBBManager>()
            .AddAttribute(
                "ActiveScaning",
                "If true, we send Scan Requests. If false, we don't."
                "NOTE: if more than one device in your simulation is using active scaning, "
                "you should enable it at a different simulation time for each device, "
                "otherwise all the devices will start sending requests at the same time resulting "
                "in collisions.",
                BooleanValue(false),
                MakeBooleanAccessor(&BleBBManager::SetActiveScanning,
                                    &BleBBManager::GetActiveScanning),
                MakeBooleanChecker())
            .AddAttribute("ScanDelay",
                          "Delay (in microseconds) to be used prior to transmitting a "
                          "Scan Request during active scanning.",
                          StringValue("ns3::UniformRandomVariable[Min=50.0|Max=250.0]"),
                          MakePointerAccessor(&BleBBManager::m_scanDelay),
                          MakePointerChecker<RandomVariableStream>());
    return tid;
}

BleBBManager::BleBBManager()
{
    NS_LOG_FUNCTION(this);
}

BleBBManager::BleBBManager(Ptr<BleNetDevice> device)
    : m_netDevice(device)
{
    NS_LOG_FUNCTION(this);
}

BleBBManager::~BleBBManager()
{
    NS_LOG_FUNCTION(this);
}

void
BleBBManager::DoDispose()
{
    NS_LOG_FUNCTION_NOARGS();
    m_netDevice = nullptr;
    m_gap = nullptr;
    if (m_advLinkManager)
    {
        m_advLinkManager->Dispose();
        m_advLinkManager = nullptr;
    }
    if (m_scanLinkManager)
    {
        m_scanLinkManager->Dispose();
        m_scanLinkManager = nullptr;
    }
    if (m_activeLinkManager)
    {
        m_activeLinkManager->Dispose();
        m_activeLinkManager = nullptr;
    }
    for (auto& lm : m_linkManagers)
    {
        if (lm)
        {
            lm->Dispose();
            lm = nullptr;
        }
    }
    m_linkManagers.clear();
}

int64_t
BleBBManager::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    uint64_t currentStream = stream;
    // m_advLinkManager->AssignStreams(currentStream);
    return currentStream - stream;
}

/**********************
 * GETTERS AND SETTER *
 **********************/

void
BleBBManager::SetNetDevice(Ptr<BleNetDevice> netDevice)
{
    NS_LOG_FUNCTION(this);
    m_netDevice = netDevice;
}

void
BleBBManager::SetGap(Ptr<BleGap> gap)
{
    NS_LOG_FUNCTION(this << gap);
    m_gap = gap;
}

void
BleBBManager::SetL2cap(Ptr<BleL2cap> l2cap)
{
    NS_LOG_FUNCTION(this << l2cap);
    m_l2cap = l2cap;
}

void
BleBBManager::SetAddress(Mac48Address address)
{
    m_address = address;
}

Ptr<BleNetDevice>
BleBBManager::GetNetDevice() const
{
    return m_netDevice;
}

Ptr<BleGap>
BleBBManager::GetGap() const
{
    return m_gap;
}

Ptr<BleL2cap>
BleBBManager::GetL2cap() const
{
    return m_l2cap;
}

Mac48Address
BleBBManager::GetAddress() const
{
    return m_address;
}

BlePhy::State
BleBBManager::GetPhyState() const
{
    return GetPhy()->GetState();
}

Ptr<BlePhy>
BleBBManager::GetPhy() const
{
    return m_netDevice->GetPhy();
}

Ptr<DropTailQueue<BleQueueDiscItem>>
BleBBManager::GetQueue() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetQueue();
}

Ptr<BleLinkController>
BleBBManager::GetLinkController() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice->GetLinkController();
}

Ptr<BleLinkManager>
BleBBManager::GetActiveLinkManager() const
{
    return m_activeLinkManager;
}

void
BleBBManager::SetActiveLinkManager(Ptr<BleLinkManager> lm)
{
    NS_LOG_FUNCTION(this << lm);
    if (lm)
    {
        NS_ASSERT(!m_activeLinkManager);
    }
    else
    {
        NS_ASSERT(GetPhyState() == BlePhy::State::IDLE);
    }
    m_activeLinkManager = lm;
}

void
BleBBManager::SetActiveScanning(bool enable)
{
    NS_LOG_FUNCTION(this << enable);
    m_activeScanning = enable;
    // if (m_state == SCANNING)
    // {
    //     NS_LOG_DEBUG("Device is still scanning, reset scanning process");
    //     StartScanning();
    // }
}

bool
BleBBManager::GetActiveScanning() const
{
    return m_activeScanning;
}

BleAccessAddress
BleBBManager::AssignAccessAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    BleAccessAddress accessAddress = BleAccessAddress::Allocate();
    while (accessAddress == BleAccessAddress::GetBroadcast())
    {
        accessAddress = BleAccessAddress::Allocate();
    }
    m_addressMap.insert(std::pair<Mac48Address, BleAccessAddress>(address, accessAddress));
    return accessAddress;
}

BleAccessAddress
BleBBManager::GetAccessAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    NS_ASSERT(LinkExists(address));
    return m_addressMap.find(address)->second;
}

/******************************
 * END OF GETTERS AND SETTERS *
 ******************************/

void
BleBBManager::AddLinkManager(Ptr<BleLinkManager> linkManager)
{
    NS_LOG_FUNCTION(this << linkManager);
    NS_ASSERT(linkManager->GetAssociatedLink());
    if (!linkManager->GetAssociatedLink()->GetMaster())
    {
        // Link has no master set, this BBManager becomes master
        linkManager->GetAssociatedLink()->SetMaster(this);
    }

    if (!LinkManagerExists(linkManager))
    {
        m_linkManagers.push_back(linkManager);
    }
    else
    {
        NS_LOG_WARN("LinkManager already exists in this baseband manager");
    }
}

void
BleBBManager::RemoveLinkManager(Ptr<BleLinkManager> linkManager)
{
    NS_LOG_FUNCTION(this << linkManager);

    m_linkManagers.remove(linkManager);
    m_addressMap.erase(linkManager->GetPeerAddress());
}

bool
BleBBManager::LinkManagerExists(Ptr<BleLinkManager> linkManager) const
{
    NS_LOG_FUNCTION(this);

    for (auto& lm : m_linkManagers)
    {
        if (lm == linkManager)
        {
            return true;
        }
    }
    return false;
}

bool
BleBBManager::LinkExists(Mac48Address address) const
{
    NS_LOG_FUNCTION(this << address);
    auto it = m_addressMap.find(address);
    if (it != m_addressMap.end())
    {
        return true;
    }
    return false;
}

bool
BleBBManager::LinkExists(BleAccessAddress address) const
{
    NS_LOG_FUNCTION(this << address);

    for (auto& lm : m_linkManagers)
    {
        if (lm->GetAssociatedLink()->GetAccessAddress() == address)
        {
            return true;
        }
    }
    return false;
}

Ptr<BleLinkManager>
BleBBManager::GetLinkManager(BleAccessAddress address) const
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT_MSG(address != BleAccessAddress::GetBroadcast(),
                  "Cannot get broadcast link managers.");

    for (auto& lm : m_linkManagers)
    {
        if (lm->GetAssociatedLink()->GetAccessAddress() == address)
        {
            return lm;
        }
    }
    NS_LOG_WARN("There is no link with Access Address " << address);
    return nullptr;
}

Ptr<BleLink>
BleBBManager::GetLink(BleAccessAddress address) const
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT_MSG(address == BleAccessAddress::GetBroadcast(), "There are no broadcasting links.");

    for (auto& lm : m_linkManagers)
    {
        if (lm->GetAssociatedLink()->GetAccessAddress() == address)
        {
            return lm->GetAssociatedLink();
        }
    }
    NS_LOG_WARN("There is no link with Access Address " << address);
    return nullptr;
}

uint32_t
BleBBManager::CountLinks() const
{
    return m_linkManagers.size();
}

void
BleBBManager::SendPacket(Ptr<Packet> packet, Mac48Address dest)
{
    NS_LOG_FUNCTION(this);

    if (!LinkExists(dest))
    {
        NS_LOG_ERROR(" No link exists to destination address " << dest);
        return;
    }
    BleAccessAddress accessAddress = GetAccessAddress(dest);
    Ptr<BleLinkManager> lm = GetLinkManager(accessAddress);

    // Set LLID of the Data PDU
    BleLinkLayerHeader header = BleLinkLayerHeader(DATA_PDU);
    header.SetLLID(BleLinkLayerHeader::LL_DATA_PDU_START);
    packet->AddHeader(header);
    lm->GetQueue()->Enqueue(Create<QueueItem>(packet));
}

void
BleBBManager::SetupAdvEvent(Time advInterval, Time advWindow, Time advPeriod, Ptr<Packet> payload)
{
    NS_LOG_FUNCTION(this);

    // Add advertiser address
    AdvIndHeader advInd;
    payload->PeekHeader(advInd);
    advInd.SetAdvA(m_address);
    Ptr<Packet> packet = Create<Packet>();
    packet->AddHeader(advInd);

    // Create and setup the advertising link manager
    m_advLinkManager = CreateObject<BleLinkManager>(); // last adv link manager will dispose
    m_advLinkManager->SetAdvInterval(advInterval);
    m_advLinkManager->SetAdvWindow(advWindow);
    m_advLinkManager->SetAdvPeriod(advPeriod);
    m_advLinkManager->SetBBManager(this);
    m_advLinkManager->SetupLinkManager(BleLinkManager::LL_PERIPHERAL_ROLE);

    // Enqueue the advertising PDU
    m_advLinkManager->GetQueue()->Enqueue(Create<QueueItem>(packet));
}

void
BleBBManager::SetupScanEvent(Time scanInterval, Time scanWindow, bool discovery)
{
    NS_LOG_FUNCTION(this);

    // Check the GAP's operation procedure
    if (discovery)
    {
        // last scan link manager will dispose
        m_scanLinkManager = CreateObject<BleLinkManager>();
    }
    // Setup scanning LinkManager
    m_scanLinkManager->SetScanInterval(scanInterval);
    m_scanLinkManager->SetScanWindow(scanWindow);
    m_scanLinkManager->SetBBManager(this);

    // If is SCANNING STATE
    // 1. Switch to INITIATING STATE
    // 2. Start scanning until ADV_IND from advertisers in the list is received
    m_scanLinkManager->SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
}

void
BleBBManager::SetupConnection(Mac48Address advAddr, Ptr<Packet> payload)
{
    NS_LOG_FUNCTION(this << advAddr);

    ConnectIndHeader connectInd;
    payload->PeekHeader(connectInd);
    Time connInterval = MicroSeconds(connectInd.GetInterval() * 1250);
    // Generate connection parameters except connInterval and connPeripheralLatency
    Time txWindowSize = MicroSeconds(2500);   // 4*1250 in Microseconds
    Time txWindowOffset = MicroSeconds(5000); // 1*1250 in Microseconds

    // Randomly generate the channel map
    Ptr<UniformRandomVariable> randT = CreateObject<UniformRandomVariable>();
    uint8_t mapSize = 15;
    std::vector<uint8_t> chMap;
    for (uint8_t i = 0; i < mapSize; i++)
    {
        chMap.push_back(randT->GetInteger(0, 36));
    }
    // Remove duplicates and order the vector
    std::sort(chMap.begin(), chMap.end());
    chMap.erase(std::unique(chMap.begin(), chMap.end()), chMap.end());

    uint8_t hop = CreateObject<UniformRandomVariable>()->GetInteger(5, 16);

    // Assign Access address to the link
    BleAccessAddress accessAddress = AssignAccessAddress(advAddr);
    m_scanLinkManager->SetPeerAddress(advAddr);

    // Generate CONNECT_IND and enqueue it
    uint8_t winSize = txWindowSize.GetMicroSeconds() / 1250;
    uint16_t winOffset = txWindowOffset.GetMicroSeconds() / 1250;
    uint64_t chM = 0;
    for (size_t i = 0; i < chMap.size(); i++)
    {
        chM |= 1ULL << chMap[i];
    }

    // Setting other fields of CONNECT_IND
    connectInd.SetInitA(m_address);
    connectInd.SetAdvA(advAddr);
    connectInd.SetAccessAddress(accessAddress);
    connectInd.SetWinSize(winSize);
    connectInd.SetWinOffset(winOffset);
    connectInd.SetChM(chM);
    connectInd.SetHop(hop);
    Ptr<Packet> packet = Create<Packet>();
    packet->AddHeader(connectInd);

    m_scanLinkManager->GetQueue()->Enqueue(Create<QueueItem>(packet));

    // Start connection setup by sending CONNECT_IND
    m_scanLinkManager->StartConnSetup();

    m_scanLinkManager->SetUsedChannels(chMap);
    m_scanLinkManager->SetHopIncrement(hop);

    // Create an associated link
    m_scanLinkManager->SetupLink(accessAddress, connInterval, txWindowOffset, txWindowSize);

    // Add this link manager to the list and release the scanLinkManager
    AddLinkManager(m_scanLinkManager);
    m_scanLinkManager = nullptr;
}

void
BleBBManager::SetupConnection(BleAccessAddress accessAddress,
                              Time connInterval,
                              Time txWindowOffset,
                              Time txWindowSize,
                              std::vector<uint8_t> chMap,
                              uint8_t hop)
{
    NS_LOG_FUNCTION(this << accessAddress);

    m_advLinkManager->SetUsedChannels(chMap);
    m_advLinkManager->SetHopIncrement(hop);

    // Create an associated link
    m_advLinkManager->SetupLink(accessAddress, connInterval, txWindowOffset, txWindowSize);

    // 1. Switch to CONNECTION STATE
    // 2. Prepare the TX Window as Peripheral
    m_advLinkManager->SetupLinkManager(BleLinkManager::LL_PERIPHERAL_ROLE);

    // Add this link manager to the list and release the advLinkManager
    AddLinkManager(m_advLinkManager);
    m_advLinkManager = nullptr;
}

void
BleBBManager::SetupTermination(Mac48Address address, Ptr<Packet> payload)
{
    NS_LOG_FUNCTION(this << address);

    Ptr<BleLinkManager> lm = GetLinkManager(GetAccessAddress(address));
    // Enqueue the LL_TERMINATE_IND PDU
    BleLinkLayerHeader header = BleLinkLayerHeader(DATA_PDU);
    header.SetLLID(BleLinkLayerHeader::LL_CONTROL_PDU);
    payload->AddHeader(header);
    lm->GetQueue()->Enqueue(Create<QueueItem>(payload));
    lm->SetTerminateTimer(true);
}

void
BleBBManager::HandleAdvPdu(Ptr<Packet> payload, BleLinkLayerHeader::BleAdvPduType type)
{
    NS_LOG_FUNCTION(this << type);

    Ptr<BleLinkManager> lm = GetActiveLinkManager();
    switch (type)
    {
    case BleLinkLayerHeader::ADV_IND: {
        NS_ASSERT_MSG(lm == m_scanLinkManager, "Only scanLinkManager can deal with ADV_IND!");

        if (lm->GetState() == BleLinkManager::SCANNING)
        {
            // Record the advertiser's MAC address
            m_gap->AddDiscoverableDevice(payload);
        }
        else if (lm->GetState() == BleLinkManager::INITIATING)
        {
            m_gap->CheckDiscoverableDevice(payload);
        }
        break;
    }
    case BleLinkLayerHeader::CONNECT_IND: {
        NS_ASSERT_MSG(lm == m_advLinkManager, "Only advLinkManager can deal with CONNECT_IND!");

        // Parsing CONNECT_IND payload
        ConnectIndHeader connectInd;
        payload->PeekHeader(connectInd);
        if (connectInd.GetAdvA() != m_address)
        {
            NS_LOG_INFO("Received a CONNECT_IND for device with address =" << connectInd.GetAdvA());
            return;
        }
        Mac48Address initAddr = connectInd.GetInitA();
        // Forward up to GAP to check whether in connectable mode
        if (!m_gap->IsConnectable(initAddr))
        {
            return;
        }

        BleAccessAddress accessAddress = connectInd.GetAccessAddress();
        m_advLinkManager->SetPeerAddress(initAddr);
        m_addressMap.insert(std::pair<Mac48Address, BleAccessAddress>(initAddr, accessAddress));

        Time connInterval = MicroSeconds(connectInd.GetInterval() * 1250);
        Time txWindowOffset = MicroSeconds(connectInd.GetWinOffset() * 1250);
        Time txWindowSize = MicroSeconds(connectInd.GetWinSize() * 1250);
        uint64_t chM = connectInd.GetChM();
        std::vector<uint8_t> chMap;
        for (uint8_t i = 0; i < 37; i++)
        {
            if (chM & (1ULL << i))
            {
                chMap.push_back(i);
            }
        }
        uint8_t hop = connectInd.GetHop();

        SetupConnection(accessAddress, connInterval, txWindowOffset, txWindowSize, chMap, hop);

        break;
    }
    default:
        break;
    }
}

void
BleBBManager::HandleDataPdu(Ptr<Packet> payload, BleLinkLayerHeader::BleDataPduLlid llid)
{
    NS_LOG_FUNCTION(this << llid);

    Ptr<BleLinkManager> lm = GetActiveLinkManager();
    if (llid == BleLinkLayerHeader::LL_DATA_PDU_START)
    {
        m_l2cap->ReceiveData(payload, lm->GetPeerAddress());
    }
    else if (llid == BleLinkLayerHeader::LL_CONTROL_PDU)
    {
        LLTerminateIndHeader LLTerminateInd;
        payload->PeekHeader(LLTerminateInd);
        lm->SetTerminateTimer(true);
        NS_LOG_INFO("Receive an LL_TERMINATE_IND.");
        // m_terminateTrace(LLTerminateInd.GetErrorCode());
    }
}

void
BleBBManager::SetCentralConnSetupCallback(Callback<void, Mac48Address> cb)
{
    NS_LOG_FUNCTION(this);

    m_connSetupCentral = cb;
}

void
BleBBManager::SetPeripheralConnSetupCallback(Callback<void, Mac48Address> cb)
{
    NS_LOG_FUNCTION(this);

    m_connSetupPeripheral = cb;
}

void
BleBBManager::NotifyConnSetupAsCentral(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    if (!m_connSetupCentral.IsNull())
    {
        m_connSetupCentral(address);
    }
}

void
BleBBManager::NotifyConnSetupAsPeripheral(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    if (!m_connSetupPeripheral.IsNull())
    {
        m_connSetupPeripheral(address);
    }
}

} // namespace ns3
