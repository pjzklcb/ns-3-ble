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

#include "ble-link-manager.h"

#include "ble-bb-manager.h"
#include "ble-link-controller.h"
#include "ble-link-layer-header.h"
#include "ble-net-device.h"

#include "ns3/log.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/string.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleLinkManager");

NS_OBJECT_ENSURE_REGISTERED(BleLinkManager);

TypeId
BleLinkManager::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BleLinkManager")
            .SetParent<Object>()
            .SetGroupName("Ble")
            .AddConstructor<BleLinkManager>()
            .AddAttribute(
                "AdvInterval",
                "Delay between two ADV_INDs",
                TimeValue(MicroSeconds(20000)),
                MakeTimeAccessor(&BleLinkManager::GetAdvInterval, &BleLinkManager::SetAdvInterval),
                MakeTimeChecker())
            .AddAttribute("AdvDelay",
                          "Random delay between two advertising windows (in us)",
                          StringValue("ns3::UniformRandomVariable[Min=0|Max=10000]"),
                          MakePointerAccessor(&BleLinkManager::m_advDelayJitter),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute("ScanInterval",
                          "Delay between two scan windows",
                          TimeValue(MicroSeconds(600000)),
                          MakeTimeAccessor(&BleLinkManager::GetScanInterval,
                                           &BleLinkManager::SetScanInterval),
                          MakeTimeChecker())
            .AddAttribute(
                "ScanWindow",
                "The size of the scan window",
                TimeValue(MicroSeconds(60000)),
                MakeTimeAccessor(&BleLinkManager::GetScanWindow, &BleLinkManager::SetScanWindow),
                MakeTimeChecker());
    return tid;
}

BleLinkManager::BleLinkManager()
    : m_state(STANDBY),
      m_expectedRole(STANDBY_ROLE),
      m_advChMap({37, 38, 39}),
      m_firstTxWindowDone(false),
      m_nextExpectedSeqNum(0),
      m_seqNum(0),
      m_peerHasMoreData(0),
      m_onePacketSend(false),
      m_keepAliveActive(true),
      m_lastUnmappedChannelIndex(0),
      m_hopIncrement(1)
{
    NS_LOG_FUNCTION(this);

    Ptr<DropTailQueue<QueueItem>> buffer = Create<DropTailQueue<QueueItem>>();
    buffer->SetMaxSize(QueueSize(QUEUE_SIZE_PACKETS));
    m_queue = buffer;
}

BleLinkManager::~BleLinkManager()
{
    NS_LOG_FUNCTION(this);
}

void
BleLinkManager::DoDispose()
{
    NS_LOG_FUNCTION(this);

    m_queue = nullptr;
    m_currentPdu = nullptr;
    if (m_associatedLink)
    {
        m_associatedLink->Dispose();
        m_associatedLink = nullptr;
    }
    m_advStart.Cancel();
    m_advEnd.Cancel();
    m_advSubEvent.Cancel();
    m_scanEnd.Cancel();
    m_scanEnd.Cancel();
}

void
BleLinkManager::SetState(BleLinkManager::State state)
{
    NS_LOG_FUNCTION(this);
    m_state = state;
}

BleLinkManager::State
BleLinkManager::GetState() const
{
    NS_LOG_FUNCTION(this);
    return m_state;
}

bool
BleLinkManager::IsConnected() const
{
    NS_LOG_FUNCTION(this);
    return (GetState() == SLAVE || GetState() == MASTER);
}

