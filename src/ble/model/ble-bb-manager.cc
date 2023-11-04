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
#include "ble-link-controller.h"
#include "ble-net-device.h"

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
            .AddConstructor<BleBBManager>()
            .SetGroupName("Ble")
            .AddAttribute("AdvJitter",
                          "A uniform random variable to cause the initial ADV_IND starting time "
                          "(after simulation time 0) "
                          "to be distributed between 0 and the AdvInterval.",
                          StringValue("ns3::UniformRandomVariable"),
                          MakePointerAccessor(&BleBBManager::m_advJitter),
                          MakePointerChecker<UniformRandomVariable>())
            .AddAttribute("EnableAdvJitter",
                          "If advertising are enabled, whether to jitter the initial send event.",
                          BooleanValue(true),
                          MakeBooleanAccessor(&BleBBManager::m_enableAdvJitter),
                          MakeBooleanChecker())
            .AddAttribute("AdvGeneration",
                          "Whether or not ADV_INDs are generated.",
                          BooleanValue(true),
                          MakeBooleanAccessor(&BleBBManager::m_enableAdvGeneration),
                          MakeBooleanChecker())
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
    m_enableAdvGeneration = false;
}

void
BleBBManager::DoInitialize()
{
    NS_LOG_FUNCTION(this);

    if (m_enableAdvGeneration)
    {
        uint64_t jitterUs =
            m_enableAdvJitter ? static_cast<uint64_t>(m_advJitter->GetInteger(0, 100000)) : 0;
        NS_LOG_DEBUG("Scheduling initial ADV_IND for device " << GetAddress() << " at time "
                                                              << jitterUs << "us");
        Simulator::Schedule(MicroSeconds(jitterUs), &BleBBManager::SetupAdvEvent, this);
    }
    else
    {
        SetupScanEvent();
    }
}

int64_t
BleBBManager::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    uint64_t currentStream = stream;
    m_advJitter->SetStream(currentStream++);
    m_advLinkManager->AssignStreams(currentStream);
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
BleBBManager::SetAddress(Mac48Address address)
{
    m_address = address;
}

Ptr<BleNetDevice>
BleBBManager::GetNetDevice() const
{
    return m_netDevice;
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
    BleAccessAddress accessAddress;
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
    NS_ASSERT_MSG(address == BleAccessAddress::GetBroadcast(),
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
BleBBManager::TryAgain()
{
    SendPacket();
}

void
BleBBManager::SendPacket()
{
    NS_LOG_FUNCTION(this);
    while (!m_netDevice->GetQueue()->IsEmpty())
    {
        NS_LOG_INFO("Queue is not empty");
        Ptr<BleQueueDiscItem> item = m_netDevice->GetQueue()->Dequeue();
        Ptr<Packet> packet = item->GetPacket();
        Mac48Address dest = Mac48Address::ConvertFrom(item->GetAddress());
        if (!LinkExists(dest))
        {
            NS_LOG_ERROR(" No link exists to destination address " << dest);
            return;
        }
        BleAccessAddress accessAddress = GetAccessAddress(dest);
        Ptr<BleLinkManager> activeLinkManager = GetLinkManager(accessAddress);
        activeLinkManager->GetQueue()->Enqueue(Create<QueueItem>(packet));
    } // Queue was not empty
    NS_LOG_INFO("Queue is empty");
}

void
BleBBManager::SetupAdvEvent()
{
    NS_LOG_FUNCTION(this);

    // Generating advertising PDU
    AdvIndHeader advInd;
    advInd.SetAdvA(m_address);
    Ptr<Packet> payload = Create<Packet>();
    payload->AddHeader(advInd);

    // Create and setup the advertising link manager
    m_advLinkManager = CreateObject<BleLinkManager>(); // last adv link manager will dispose
    m_advLinkManager->SetBBManager(this);
    m_advLinkManager->SetupLinkManager(BleLinkManager::LL_PERIPHERAL_ROLE);

    // Enqueue the advertising PDU
    m_advLinkManager->GetQueue()->Enqueue(Create<QueueItem>(payload));
}

void
BleBBManager::SetupScanEvent()
{
    NS_LOG_FUNCTION(this);

    // Create and setup scanning LinkManager
    m_scanLinkManager = CreateObject<BleLinkManager>(); // last scan link manager will dispose
    m_scanLinkManager->SetBBManager(this);
    m_scanLinkManager->SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
}

void
BleBBManager::SetupConnection(Mac48Address advAddr)
{
    NS_LOG_FUNCTION(this << advAddr);

    // Connection parameters
    Time txWindowSize = MicroSeconds(2500);   // 4*1250 in Microseconds
    Time txWindowOffset = MicroSeconds(5000); // 1*1250 in Microseconds
    Time connInterval = MicroSeconds(125000); // 10*1250 in Microseconds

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

    // Generate CONNECT_IND and enqueue it
    uint8_t winSize = txWindowSize.GetMicroSeconds() / 1250;
    uint16_t winOffset = txWindowOffset.GetMicroSeconds() / 1250;
    uint16_t interval = connInterval.GetMicroSeconds() / 1250;
    uint64_t chM = 0;
    for (size_t i = 0; i < chMap.size(); i++)
    {
        chM |= 1ULL << chMap[i];
    }
    ConnectIndHeader connectInd;
    connectInd.SetInitA(m_address);
    connectInd.SetAdvA(m_scanLinkManager->GetPeerAddress());
    connectInd.SetAccessAddress(accessAddress);
    connectInd.SetWinSize(winSize);
    connectInd.SetWinOffset(winOffset);
    connectInd.SetInterval(interval);
    connectInd.SetChM(chM);
    connectInd.SetHop(hop);
    Ptr<Packet> payload = Create<Packet>();
    payload->AddHeader(connectInd);
    m_scanLinkManager->GetQueue()->Enqueue(Create<QueueItem>(payload));

    // Send CONNECT_IND
    Simulator::Schedule(T_IFS,
                        &BleLinkManager::SendAdvPdu,
                        m_scanLinkManager,
                        BleLinkLayerHeader::CONNECT_IND);

    m_scanLinkManager->SetUsedChannels(chMap);
    m_scanLinkManager->SetHopIncrement(hop);

    // Create an associated link
    m_scanLinkManager->SetupLink(accessAddress, connInterval, txWindowOffset, txWindowSize);

    AddLinkManager(m_scanLinkManager);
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
    AddLinkManager(m_advLinkManager);

    // 1. Switch to CONNECTION STATE
    // 2. Prepare the TX Window as Peripheral
    m_advLinkManager->SetupLinkManager(BleLinkManager::LL_PERIPHERAL_ROLE);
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
        // Parsing ADV_IND payload
        AdvIndHeader advInd;
        payload->PeekHeader(advInd);
        Mac48Address advAddr = advInd.GetAdvA();
        if (lm->GetState() == BleLinkManager::SCANNING)
        {
            // Record the advertiser's MAC address
            lm->SetPeerAddress(advAddr);
            // 1. Switch to INITIATING STATE
            // 2. Start scanning until another ADV_IND from the same advertiser is received
            lm->SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
        }
        else if (lm->GetState() == BleLinkManager::INITIATING)
        {
            if (advAddr == lm->GetPeerAddress())
            {
                // If receive another ADV_IND from the same advertisier,
                // 1. Send CONNECT_IND
                // 2. Create a P2P link
                // 3. After TX done, switch to the CONNECTION STATE
                SetupConnection(advAddr);
            }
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
        BleAccessAddress accessAddress = connectInd.GetAccessAddress();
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

    // Ptr<BleLinkManager> lm = GetActiveLinkManager();
}

} // namespace ns3
