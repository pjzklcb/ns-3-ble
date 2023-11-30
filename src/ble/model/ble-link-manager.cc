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
            .AddAttribute("AdvDelay",
                          "Random delay between two advertising windows (in us)",
                          StringValue("ns3::UniformRandomVariable[Min=0|Max=10000]"),
                          MakePointerAccessor(&BleLinkManager::m_advDelayJitter),
                          MakePointerChecker<RandomVariableStream>());
    return tid;
}

BleLinkManager::BleLinkManager()
    : m_state(STANDBY),
      m_expectedRole(STANDBY_ROLE),
      m_advChMap({37, 38, 39}),
      m_advWindow(Seconds(0)),
      m_advPeriod(Seconds(0)),
      m_firstTxWindowDone(false),
      m_connEstablished(false),
      m_terminateTimer(false),
      m_lastUnmappedChannelIndex(0),
      m_hopIncrement(1),
      m_txNewData(true),
      m_nExSqNo(0),
      m_tSqNo(0),
      m_peerMD(0),
      m_onePacketSend(false)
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
    m_bbManager = nullptr;
    if (m_associatedLink)
    {
        m_associatedLink->Dispose();
        m_associatedLink = nullptr;
    }
    m_advWinStart.Cancel();
    m_advWinEnd.Cancel();
    m_advStart.Cancel();
    m_advEnd.Cancel();
    m_advSubEvent.Cancel();
    m_scanEnd.Cancel();
    m_txWindowStart.Cancel();
    m_txWindowEnd.Cancel();
    m_connEvent.Cancel();
    m_rxEnd.Cancel();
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

void
BleLinkManager::SetPeerAddress(Mac48Address address)
{
    NS_LOG_FUNCTION(this << address);
    m_peerAddress = address;
}

Mac48Address
BleLinkManager::GetPeerAddress() const
{
    return m_peerAddress;
}

void
BleLinkManager::SetTerminateTimer(bool timer)
{
    NS_LOG_FUNCTION(this << timer);
    m_terminateTimer = timer;
}

bool
BleLinkManager::GetTerminateTimer() const
{
    return m_terminateTimer;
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

void
BleLinkManager::SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu)
{
    NS_LOG_FUNCTION(this << pdu);
    m_currentPdu = pdu;
}

Ptr<BlePhyChannelPdu>
BleLinkManager::GetCurrentPdu() const
{
    return m_currentPdu;
}

void
BleLinkManager::SetNESN(bool nesn)
{
    NS_LOG_FUNCTION(this << nesn);
    m_nExSqNo = nesn;
}

void
BleLinkManager::SetSN(bool sn)
{
    NS_LOG_FUNCTION(this << sn);
    m_tSqNo = sn;
}

void
BleLinkManager::SetHopIncrement(uint8_t hopIncrement)
{
    NS_LOG_FUNCTION(this);
    m_hopIncrement = hopIncrement;
}

void
BleLinkManager::SetPeerHasMoreData(bool md)
{
    NS_LOG_FUNCTION(this << md);
    m_peerMD = md;
}

bool
BleLinkManager::GetPeerHasMoreData() const
{
    return m_peerMD;
}

void
BleLinkManager::SetMyLastMD(bool md)
{
    NS_LOG_FUNCTION(this << md);
    m_lastMD = md;
}

bool
BleLinkManager::GetMyLastMD() const
{
    return m_lastMD;
}

void
BleLinkManager::SetAdvWindow(Time winSize)
{
    NS_LOG_FUNCTION(this << winSize);
    m_advWindow = winSize;
}

Time
BleLinkManager::GetAdvWindow() const
{
    return m_advWindow;
}

void
BleLinkManager::SetAdvPeriod(Time winPeriod)
{
    NS_LOG_FUNCTION(this << winPeriod);
    m_advPeriod = winPeriod;
}