void
BleLinkManager::NextState()
{
    NS_LOG_FUNCTION(this);

    BleLinkManager::State nextState = STANDBY;
    switch (m_state)
    {
    case STANDBY: // Next state can be STANDBY, ADVERTISING or SCANNING
        switch (m_expectedRole)
        {
        case LL_PERIPHERAL_ROLE:
            nextState = ADVERTISING;
            break;
        case LL_CENTRAL_ROLE:
            nextState = SCANNING;
            break;
        default:
            nextState = STANDBY;
            break;
        }
        break;
    case ADVERTISING: // Next state can be STANDBY, ADVERTISING or SLAVE
        switch (m_expectedRole)
        {
        case LL_PERIPHERAL_ROLE:
            nextState = SLAVE;
            break;
        case LL_CENTRAL_ROLE:
            nextState = STANDBY;
            break;
        default:
            nextState = ADVERTISING;
            break;
        }
        break;

    case SCANNING: // Next state can be STANDBY, INITIATING or SCANNING
        switch (m_expectedRole)
        {
        case LL_PERIPHERAL_ROLE:
            nextState = STANDBY;
            break;
        case LL_CENTRAL_ROLE:
            nextState = INITIATING;
            break;
        default:
            nextState = SCANNING;
            break;
        }
        break;

    case INITIATING: // Next state can be STANDBY, INITIATING or MASTER
        switch (m_expectedRole)
        {
        case LL_PERIPHERAL_ROLE:
            nextState = STANDBY;
            break;
        case LL_CENTRAL_ROLE:
            nextState = MASTER;
            break;
        default:
            nextState = INITIATING;
            break;
        }
        break;

    case MASTER: // Next state can be STANDBY or MASTER
        switch (m_expectedRole)
        {
        case LL_PERIPHERAL_ROLE:
            nextState = STANDBY;
            break;
        case LL_CENTRAL_ROLE:
            nextState = MASTER;
            break;
        default:
            nextState = MASTER;
            break;
        }
        break;
    default:
        nextState = STANDBY;
        break;
    }
    NS_LOG_INFO("Change Link Layer state from " << m_state << " to " << nextState << ".");
    SetState(nextState);
}

int64_t
BleLinkManager::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    m_advDelayJitter->SetStream(stream);
    return 1;
}

/*********************
 * GETTERS & SETTERS *
 *********************/

uint8_t
BleLinkManager::GetCurrentChannelIndex() const
{
    NS_LOG_FUNCTION(this);
    return m_dataChannelIndex;
}

void
BleLinkManager::SetAssociatedLink(Ptr<BleLink> link)
{
    NS_LOG_FUNCTION(this);
    m_associatedLink = link;
}

Ptr<BleLink>
BleLinkManager::GetAssociatedLink() const
{
    return m_associatedLink;
}

Time
BleLinkManager::GetLastTimeConnectionEstablished() const
{
    return m_lastTimeConnectionEstablished;
}

void
BleLinkManager::SetLastTimeConnectionEstablished(Time lasttime)
{
    NS_LOG_FUNCTION(this);
    m_lastTimeConnectionEstablished = lasttime;
    m_firstTxWindowDone = false;
}

Time
BleLinkManager::GetLastTxWindowTime() const
{
    return m_lastTxWindowTime;
}

void
BleLinkManager::SetLastTxWindowTime(Time lasttime)
{
    NS_LOG_FUNCTION(this);
    m_lastTxWindowTime = lasttime;
    m_firstTxWindowDone = true;
}

void
BleLinkManager::SetPeerHasMoreData(bool md)
{
    NS_LOG_FUNCTION(this << md);
    m_peerHasMoreData = md;
}

bool
BleLinkManager::GetPeerHasMoreData() const
{
    return m_peerHasMoreData;
}

Ptr<DropTailQueue<QueueItem>>
BleLinkManager::GetQueue() const
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT(m_queue);
    return m_queue;
}

void
BleLinkManager::SetBBManager(Ptr<BleBBManager> bbm)
{
    NS_LOG_FUNCTION(this);
    m_bbManager = bbm;
}

Ptr<BleBBManager>
BleLinkManager::GetBBManager() const
{
    return m_bbManager;
}

Ptr<BlePhyChannelPdu>
BleLinkManager::GetCurrentPdu() const
{
    return m_currentPdu;
}

void
BleLinkManager::SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu)
{
    NS_LOG_FUNCTION(this);
    m_currentPdu = pdu;
}

