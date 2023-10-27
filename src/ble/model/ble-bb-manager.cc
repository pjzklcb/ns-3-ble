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
            .AddAttribute(
                "AdvInterval",
                "Delay between two ADV_INDs",
                TimeValue(MicroSeconds(20000)),
                MakeTimeAccessor(&BleBBManager::GetAdvInterval, &BleBBManager::SetAdvInterval),
                MakeTimeChecker())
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
                "ScanInterval",
                "Delay between two scan windows",
                TimeValue(MicroSeconds(600000)),
                MakeTimeAccessor(&BleBBManager::GetScanInterval, &BleBBManager::SetScanInterval),
                MakeTimeChecker())
            .AddAttribute(
                "ScanWindow",
                "The size of the scan window",
                TimeValue(MicroSeconds(60000)),
                MakeTimeAccessor(&BleBBManager::GetScanWindow, &BleBBManager::SetScanWindow),
                MakeTimeChecker())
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
    m_advDelayJitter = CreateObject<UniformRandomVariable>();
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
    m_advEvent.Cancel();
    m_scanEvent.Cancel();
    m_enableAdvGeneration = false;
}

void
BleBBManager::DoInitialize()
{
    NS_LOG_FUNCTION(this);

    m_advEvent.Cancel();
    if (m_enableAdvGeneration)
    {
        uint64_t jitterUs =
            (m_enableAdvJitter ? static_cast<uint64_t>(m_advJitter->GetValue(0, 1) *
                                                       (GetAdvInterval().GetMicroSeconds()))
                               : 0);
        NS_LOG_DEBUG("Scheduling initial ADV_IND for device " << GetAddress() << " at time "
                                                              << jitterUs << "us");
        m_advEvent =
            Simulator::Schedule(MicroSeconds(jitterUs), &BleBBManager::SetupAdvEvent, this);
    }
    else
    {
        std::vector<uint8_t> chMap = {37, 38, 39};
        uint32_t jitterUs = m_scanDelay->GetInteger() * 1000;
        NS_LOG_DEBUG("Scheduling a scan window for device " << GetAddress() << " at time "
                                                            << jitterUs << "us");
        m_scanEvent =
            Simulator::Schedule(MicroSeconds(jitterUs), &BleBBManager::SetupScanEvent, this, chMap);
    }
}

int64_t
BleBBManager::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    uint64_t currentStream = stream;
    m_advJitter->SetStream(currentStream++);
    m_advDelayJitter->SetStream(currentStream);
    return 2;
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
    NS_LOG_FUNCTION(this);
    return GetPhy()->GetState();
}

Ptr<BlePhy>
BleBBManager::GetPhy() const
{
    NS_LOG_FUNCTION(this);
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
BleBBManager::SetAdvInterval(Time interval)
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
BleBBManager::GetAdvInterval() const
{
    NS_LOG_FUNCTION(this);
    return m_advInterval;
}

void
BleBBManager::SetScanInterval(Time interval)
{
    NS_LOG_FUNCTION(this << interval);
    m_scanInterval = interval;
}

Time
BleBBManager::GetScanInterval() const
{
    NS_LOG_FUNCTION(this);
    return m_scanInterval;
}

void
BleBBManager::SetScanWindow(Time window)
{
    NS_LOG_FUNCTION(this << window);
    m_scanWindow = window;
}

Time
BleBBManager::GetScanWindow() const
{
    return m_scanWindow;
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

/******************************
 * END OF GETTERS AND SETTERS *
 ******************************/
void
BleBBManager::AssignAccessAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    BleAccessAddress accessAddress;
    while (accessAddress == BleAccessAddress::GetBroadcast())
    {
        accessAddress = BleAccessAddress::Allocate();
    }
    m_addressMap.insert(std::pair<Mac48Address, BleAccessAddress>(address, accessAddress));
}

BleAccessAddress
BleBBManager::GetAccessAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    NS_ASSERT(LinkExists(address));
    return m_addressMap.find(address)->second;
}