Time
BleLinkManager::GetAdvPeriod() const
{
    return m_advPeriod;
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
BleLinkManager::SetAnchorPoint(Time time)
{
    NS_LOG_FUNCTION(this << time);
    if (!m_onePacketSend)
    {
        m_anchor = time;
    }
}

Time
BleLinkManager::GetAnchorPoint() const
{
    return m_anchor;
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
        Simulator::ScheduleNow(&BleLinkManager::StartAdvWindow, this);
    }
    else if (m_state == SCANNING || m_state == INITIATING)
    {
        m_scanStart.Cancel();
        m_scanEnd.Cancel();
        Simulator::ScheduleNow(&BleLinkManager::StartScanWindow, this);
    }
    else if (m_state == SLAVE)
    {
        // Cancel all the advertising events
        m_advWinStart.Cancel();
        m_advWinEnd.Cancel();
        m_advStart.Cancel();
        m_advEnd.Cancel();
        m_advSubEvent.Cancel();
        // remove the ADV_IND in the queue
        GetQueue()->Dequeue();

        Simulator::ScheduleNow(&BleLinkManager::PrepareTxWindow, this);
        m_bbManager->NotifyConnSetupAsPeripheral(m_peerAddress);
        m_bbManager->SetActiveLinkManager(nullptr);
    }
    else if (m_state == MASTER)
    {
        Simulator::ScheduleNow(&BleLinkManager::PrepareTxWindow, this);
        m_bbManager->NotifyConnSetupAsCentral(m_peerAddress);
        m_bbManager->SetActiveLinkManager(nullptr);
    }
    else
    {
        // STANDBY
        m_bbManager->SetActiveLinkManager(nullptr);
    }
}

void
BleLinkManager::StartAdvWindow()
{
    NS_LOG_FUNCTION(this);

    // Schedule the end window and next advertising window
    if (m_advPeriod > m_advWindow)
    {
        m_advWinEnd = Simulator::Schedule(m_advWindow, &BleLinkManager::EndAdvWindow, this);
        m_advWinStart = Simulator::Schedule(m_advPeriod, &BleLinkManager::StartAdvWindow, this);
    }

    StartAdvEvent();
}

void
BleLinkManager::EndAdvWindow()
{
    NS_LOG_FUNCTION(this);

    m_advWinEnd.Cancel();
    m_advStart.Cancel();
    m_advEnd.Cancel();
    m_advSubEvent.Cancel();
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

    if (!m_bbManager->GetActiveLinkManager() ||
        m_bbManager->GetActiveLinkManager()->GetState() == SCANNING)
    {
        m_bbManager->SetActiveLinkManager(this);
    }
    else if (m_bbManager->GetActiveLinkManager() != this)
    {
        NS_LOG_INFO("Device is under control of some other link managers"
                    << ", active LM = " << m_bbManager->GetActiveLinkManager()
                    << ", current PHY state = " << m_bbManager->GetPhyState());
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
        NS_LOG_INFO("Device is under control of some other link managers"
                    << ", active LM = " << m_bbManager->GetActiveLinkManager()
                    << ", current PHY state = " << m_bbManager->GetPhyState());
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
                << "My Role = " << m_expectedRole << ", my state = " << m_state);
    // Set phy in standby mode after current RX event is done,
    // Deactive scan link manager in BBM
    m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
    m_bbManager->SetActiveLinkManager(nullptr);
}

void
BleLinkManager::StartConnSetup()
{
    NS_LOG_FUNCTION(this);

    // Cancel all the scan windows
    m_scanEnd.Cancel();
    m_scanStart.Cancel();

    // Send CONNECT_IND
    Simulator::Schedule(T_IFS, &BleLinkManager::SendAdvPdu, this, BleLinkLayerHeader::CONNECT_IND);
}