void
BleLinkManager::SetKeepAliveActive(bool keepAliveActive)
{
    m_keepAliveActive = keepAliveActive;
}

void
BleLinkManager::SetNESN(bool nesn)
{
    NS_LOG_FUNCTION(this);
    m_nextExpectedSeqNum = nesn;
}

void
BleLinkManager::SetSN(bool sn)
{
    m_seqNum = sn;
}

void
BleLinkManager::SetHopIncrement(uint8_t hopIncrement)
{
    NS_LOG_FUNCTION(this);
    m_hopIncrement = hopIncrement;
}

void
BleLinkManager::SetMyLastMD(bool md)
{
    m_lastMD = md;
}

bool
BleLinkManager::GetMyLastMD() const
{
    return m_lastMD;
}

void
BleLinkManager::SetAdvInterval(Time interval)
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
BleLinkManager::GetAdvInterval() const
{
    NS_LOG_FUNCTION(this);
    return m_advInterval;
}

void
BleLinkManager::SetScanInterval(Time interval)
{
    NS_LOG_FUNCTION(this << interval);
    m_scanInterval = interval;
}

Time
BleLinkManager::GetScanInterval() const
{
    NS_LOG_FUNCTION(this);
    return m_scanInterval;
}

void
BleLinkManager::SetScanWindow(Time window)
{
    NS_LOG_FUNCTION(this << window);
    m_scanWindow = window;
}

Time
BleLinkManager::GetScanWindow() const
{
    return m_scanWindow;
}

void
BleLinkManager::SetPeerAddress(Mac48Address address)
{
    m_peerAddress = address;
}

Mac48Address
BleLinkManager::GetPeerAddress() const
{
    return m_peerAddress;
}

/****************************
 * END OF GETTERS & SETTERS *
 ***************************/

void
BleLinkManager::SetupLink(BleAccessAddress accessAddress,
                          Time connInterval,
                          Time txWindowOffset,
                          Time txWindowSize)
{
    NS_LOG_FUNCTION(this);

    Ptr<BleLink> link = CreateObject<BleLink>();
    SetAssociatedLink(link);
    link->SetLinkType(BleLink::LinkType::POINT_TO_POINT_LINK);

    if (m_expectedRole == LL_PERIPHERAL_ROLE)
    {
        link->AddSlave(m_bbManager);
    }
    else if (m_expectedRole == LL_CENTRAL_ROLE)
    {
        link->SetMaster(m_bbManager);
    }

    link->SetChannel(m_bbManager->GetLinkController()->GetChannelBasedOnChannelIndex(0));

    link->SetAccessAddress(accessAddress);
    link->SetConnInterval(connInterval);
    link->SetTxWindowOffset(txWindowOffset);
    link->SetTxWindowSize(txWindowSize);

    NS_LOG_INFO("For link " << link << ", Access address = " << accessAddress << ", connInterval = "
                            << connInterval << ", txWindowOffset = " << txWindowOffset
                            << ", WindowSize = " << txWindowSize);
}

void
BleLinkManager::SetupLinkManager(BleLinkManager::Role role)
{
    NS_LOG_FUNCTION(this << role);
    m_expectedRole = role;
    NextState();

    if (m_state == ADVERTISING)
    {
        Simulator::ScheduleNow(&BleLinkManager::StartAdvEvent, this);
    }
    else if (m_state == SCANNING || m_state == INITIATING)
    {
        Simulator::ScheduleNow(&BleLinkManager::StartScanWindow, this);
    }
    else if (IsConnected())
    {
        Simulator::ScheduleNow(&BleLinkManager::PrepareNextTxWindow, this);
        m_bbManager->SetActiveLinkManager(nullptr);
    }
}