void
BleBBManager::AddLinkManager(Ptr<BleLinkManager> linkManager)
{
    NS_LOG_FUNCTION(this << linkManager);
    NS_ASSERT(linkManager->GetAssociatedLink());
    if (!linkManager->GetAssociatedLink()->GetMaster())
    {
        // Link has no master set, this BBManager becomes master
        linkManager->GetAssociatedLink()->SetMaster(Ptr<BleBBManager>(this));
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

Ptr<BleLink>
BleBBManager::CreateLinkScheduled(Ptr<BleBBManager> otherBBManager,
                                  BleLinkManager::Role myRole,
                                  bool scheduled,
                                  uint32_t nbTxWindowOffset,
                                  uint32_t nbConnectionInterval)
{
    NS_LOG_FUNCTION(this);

    // Create a link manager and let the link manager
    // set up the link
    Ptr<BleLinkManager> myLinkManager = CreateObject<BleLinkManager>();
    Ptr<BleLinkManager> otherLinkManager = CreateObject<BleLinkManager>();

    NS_ASSERT(myLinkManager->GetQueue());

    myLinkManager->SetBBManager(Ptr<BleBBManager>(this));
    otherLinkManager->SetBBManager(otherBBManager);

    Ptr<UniformRandomVariable> randT = CreateObject<UniformRandomVariable>();
    int mapSize = 15;
    std::vector<uint8_t> chmap;
    for (int i = 0; i < mapSize; i++)
    {
        chmap.push_back(randT->GetInteger(0, 36));
    }
    // std::vector<uint8_t> chmap = {1,4,7,9,11};
    uint8_t hopIncr = 2;

    myLinkManager->SetUsedChannels((chmap));
    otherLinkManager->SetUsedChannels((chmap));
    myLinkManager->SetHopIncrement(hopIncr);
    otherLinkManager->SetHopIncrement(hopIncr);

    myLinkManager->SetupLink(myRole,
                             otherLinkManager,
                             scheduled,
                             nbTxWindowOffset,
                             nbConnectionInterval);

    this->AddLinkManager(myLinkManager);
    otherBBManager->AddLinkManager(otherLinkManager);

    return myLinkManager->GetAssociatedLink();
}

Ptr<BleLink>
BleBBManager::CreateLink(Ptr<BleBBManager> otherBBManager, BleLinkManager::Role myRole)
{
    NS_LOG_FUNCTION(this);

    // Create a link manager and let the link manager
    // set up the link
    Ptr<BleLinkManager> myLinkManager = CreateObject<BleLinkManager>();
    Ptr<BleLinkManager> otherLinkManager = CreateObject<BleLinkManager>();

    NS_ASSERT(myLinkManager->GetQueue());

    myLinkManager->SetBBManager(Ptr<BleBBManager>(this));
    otherLinkManager->SetBBManager(otherBBManager);

    Ptr<UniformRandomVariable> randT = CreateObject<UniformRandomVariable>();
    int mapSize = 15;
    std::vector<uint8_t> chmap;
    for (int i = 0; i < mapSize; i++)
    {
        chmap.push_back(randT->GetInteger(1, 37));
    }
    // std::vector<uint8_t> chmap = {1,4,7,9,11};
    uint8_t hopIncr = 2;

    myLinkManager->SetUsedChannels((chmap));
    otherLinkManager->SetUsedChannels((chmap));
    myLinkManager->SetHopIncrement(hopIncr);
    otherLinkManager->SetHopIncrement(hopIncr);

    myLinkManager->SetupLink(myRole, otherLinkManager, false, 0, 0);

    this->AddLinkManager(myLinkManager);
    otherBBManager->AddLinkManager(otherLinkManager);

    return myLinkManager->GetAssociatedLink();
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
    HandlePacket();
}

void
BleBBManager::HandlePacket()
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
        activeLinkManager->GetQueue()->Enqueue(item);
    } // Queue was not empty
    NS_LOG_INFO("Queue is empty");
}

void
BleBBManager::SetupAdvEvent()
{
    NS_LOG_FUNCTION(this);

    // Generating advertising PDU
    uint8_t buffer[6];
    GetAddress().CopyTo(buffer);
    std::reverse(std::begin(buffer), std::end(buffer));
    uint8_t flags[3] = {0x02, 0x01, 0x1a};
    uint8_t txTempLevel[3] = {0x02, 0x0a, 0x07};
    uint8_t data[12];
    std::copy(buffer, buffer + 6, data);
    std::copy(flags, flags + 3, data + 6);
    std::copy(txTempLevel, txTempLevel + 3, data + 9);
    Ptr<Packet> packet = Create<Packet>(data, 12);

    // Create and setup the advertising link manager
    Ptr<BleLinkManager> advLinkManager = CreateObject<BleLinkManager>();
    advLinkManager->SetBBManager(this);
    advLinkManager->SetupLinkManager(BleLinkManager::LL_PERIPHERAL_ROLE);
    NS_ASSERT_MSG(!GetActiveLinkManager(),
                  "The device is under control of some other link managers!");
    SetActiveLinkManager(advLinkManager);

    // Enqueue the advertising PDU
    Ptr<BleQueueDiscItem> item = Create<BleQueueDiscItem>(packet, BleAccessAddress::GetBroadcast());
    advLinkManager->GetQueue()->Enqueue(item);

    // Schedule the next advertising event
    Time advDelay = MicroSeconds(m_advDelayJitter->GetInteger(0, 10000)); // 0 to 10 ms random delay
    m_advEvent = Simulator::Schedule(m_advInterval + advDelay, &BleBBManager::SetupAdvEvent, this);
    NS_LOG_INFO("Next advertising event is scheduled in: " << m_advInterval + advDelay);
}

void
BleBBManager::SetupScanEvent(std::vector<uint8_t> chMap)
{
    NS_LOG_FUNCTION(this);

    // Creating and setup scanning LinkManager
    Ptr<BleLinkManager> scanLinkManager = CreateObject<BleLinkManager>();
    scanLinkManager->SetBBManager(this);
    scanLinkManager->SetAttribute("ScanWindow", TimeValue(m_scanWindow));
    scanLinkManager->SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
    NS_ASSERT_MSG(!GetActiveLinkManager(),
                  "The device is under control of some other link managers!");
    SetActiveLinkManager(scanLinkManager);

    // Set PHY channel
    uint8_t ch = chMap.at(0);
    GetPhy()->SetChannelIndex(ch);
    chMap.erase(chMap.begin());
    if (!chMap.size())
    {
        chMap = {37, 38, 39};
    }

    GetLinkController()->PrepareForReception(scanLinkManager);

    // Schedule the next advertising event
    m_scanEvent = Simulator::Schedule(m_scanInterval, &BleBBManager::SetupScanEvent, this, chMap);
    NS_LOG_INFO("Next scan window is scheduled in: " << m_scanInterval);
}

} // namespace ns3
