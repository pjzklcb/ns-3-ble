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
                TimeValue(MicroSeconds(100000)),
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
                          MakeBooleanAccessor(&BleBBManager::SetAdvGeneration),
                          MakeBooleanChecker());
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
        m_advEvent = Simulator::Schedule(MicroSeconds(jitterUs), &BleBBManager::SendAdvInd, this);
    }
}

void
BleBBManager::SetAdvGeneration(bool enable)
{
    NS_LOG_FUNCTION(this << enable);

    if (!enable)
    {
        m_advEvent.Cancel();
    }
    else if (!m_enableAdvGeneration)
    {
        m_advEvent = Simulator::ScheduleNow(&BleBBManager::SendAdvInd, this);
    }
    m_enableAdvGeneration = enable;
}

Time
BleBBManager::GetAdvInterval() const
{
    NS_LOG_FUNCTION(this);
    return m_advInterval;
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

int64_t
BleBBManager::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    m_advJitter->SetStream(stream);
    return 1;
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
    return GetNetDevice()->GetPhy();
}

Ptr<DropTailQueue<BleQueueDiscItem>>
BleBBManager::GetQueue() const
{
    NS_LOG_FUNCTION(this);
    return GetNetDevice()->GetQueue();
}

Ptr<BleLinkController>
BleBBManager::GetLinkController() const
{
    NS_LOG_FUNCTION(this);
    return GetNetDevice()->GetLinkController();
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
BleBBManager::CreateLinkScheduledMultipleNodes(std::list<Ptr<BleBBManager>> otherBBManagers,
                                               bool scheduled,
                                               uint32_t nbTxWindowOffset,
                                               uint32_t nbConnectionInterval,
                                               bool collAvoid)
{
    NS_LOG_FUNCTION(this);
    // Channel map setup

    // Multiple nodes ==> advertising channels 37, 38, 39
    std::vector<uint8_t> chmap;
    for (int i = 37; i < 40; i++)
    {
        chmap.push_back(i);
    }
    uint8_t hopIncr = 1;

    // Manage my LinkManager
    Ptr<BleLinkManager> myLinkManager = CreateObject<BleLinkManager>();
    NS_ASSERT(myLinkManager->GetQueue());

    myLinkManager->SetBBManager(Ptr<BleBBManager>(this));
    myLinkManager->SetUsedChannels((chmap));
    myLinkManager->SetHopIncrement(hopIncr);

    std::vector<Ptr<BleLinkManager>> otherLinkManagers;
    // Manage the other LinkManagers
    for (auto bbm : otherBBManagers)
    {
        Ptr<BleLinkManager> otherLinkManager = CreateObject<BleLinkManager>();
        otherLinkManager->SetBBManager(bbm);
        otherLinkManager->SetUsedChannels((chmap));
        otherLinkManager->SetHopIncrement(hopIncr);
        otherLinkManagers.push_back(otherLinkManager);
    }

    myLinkManager->SetupLink(otherLinkManagers,
                             scheduled,
                             nbTxWindowOffset,
                             nbConnectionInterval,
                             collAvoid);

    this->AddLinkManager(myLinkManager);
    uint32_t it = 0;
    for (auto bbm : otherBBManagers)
    {
        bbm->AddLinkManager(otherLinkManagers.at(it));
        it++;
    }
    return myLinkManager->GetAssociatedLink();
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
BleBBManager::LinkManagerExists(Ptr<BleLinkManager> linkManager)
{
    NS_LOG_FUNCTION(this);
    std::list<Ptr<BleLinkManager>>::iterator it;
    for (it = m_linkManagers.begin(); it != m_linkManagers.end(); ++it)
    {
        if (*it == linkManager)
        {
            return true;
        }
    }
    return false;
}

bool
BleBBManager::LinkExists(Ptr<BleLink> link)
{
    NS_LOG_FUNCTION(this);
    std::list<Ptr<BleLinkManager>>::iterator it;
    for (it = m_linkManagers.begin(); it != m_linkManagers.end(); ++it)
    {
        Ptr<BleLinkManager> lm = *it;
        NS_ASSERT(lm->GetAssociatedLink());
        NS_ASSERT(link);
        if (lm->GetAssociatedLink() == link)
        {
            return true;
        }
    }
    return false;
}

bool
BleBBManager::LinkExists(BleAccessAddress address)
{
    NS_LOG_FUNCTION(this);
    std::list<Ptr<BleLinkManager>>::iterator it;
    for (it = m_linkManagers.begin(); it != m_linkManagers.end(); ++it)
    {
        std::list<Ptr<BleBBManager>>::iterator it2;
        Ptr<BleLinkManager> lm = *it;
        Ptr<BleLink> temp = lm->GetAssociatedLink();
        if (temp->GetLinkType() == BleLink::LinkType::BROADCAST &&
            address == BleAccessAddress::GetBroadcast())
            return true;
        std::list<Ptr<BleBBManager>> all_devices = temp->GetLinkedDevices();
        for (it2 = all_devices.begin(); it2 != all_devices.end(); ++it2)
        {
            Ptr<BleBBManager> bbm = *it2;
            Ptr<BleNetDevice> nd = bbm->GetNetDevice();
            if (nd->GetAddress() == address.ConvertTo() &&
                temp->GetLinkType() != BleLink::LinkType::BROADCAST)
            {
                return true;
            }
        }
    }
    return false;
}

Ptr<BleLinkManager>
BleBBManager::GetLinkManager(BleAccessAddress address) const
{
    NS_LOG_FUNCTION(this);
    for (auto& lm : m_linkManagers)
    {
        std::list<Ptr<BleBBManager>>::iterator it2;
        Ptr<BleLink> temp = lm->GetAssociatedLink();
        if (temp->GetLinkType() == BleLink::LinkType::BROADCAST &&
            address == BleAccessAddress::GetBroadcast())
            return lm;
        std::list<Ptr<BleBBManager>> all_devices = temp->GetLinkedDevices();
        for (it2 = all_devices.begin(); it2 != all_devices.end(); ++it2)
        {
            Ptr<BleBBManager> bbm = *it2;
            Ptr<BleNetDevice> nd = bbm->GetNetDevice();
            if (nd->GetAddress() == address.ConvertTo() &&
                temp->GetLinkType() != BleLink::LinkType::BROADCAST)
            {
                return lm;
            }
        }
    }
    NS_LOG_WARN("There is no link to a device with address " << address);
    Ptr<BleLinkManager> lm = CreateObject<BleLinkManager>();
    return lm;
}

Ptr<BleLink>
BleBBManager::GetLink(BleAccessAddress address) const
{
    NS_LOG_FUNCTION(this);
    for (auto& lm : m_linkManagers)
    {
        std::list<Ptr<BleBBManager>>::iterator it2;
        Ptr<BleLink> temp = lm->GetAssociatedLink();
        if (temp->GetLinkType() == BleLink::LinkType::BROADCAST &&
            address == BleAccessAddress::GetBroadcast())
            return temp;
        std::list<Ptr<BleBBManager>> all_devices = temp->GetLinkedDevices();
        for (it2 = all_devices.begin(); it2 != all_devices.end(); ++it2)
        {
            Ptr<BleBBManager> bbm = *it2;
            NS_ASSERT(bbm);
            Ptr<BleNetDevice> nd = bbm->GetNetDevice();
            NS_ASSERT(nd);
            if (nd->GetAddress() == address.ConvertTo() &&
                temp->GetLinkType() != BleLink::LinkType::BROADCAST)
            {
                return temp;
            }
        }
    }
    NS_LOG_WARN("There is no link to a device with address " << address);
    Ptr<BleLink> link = CreateObject<BleLink>();
    return link;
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
    while (!GetNetDevice()->GetQueue()->IsEmpty())
    {
        NS_LOG_INFO("Queue is not empty");
        Ptr<BleQueueDiscItem> item = GetNetDevice()->GetQueue()->Dequeue();
        Ptr<Packet> packet = item->GetPacket();
        BleAccessAddress accessAddress = BleAccessAddress::GetBroadcast();

        NS_LOG_INFO("Destination addr of current packet: " << accessAddress);
        bool linkExists = LinkExists(accessAddress);
        if (!linkExists)
        {
            NS_LOG_ERROR(" No link exists to destination address " << accessAddress);
            // (if time allows: implement:) setup a link to the destination address
            NS_ASSERT(linkExists);
        }
        else
        {
            NS_LOG_INFO(" Link to destination of current packet exists ");
            Ptr<BleLinkManager> activeLinkManager = GetLinkManager(accessAddress);
            activeLinkManager->GetQueue()->Enqueue(item);
        }
    } // Queue was not empty
    NS_LOG_INFO("Queue is empty");
}

void
BleBBManager::SendAdvInd()
{
    NS_LOG_FUNCTION(this);

    // Creating advertising LinkManager
    Ptr<BleLinkManager> advLinkManager;
    if (LinkExists(BleAccessAddress::GetBroadcast()))
    {
        advLinkManager = GetLinkManager(BleAccessAddress::GetBroadcast());
    }
    else
    {
        Ptr<BleLink> advLink = CreateObject<BleLink>();
        advLink->SetLinkType(BleLink::BROADCAST);

        advLinkManager = CreateObject<BleLinkManager>();
        advLinkManager->SetAssociatedLink(advLink);

        advLinkManager->SetBBManager(this);
        AddLinkManager(advLinkManager);
    }

    uint8_t buffer[6];
    GetAddress().CopyTo(buffer);
    uint8_t flags[3] = {0x02, 0x01, 0x1a};
    uint8_t txTempLevel[3] = {0x02, 0xa0, 0x07};
    uint8_t data[12];
    std::copy(buffer, buffer + 6, data);
    std::copy(flags, flags + 3, data + 6);
    std::copy(txTempLevel, txTempLevel + 3, data + 9);
    Ptr<Packet> packet = Create<Packet>(data, 12);

    Ptr<BleQueueDiscItem> item = Create<BleQueueDiscItem>(packet, BleAccessAddress::GetBroadcast());
    advLinkManager->GetQueue()->Enqueue(item);

    advLinkManager->SendAdvPdu();

    Time advDelay = MilliSeconds(10);
    m_advEvent = Simulator::Schedule(m_advInterval + advDelay, &BleBBManager::SendAdvInd, this);
}

} // namespace ns3