void
BleLinkManager::StartAdvEvent()
{
    NS_LOG_FUNCTION(this);

    // Schedule the next advertising event
    Time advDelay = MicroSeconds(m_advDelayJitter->GetInteger()); // 0 to 10 ms random delay
    m_advStart =
        Simulator::Schedule(m_advInterval + advDelay, &BleLinkManager::StartAdvEvent, this);
    NS_LOG_INFO("Next advertising event is scheduled in: " << m_advInterval + advDelay);

    if (!m_bbManager->GetActiveLinkManager())
    {
        m_bbManager->SetActiveLinkManager(this);
    }
    else if (m_bbManager->GetActiveLinkManager() != this &&
             m_bbManager->GetActiveLinkManager()->GetState() != SCANNING)
    {
        NS_LOG_WARN("Device is under control of some other link managers.");
        return;
    }

    NS_LOG_INFO("Start an advertising event.");
    // Reset the advertising channels
    m_advChMap = {37, 38, 39};

    // Schedule the advertising subevent
    m_advSubEvent = Simulator::ScheduleNow(&BleLinkManager::StartAdvSubEvent, this);
}

void
BleLinkManager::StartAdvSubEvent()
{
    NS_LOG_FUNCTION(this);
    // Set phy in standby mode after the RX of previous subevent is done,
    m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);

    // Set PHY channel in random order
    uint8_t idx = CreateObject<UniformRandomVariable>()->GetInteger(0, m_advChMap.size() - 1);
    uint8_t ch = m_advChMap.at(idx);
    m_advChMap.erase(m_advChMap.begin() + idx);
    m_bbManager->GetPhy()->SetChannelIndex(ch);

    SendAdvPdu(BleLinkLayerHeader::ADV_IND);
}

void
BleLinkManager::EndAdvEvent()
{
    NS_LOG_FUNCTION(this);

    NS_LOG_INFO("End of an advertising event. "
                << "My Role = " << m_expectedRole << ", my state =" << m_state);
    // Set phy in standby mode after current RX event is done,
    // Deactive advertising link manager in BBM
    m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
    m_bbManager->SetActiveLinkManager(nullptr);
}

void
BleLinkManager::SendAdvPdu(BleLinkLayerHeader::BleAdvPduType type)
{
    NS_LOG_FUNCTION(this << type);

    NS_ASSERT_MSG(!m_queue->IsEmpty(), "Queue is empty. No advertising PDU need to be sent!");

    Ptr<Packet> payload;
    if (type == BleLinkLayerHeader::ADV_IND)
    {
        // ADV_IND keeps sending until a new ADV_IND is enqueued
        Ptr<const QueueItem> item = m_queue->Peek();
        payload = item->GetPacket();
    }
    else
    {
        Ptr<QueueItem> item = m_queue->Dequeue();
        payload = item->GetPacket();
    }

    BleLinkLayerHeader header;
    header = BleLinkLayerHeader(ADVERTISING_PDU);
    header.SetPduType(type);
    header.SetLength(payload->GetSize());
    SetCurrentPdu(Create<BlePhyChannelPdu>(payload, header));

    NS_LOG_INFO("Start transmitting an advertising PDU with type "
                << type << " at channel = " << int(m_bbManager->GetPhy()->GetChannelIndex()));
    Simulator::ScheduleNow(&BleLinkController::SendAirInterfacePacket,
                           m_bbManager->GetLinkController(),
                           this);
}

void
BleLinkManager::StartScanWindow()
{
    NS_LOG_FUNCTION(this);

    // Schedule the next scan window
    m_scanStart = Simulator::Schedule(m_scanInterval, &BleLinkManager::StartScanWindow, this);
    NS_LOG_INFO("Next scan window is scheduled in: " << m_scanInterval);

    if (!m_bbManager->GetActiveLinkManager())
    {
        m_bbManager->SetActiveLinkManager(this);
    }
    else if (m_bbManager->GetActiveLinkManager() != this)
    {
        NS_LOG_WARN("Device is under control of some other link managers.");
        return;
    }

    // Set PHY channel
    uint8_t ch = m_advChMap.at(0);
    m_bbManager->GetPhy()->SetChannelIndex(ch);
    m_advChMap.erase(m_advChMap.begin());
    if (!m_advChMap.size())
    {
        m_advChMap = {37, 38, 39}; // Reset the advertising channel
    }

    NS_LOG_INFO("Start a scan window with STATE = " << m_state << " at channel = " << int(ch));
    m_bbManager->GetLinkController()->PrepareForReception(this);

    // Schedule the end of the current scan window
    NS_LOG_INFO("The scan window will end at " << (Simulator::Now() + m_scanWindow).GetSeconds()
                                               << "s");
    m_scanEnd = Simulator::Schedule(m_scanWindow, &BleLinkManager::EndScanWindow, this);
}