void
BleLinkManager::StartConnEvent()
{
    NS_LOG_FUNCTION(this);
    NS_LOG_INFO("Start a connection event.");

    // Channel index selection
    ChannelSelectionAlgorithm1();

    // Check the active link manager
    if (!m_bbManager->GetActiveLinkManager())
    {
        m_bbManager->SetActiveLinkManager(this);
    }
    else if (m_bbManager->GetActiveLinkManager() != this)
    {
        NS_LOG_INFO("Device is under control of some other link managers"
                    << ", active LM = " << m_bbManager->GetActiveLinkManager()
                    << ", current PHY state = " << m_bbManager->GetPhyState());

        // This can be false only if the active link manager is transmitting outside TX Window
        NS_ASSERT(m_bbManager->GetActiveLinkManager()->IsInsideConnEvent(Simulator::Now()));

        return;
    }

    m_onePacketSend = false;

    if (m_state == MASTER)
    {
        // Send a data PDU if queue is not empty; otherwise, a dummy packet
        SetAnchorPoint(Simulator::Now());
        SendDataPdu();
    }
    else if (m_state == SLAVE)
    {
        // Wait for the Central's packet
        Simulator::ScheduleNow(&BleLinkController::PrepareForReception,
                               m_bbManager->GetLinkController(),
                               this);
        // End listenning if no packets received
        m_rxEnd = Simulator::Schedule(T_SLOT,
                                      &BleLinkController::EndReception,
                                      m_bbManager->GetLinkController(),
                                      this);
    }
    else
    {
        NS_LOG_WARN("The Link Manager is neither in Central or Peripheral role!");
    }

    // Schedule next connection event
    if (m_connEstablished)
    {
        m_connEvent = Simulator::Schedule(m_associatedLink->GetConnInterval(),
                                          &BleLinkManager::StartConnEvent,
                                          this);
        NS_LOG_INFO(
            "Next connection event is scheduled in: " << m_associatedLink->GetConnInterval());
    }
}