void
BleLinkManager::EndScanWindow()
{
    NS_LOG_FUNCTION(this);

    NS_LOG_INFO("End of the current scan window. "
                << "My Role = " << m_expectedRole << ", my state =" << m_state);
    // Set phy in standby mode after current RX event is done,
    // Deactive scan link manager in BBM
    m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
    m_bbManager->SetActiveLinkManager(nullptr);
}

void
BleLinkManager::StartConnEvent()
{
    Simulator::Schedule(MicroSeconds(T_IFS),
                        &BleLinkManager::SendAdvPdu,
                        this,
                        BleLinkLayerHeader::CONNECT_IND);
}

void
BleLinkManager::HandleTxDone()
{
    NS_LOG_FUNCTION(this);

    SetCurrentPdu(nullptr);

    if (m_state == ADVERTISING)
    {
        // Listen for the possible CONNECT_IND
        Simulator::Schedule(MicroSeconds(T_IFS),
                            &BleLinkController::PrepareForReception,
                            m_bbManager->GetLinkController(),
                            this);

        Time advSubInterval = MicroSeconds(300);
        if (m_advChMap.size())
        {
            m_advSubEvent = Simulator::Schedule(MicroSeconds(T_IFS) + advSubInterval,
                                                &BleLinkManager::StartAdvSubEvent,
                                                this);
        }
        else
        {
            // End the advertising event once ADV_IND is sent on each primary advertising channel
            m_advEnd = Simulator::Schedule(MicroSeconds(T_IFS) + advSubInterval,
                                           &BleLinkManager::EndAdvEvent,
                                           this);
        }
    }
    else if (m_state == INITIATING)
    {
        // Switch to CONNECTION STATE and prepare TX Window as Central
        SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
    }
    else if (IsConnected())
    {
        Time currentTime = Simulator::Now();
        if (IsInsideLastTxWindow(currentTime) && GetPeerHasMoreData())
        {
            Simulator::Schedule(MicroSeconds(T_IFS),
                                &BleLinkController::PrepareForReception,
                                m_bbManager->GetLinkController(),
                                this);
        }
        else
        {
            m_bbManager->SetActiveLinkManager(nullptr);
        }
    }
}

void
BleLinkManager::ReceivePdu(Ptr<Packet> pdu)
{
    NS_LOG_FUNCTION(this << pdu);

    BleLinkLayerHeader llHeader = BleLinkLayerHeader(ADVERTISING_PDU);
    pdu->PeekHeader(llHeader);
    Ptr<Packet> payload = pdu->Copy();
    payload->RemoveHeader(llHeader);

    if (!GetAssociatedLink())
    {
        switch (llHeader.GetPduType())
        {
        case BleLinkLayerHeader::ADV_IND:
            if (m_state == SCANNING || m_state == INITIATING)
            {
                // Cancel all the scan windows
                m_scanEnd.Cancel();
                m_scanStart.Cancel();
                // Parse the ADV_IND
                m_bbManager->HandleAdvPdu(payload, BleLinkLayerHeader::ADV_IND);
            }
            break;
        case BleLinkLayerHeader::CONNECT_IND:
            if (m_state == ADVERTISING)
            {
                // Cancel all the advertising events
                m_advSubEvent.Cancel();
                m_advEnd.Cancel();
                // Parse the CONNECT_IND
                m_bbManager->HandleAdvPdu(payload, BleLinkLayerHeader::CONNECT_IND);
            }
            break;
        default:
            break;
        };
    }
}

bool
BleLinkManager::NeedToSendAtLeastOne()
{
    if (m_expectedRole == LL_CENTRAL_ROLE)
    {
        return !m_onePacketSend;
    }
    else if (m_expectedRole == LL_PERIPHERAL_ROLE)
    {
        return (!m_onePacketSend) && m_keepAliveActive;
    }
    else
    {
        return false;
    }
}

Time
BleLinkManager::GetNextTxWindowTime() const
{
    NS_LOG_FUNCTION(this);

    Time nextTXWindow = Seconds(0);
    if (!m_firstTxWindowDone) // first window
    {
        nextTXWindow = MicroSeconds(1250) + m_associatedLink->GetTxWindowOffset();
    }
    else
    {
        nextTXWindow = m_associatedLink->GetConnInterval();
    }
    NS_LOG_INFO(" Next TX Window in " << nextTXWindow.GetSeconds()
                                      << " my link = " << m_associatedLink);
    return nextTXWindow;
}

bool
BleLinkManager::IsInsideLastTxWindow(Time thisTime)
{
    return (thisTime >= GetLastTxWindowTime() &&
            thisTime <= GetLastTxWindowTime() + m_associatedLink->GetTxWindowSize());
}

// Prepares the simulator for the next transmitwindow
// that is comming
void
BleLinkManager::PrepareNextTxWindow()
{
    NS_LOG_FUNCTION(this);
    m_nextWindow = Simulator::Schedule(GetNextTxWindowTime(), &BleLinkManager::StartTxWindow, this);
}

bool
BleLinkManager::ManageSeqNumTx()
{
    NS_LOG_FUNCTION(this << m_seqNum << m_nextExpectedSeqNum);
    if (m_seqNum != m_nextExpectedSeqNum)
    {
        NS_LOG_INFO("previous ack, sending new data");
        m_seqNum = !m_seqNum;
        return true;
    }
    else
    {
        NS_LOG_INFO("previous nack, sending old data");
        return false;
    }
}

bool
BleLinkManager::ManageSeqNumRx()
{
    NS_LOG_FUNCTION(this << m_seqNum << m_nextExpectedSeqNum);
    if (m_seqNum != m_nextExpectedSeqNum)
    {
        NS_LOG_INFO("Received old data, ignoring");
        return false;
    }
    else
    {
        NS_LOG_INFO("Receiving new data");
        m_nextExpectedSeqNum = !m_nextExpectedSeqNum;
        return true;
    }
}