void
BleLinkManager::DoTerminate()
{
    NS_LOG_FUNCTION(this);

    m_connEstablished = false;
    m_connEvent.Cancel();
    m_bbManager->RemoveLinkManager(this);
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
BleLinkManager::SendDataPdu()
{
    NS_LOG_FUNCTION(this);

    if (!IsInsideConnEvent(Simulator::Now()))
    {
        NS_LOG_INFO("No time left inside this connection event");
        m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
        m_bbManager->SetActiveLinkManager(nullptr);
        return;
    }

    if (GetCurrentPdu() && !m_txNewData)
    {
        // Last TX is not dummy and failed, do resend
        NS_LOG_INFO("Retransmitting previous packet.");
    }
    else
    {
        if (!m_queue->IsEmpty())
        {
            Ptr<QueueItem> item = m_queue->Dequeue();
            NS_LOG_INFO("Packets left in the queue: " << m_queue->GetCurrentSize());
            Ptr<Packet> packet = item->GetPacket();

            BleLinkLayerHeader header = BleLinkLayerHeader(DATA_PDU);
            packet->PeekHeader(header);
            Ptr<Packet> copy = packet->Copy();
            copy->RemoveHeader(header);
            // Set other fields in the LL header
            header.SetNESN(m_nExSqNo);
            header.SetSN(m_tSqNo);
            // More data to send
            header.SetMD(!m_queue->IsEmpty());
            SetMyLastMD(!m_queue->IsEmpty());
            header.SetLength(packet->GetSize());

            SetCurrentPdu(Create<BlePhyChannelPdu>(copy, header));
            m_onePacketSend = true;
        }
        else
        {
            NS_LOG_INFO("Queue is empty, send dummy packet");
            BleLinkLayerHeader header = BleLinkLayerHeader(DATA_PDU);
            Ptr<Packet> dummy = Create<Packet>();
            header.SetLength(0);
            header.SetLLID(BleLinkLayerHeader::LL_DATA_PDU_START);
            header.SetMD(0);
            SetMyLastMD(0);
            header.SetNESN(m_nExSqNo);
            header.SetSN(m_tSqNo);
            SetCurrentPdu(Create<BlePhyChannelPdu>(dummy, header));
            m_onePacketSend = true;
        }
    }

    if (GetCurrentPdu())
    {
        NS_LOG_INFO("Send a data PDU.");
        Simulator::ScheduleNow(&BleLinkController::SendAirInterfacePacket,
                               m_bbManager->GetLinkController(),
                               this);
    }
}

void
BleLinkManager::HandleTxDone()
{
    NS_LOG_FUNCTION(this);

    SetCurrentPdu(nullptr);

    if (m_state == ADVERTISING)
    {
        // Listen for the possible CONNECT_IND
        Simulator::Schedule(T_IFS,
                            &BleLinkController::PrepareForReception,
                            m_bbManager->GetLinkController(),
                            this);

        Time advSubInterval = MicroSeconds(400);
        if (m_advChMap.size())
        {
            m_advSubEvent = Simulator::Schedule(T_IFS + advSubInterval,
                                                &BleLinkManager::StartAdvSubEvent,
                                                this);
        }
        else
        {
            // End the advertising event once ADV_IND is sent on each primary advertising channel
            m_advEnd =
                Simulator::Schedule(T_IFS + advSubInterval, &BleLinkManager::EndAdvEvent, this);
        }
    }
    else if (m_state == INITIATING)
    {
        // Switch to CONNECTION STATE and prepare TX Window as Central
        SetupLinkManager(BleLinkManager::LL_CENTRAL_ROLE);
    }
    else if (m_state == SLAVE)
    {
        if (GetMyLastMD() || GetPeerHasMoreData())
        {
            // Wait for the next packet exchange in the current connection event
            Simulator::Schedule(T_IFS,
                                &BleLinkController::PrepareForReception,
                                m_bbManager->GetLinkController(),
                                this);
            // End listenning if no packets received
            m_rxEnd = Simulator::Schedule(T_SLOT + T_IFS,
                                          &BleLinkController::EndReception,
                                          m_bbManager->GetLinkController(),
                                          this);
        }
        else
        {
            if (GetTerminateTimer())
            {
                NS_LOG_INFO(
                    "Terminate the connection with the device with address = " << m_peerAddress);
                DoTerminate();
                return;
            }
            m_bbManager->SetActiveLinkManager(nullptr);
        }
    }
    else if (m_state == MASTER)
    {
        if (IsInsideConnEvent(Simulator::Now()))
        {
            // Wait for the P->C packet
            Simulator::Schedule(T_IFS,
                                &BleLinkController::PrepareForReception,
                                m_bbManager->GetLinkController(),
                                this);
            // End listening if no packets received
            m_rxEnd = Simulator::Schedule(T_SLOT + T_IFS,
                                          &BleLinkController::EndReception,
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
BleLinkManager::ReceiveAdvPdu(Ptr<const BlePhyChannelPdu> pdu)
{
    NS_LOG_FUNCTION(this << pdu);
    NS_ASSERT(!IsConnected());

    // Receive Advertising PDU
    Ptr<Packet> packet = pdu->GetProtocolDataUnit();
    // Parse the LL header
    BleLinkLayerHeader llHeader = BleLinkLayerHeader(ADVERTISING_PDU);
    packet->PeekHeader(llHeader);
    Ptr<Packet> payload = packet->Copy();
    payload->RemoveHeader(llHeader);

    switch (llHeader.GetPduType())
    {
    case BleLinkLayerHeader::ADV_IND:
        if (m_state == SCANNING || m_state == INITIATING)
        {
            // Parse the ADV_IND
            m_bbManager->HandleAdvPdu(payload, BleLinkLayerHeader::ADV_IND);
        }
        break;
    case BleLinkLayerHeader::CONNECT_IND:
        if (m_state == ADVERTISING)
        {
            // Parse the CONNECT_IND
            m_bbManager->HandleAdvPdu(payload, BleLinkLayerHeader::CONNECT_IND);
        }
        break;
    default:
        break;
    };
}

void
BleLinkManager::ReceiveDataPdu(Ptr<const BlePhyChannelPdu> pdu)
{
    NS_LOG_FUNCTION(this << pdu);
    NS_ASSERT(IsConnected());

    m_rxEnd.Cancel();

    // Receive Data PDU
    Ptr<Packet> packet = pdu->GetProtocolDataUnit();
    // Parse the LL header
    BleLinkLayerHeader llHeader = BleLinkLayerHeader(DATA_PDU);
    packet->PeekHeader(llHeader);
    Ptr<Packet> payload = packet->Copy();
    payload->RemoveHeader(llHeader);

    // Check if the last TX succeeded
    m_txNewData = ManageSeqNumTx(llHeader.GetNESN());
    // Check if received new data
    bool rxNewData = ManageSeqNumRx(llHeader.GetSN());
    SetPeerHasMoreData(llHeader.GetMD());
    uint8_t length = llHeader.GetLength();
    // Ignore the old data
    if (rxNewData)
    {
        switch (llHeader.GetLLID())
        {
        case BleLinkLayerHeader::LL_DATA_PDU_START:
            if (length)
            {
                NS_LOG_INFO("Received a LL Data PDU with length = " << int(length));
                m_bbManager->HandleDataPdu(payload, BleLinkLayerHeader::LL_DATA_PDU_START);
            }
            else
            {
                NS_LOG_INFO("Received a dummy packet.");
            }
            break;
        case BleLinkLayerHeader::LL_DATA_PDU_CONTINUE:
            /* code */
            break;
        case BleLinkLayerHeader::LL_CONTROL_PDU:
            NS_LOG_INFO("Received a LL Control PDU with length = " << int(length));
            m_bbManager->HandleDataPdu(payload, BleLinkLayerHeader::LL_CONTROL_PDU);
            break;
        default:
            break;
        }
    }

    // Connection is established once a Data PDU is received
    if (!m_connEstablished)
    {
        NS_LOG_INFO("Connection established with device with address" << m_peerAddress);
        m_connEstablished = true;
        // Cancel TX Window
        m_txWindowStart.Cancel();
        m_txWindowEnd.Cancel();
        // Schedule the next connection event
        Time nextConnEvent =
            GetAnchorPoint() + m_associatedLink->GetConnInterval() - Simulator::Now();
        if (m_state == SLAVE)
        {
            // Start listen early as Peripheral to compensate the propagation delay
            nextConnEvent -= MicroSeconds(1);
        }
        m_connEvent = Simulator::Schedule(nextConnEvent, &BleLinkManager::StartConnEvent, this);
        NS_LOG_INFO("Next connection event is scheduled in:" << nextConnEvent);
    }

    if (m_state == SLAVE)
    {
        Simulator::Schedule(T_IFS, &BleLinkManager::SendDataPdu, this);
    }
    else if (m_state == MASTER)
    {
        if (GetMyLastMD() || GetPeerHasMoreData())
        {
            // Send another C->P packet in the current connection event
            Simulator::Schedule(T_IFS, &BleLinkManager::SendDataPdu, this);
        }
        else
        {
            // Schedule the next connection event
            if (GetTerminateTimer() && m_queue->IsEmpty())
            {
                NS_LOG_INFO(
                    "Terminate the connection with device with address = " << m_peerAddress);
                DoTerminate();
                return;
            }
            m_bbManager->SetActiveLinkManager(nullptr);
        }
    }
}

bool
BleLinkManager::NeedToSendAtLeastOne()
{
    if (IsConnected())
    {
        return !m_onePacketSend;
    }
    else
    {
        return false;
    }
}

bool
BleLinkManager::ManageSeqNumTx(bool nesn)
{
    NS_LOG_FUNCTION(this << m_tSqNo << nesn);
    if (m_tSqNo != nesn)
    {
        NS_LOG_INFO("previous ack, sending new data");
        m_tSqNo = !m_tSqNo;
        return true;
    }
    else
    {
        NS_LOG_INFO("previous nack, sending old data");
        return false;
    }
}

bool
BleLinkManager::ManageSeqNumRx(bool sn)
{
    NS_LOG_FUNCTION(this << sn << m_nExSqNo);
    if (sn != m_nExSqNo)
    {
        NS_LOG_INFO("Received old data, ignoring");
        return false;
    }
    else
    {
        NS_LOG_INFO("Receiving new data");
        m_nExSqNo = !m_nExSqNo;
        return true;
    }
}

Time
BleLinkManager::GetNextTxWindowTime() const
{
    NS_LOG_FUNCTION(this);

    Time nextTXWindow;
    if (!m_firstTxWindowDone) // first window
    {
        nextTXWindow = MicroSeconds(1250) + m_associatedLink->GetTxWindowOffset();
    }
    else
    {
        nextTXWindow = m_associatedLink->GetConnInterval();
    }
    NS_LOG_INFO(" Next TX Window in " << nextTXWindow.GetSeconds()
                                      << "s, my link = " << m_associatedLink);
    return nextTXWindow;
}

bool
BleLinkManager::IsInsideConnEvent(Time time)
{
    NS_LOG_FUNCTION(this);
    return (time >= GetAnchorPoint() &&
            time <= GetAnchorPoint() + m_associatedLink->GetConnInterval());
}

void
BleLinkManager::PrepareTxWindow()
{
    NS_LOG_FUNCTION(this);
    m_txWindowStart =
        Simulator::Schedule(GetNextTxWindowTime(), &BleLinkManager::StartTxWindow, this);
}

void
BleLinkManager::StartTxWindow()
{
    NS_LOG_FUNCTION(this);

    m_firstTxWindowDone = true;
    // Schedule the next Tx Window in case the connection is not established in last window
    PrepareTxWindow();

    // Check the active link manager
    StartConnEvent();
    if (m_bbManager->GetActiveLinkManager() != this)
    {
        return;
    }

    NS_LOG_INFO("Schedule end of the current TX Window, Role = " << m_expectedRole
                                                                 << ", my state = " << m_state);
    // Schedule the end of the current window
    m_txWindowEnd = Simulator::Schedule(m_associatedLink->GetTxWindowSize(),
                                        &BleLinkManager::EndTxWindow,
                                        this);
}

void
BleLinkManager::EndTxWindow()
{
    NS_LOG_FUNCTION(this);

    NS_LOG_INFO("End of a TX Window, my Role = " << m_expectedRole
                                                 << ", my link = " << m_associatedLink);

    NS_LOG_INFO("End of the current TX Window.");
    // Set PHY in standby mode after current TX / RX event is done,
    // Deactive activeLinkManager in BBM
    if (!m_bbManager->GetActiveLinkManager())
    {
        m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
    }
    else if (m_bbManager->GetActiveLinkManager() == this)
    {
        if (m_bbManager->GetPhy()->GetState() == BlePhy::State::RX)
        {
            // BB manager is prepared to receive packet,
            // but no packet will be comming
            m_bbManager->GetPhy()->ChangeState(BlePhy::State::IDLE);
            m_bbManager->SetActiveLinkManager(nullptr);

            NS_LOG_INFO("TX Window closed, I was still in receive mode");
        }
        else if (m_bbManager->GetPhyState() == BlePhy::State::IDLE)
        {
            m_bbManager->SetActiveLinkManager(nullptr);
        }
        else
        {
            NS_LOG_WARN(
                "End of TX Window, but still busy, PHY state = " << m_bbManager->GetPhyState());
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
BleLinkManager::ChannelSelectionAlgorithm1()
{
    NS_LOG_FUNCTION(this);
    m_unmappedChannelIndex = (m_lastUnmappedChannelIndex + m_hopIncrement) % 37;
    if (IsUsedChannel(m_unmappedChannelIndex))
    {
        // Select channel index
        m_dataChannelIndex = m_unmappedChannelIndex;
    }
    else
    {
        NS_ASSERT(m_usedChannels.size() > 1);
        uint8_t remappingIndex = m_unmappedChannelIndex % m_usedChannels.size();
        // Find corresponding channelIndex (m_dataChannelIndex)
        m_dataChannelIndex = m_usedChannels.at(remappingIndex);
    }
    m_lastUnmappedChannelIndex = m_unmappedChannelIndex;

    // Make sure PHY listens / sends on this channel
    m_bbManager->GetPhy()->SetChannelIndex(m_dataChannelIndex);
    NS_LOG_INFO(this << " Current Channel Index = " << int(m_dataChannelIndex));
}

} // namespace ns3