void
BleLinkManager::SendNextPdu()
{
    NS_LOG_FUNCTION(this);
    Time currentTime = Simulator::Now();
    NS_ASSERT(GetState() != SCANNING); // A scanner cannot send data.

    bool readyForNewData = ManageSeqNumTx();

    if (!IsInsideLastTxWindow(currentTime))
    {
        //  NS_LOG_INFO("No Time left inside this window");
        m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
        m_bbManager->SetActiveLinkManager(nullptr);
        return;
    }

    if (GetCurrentPdu() && (!readyForNewData) && (GetState() != ADVERTISING))
    {
        // Transmission of a packet failed during the last
        // TX slot, resend this packet first.
        NS_LOG_INFO(" Retransmitting previous packet ");
    }
    else // No current packet
    {
        if (!m_queue->IsEmpty())
        {
            Ptr<QueueItem> item = m_queue->Dequeue();
            NS_LOG_DEBUG("New packet set as current packet. "
                         "This new packet is not a dummy / Keep Alive Packet. "
                         "Packets left in the queue: "
                         << m_queue->GetCurrentSize());
            Ptr<Packet> packet = item->GetPacket();

            BleLinkLayerHeader header;
            header = BleLinkLayerHeader(DATA_PDU);
            header.SetLLID(BleLinkLayerHeader::LL_DATA_PDU_START);
            header.SetNESN(m_nextExpectedSeqNum);
            header.SetSN(m_seqNum);
            // More data to send
            header.SetMD(!m_queue->IsEmpty());
            SetMyLastMD(!m_queue->IsEmpty());
            header.SetLength(packet->GetSize());
            SetCurrentPdu(Create<BlePhyChannelPdu>(packet, header));
            m_onePacketSend = true;
        }
        else
        {
            // Queue was empty, send dummy packet on broadcast
            if (NeedToSendAtLeastOne() || GetPeerHasMoreData())
            // Peer has more data,
            //   so I should answer to him as long as he has data
            // OR:
            // I need to send at least one packet in a TX window
            //  because:
            //   - I am a master
            //   - Keep alive is set to active
            //   - If I don't answer, connection can be considered lost
            //   - I need to ack received packet
            {
                BleLinkLayerHeader header = BleLinkLayerHeader(DATA_PDU);
                Ptr<Packet> dummyPacket = Create<Packet>();
                header.SetLength(0);
                header.SetLLID(BleLinkLayerHeader::LL_DATA_PDU_START);
                header.SetMD(0);
                SetMyLastMD(0);
                header.SetNESN(m_nextExpectedSeqNum);
                header.SetSN(m_seqNum);
                SetCurrentPdu(Create<BlePhyChannelPdu>(dummyPacket, header));
                m_onePacketSend = true;
            }
        }
    }

    if (GetCurrentPdu())
    {
        Simulator::ScheduleNow(&BleLinkController::SendAirInterfacePacket,
                               m_bbManager->GetLinkController(),
                               this);
    }
}

void
BleLinkManager::StartTxWindow()
{
    // Schedule EndTxWindow
    // If Master:
    // Go in TX mode
    // Check if there is a packet in queue
    // If there is a packet:
    // transmit
    // else
    // send dummy packet, so Slave know he can send
    // If slave:
    // Go in RX mode
    // wait for packet from master to arrive

    NS_LOG_FUNCTION(this);
    if (!GetBBManager()->GetActiveLinkManager())
    {
        m_bbManager->SetActiveLinkManager(this);

        NS_LOG_INFO(" Start of a TransmitWindow, my Role = "
                    << m_expectedRole << " my state = " << GetState()
                    << " my link = " << GetAssociatedLink());

        SetLastTxWindowTime(Simulator::Now());
        m_endOfCurrentWindow = Simulator::Schedule(m_associatedLink->GetTxWindowSize(),
                                                   &BleLinkManager::EndTxWindow,
                                                   this);

        m_firstTxWindowDone = true;
        m_onePacketSend = false;
        SetMyLastMD(true);

        PrepareNextTxWindow();
        ManageChannelSelection();
        if (m_expectedRole == LL_CENTRAL_ROLE)
        {
            SendNextPdu();
        }
        else if (m_expectedRole == LL_PERIPHERAL_ROLE)
        {
            Simulator::ScheduleNow(&BleLinkController::PrepareForReception,
                                   m_bbManager->GetLinkController(),
                                   this);
        }
        else if (m_expectedRole == CONNECTIONLESS_ROLE)
        {
            if (m_state == SCANNING)
            {
                if (!m_queue->IsEmpty())
                {
                    // Data in Queue to advertise
                    // ==> move to advertiser state, make sure to exit afterwards
                    this->SetState(ADVERTISING);
                    SendNextPdu();
                }
                else
                {
                    Simulator::ScheduleNow(&BleLinkController::PrepareForReception,
                                           m_bbManager->GetLinkController(),
                                           this);
                }
            }
            else
            {
                NS_LOG_ERROR("The Link Manager is "
                             "in an impossible Connectionless State!");
                NS_ASSERT(false);
            }
        }
        else
        {
            NS_LOG_WARN("The Link Manager is neither in Master or Slave role!");
        }
    }
    else
    {
        NS_LOG_INFO(this << " The BB manager " << m_bbManager
                         << " is busy, this tx window will be skipped,  my link = "
                         << GetAssociatedLink()
                         << " Active LM = " << m_bbManager->GetActiveLinkManager()
                         << " current PHY state = " << m_bbManager->GetPhyState());
        NS_ASSERT(m_bbManager->GetActiveLinkManager() != this);
        NS_ASSERT(m_bbManager->GetActiveLinkManager()->GetBBManager() == m_bbManager);

        // This can be false only if the active link manager
        // is transmitting outside tx window
        NS_ASSERT(m_bbManager->GetActiveLinkManager()->IsInsideLastTxWindow(Simulator::Now()));

        // Callback management
        m_bbManager->GetNetDevice()->NotifyTxWindowSkipped();

        SetLastTxWindowTime(Simulator::Now());
        PrepareNextTxWindow();
        ManageChannelSelection();
    }
}

void
BleLinkManager::EndTxWindow()
{
    NS_LOG_FUNCTION(this);

    NS_LOG_INFO(this << " End of a TransmitWindow, my Role = " << m_expectedRole << " my link = "
                     << this->GetAssociatedLink() << " this BBM = " << m_bbManager);

    NS_LOG_INFO("End of a TransmitWindow");
    // set phy in standby mode after current TX / RX event is done,
    // deactive activeLinkManager in BBM
    // schedule next tx window
    if (!GetBBManager()->GetActiveLinkManager())
    {
        m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
    }
    else if (m_expectedRole == CONNECTIONLESS_ROLE)
    {
        m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
        m_bbManager->SetActiveLinkManager(0);
        SetState(SCANNING);
    }
    else if (m_bbManager->GetActiveLinkManager() == this)
    {
        if (m_bbManager->GetPhy()->GetState() == BlePhy::State::RX)
        {
            // BB manager is prepared to receive packet,
            // but no packet will be comming
            m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
            m_bbManager->SetActiveLinkManager(0);

            NS_LOG_INFO(" TXWindow closed, I was still in receive mode");
        }
        else if (m_bbManager->GetPhyState() == BlePhy::State::IDLE)
        {
            m_bbManager->SetActiveLinkManager(0);
        }
        else
        {
            NS_LOG_WARN(" End of transmitwindow, but still busy, PHY state = "
                        << m_bbManager->GetPhyState());
        }
    }
}

bool
BleLinkManager::IsUsedChannel(uint8_t channelIndex) const
{
    for (auto v : this->m_usedChannels)
    {
        if (v == channelIndex)
            return true;
    }
    return false;
}

void
BleLinkManager::SetUsedChannels(std::vector<uint8_t> usedChannels)
{
    NS_LOG_FUNCTION(this);
    m_usedChannels = usedChannels;
}

void
BleLinkManager::ManageChannelSelection()
{
    NS_LOG_FUNCTION(this);
    m_unmappedChannelIndex = (m_lastUnmappedChannelIndex + m_hopIncrement) % 37;
    if (IsUsedChannel(m_unmappedChannelIndex))
    // Is unmappedChannelIndex = used channel
    {
        // Select channel index
        m_dataChannelIndex = m_unmappedChannelIndex;
    }
    else
    {
        NS_ASSERT(m_usedChannels.size());
        uint8_t remappingIndex = m_unmappedChannelIndex % m_usedChannels.size();
        // Find corresponding channelIndex (m_dataChannelIndex)
        m_dataChannelIndex = m_usedChannels.at(remappingIndex);
    }
    m_lastUnmappedChannelIndex = m_unmappedChannelIndex;

    // Make sure PHY listens / sends on this channel
    m_bbManager->GetPhy()->SetChannelIndex(m_dataChannelIndex);
    NS_LOG_INFO(this << " Current Channel Index is : " << int(m_dataChannelIndex));
}
} // namespace ns3
