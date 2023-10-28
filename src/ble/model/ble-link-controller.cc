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

#include "ble-link-controller.h"

#include "ns3/ble-bb-manager.h"
#include "ns3/ble-link-layer-header.h"
#include "ns3/ble-link-manager.h"
#include "ns3/ble-net-device.h"
#include "ns3/ble-phy.h"
#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleLinkController");

NS_OBJECT_ENSURE_REGISTERED(BleLinkController);

TypeId
BleLinkController::GetTypeId()
{
    static TypeId tid = TypeId("ns3::BleLinkController")
                            .SetParent<Object>()
                            .SetGroupName("Ble")
                            .AddConstructor<BleLinkController>();
    return tid;
}

BleLinkController::BleLinkController()
    : m_retransmissionCount(0)
{
    NS_LOG_FUNCTION(this);
}

BleLinkController::~BleLinkController()
{
    NS_LOG_FUNCTION(this);
}

void
BleLinkController::DoDispose()
{
    NS_LOG_FUNCTION(this);
    if (m_netDevice)
    {
        m_netDevice = nullptr;
    }
    m_currentPkt = nullptr;
}

/***********************
 * GETTERS AND SETTERS *
 ***********************/

void
BleLinkController::SetNetDevice(Ptr<BleNetDevice> netDevice)
{
    m_netDevice = netDevice;
}

Ptr<BleNetDevice>
BleLinkController::GetNetDevice() const
{
    return m_netDevice;
}

void
BleLinkController::SetPhy(Ptr<BlePhy> phy)
{
    GetNetDevice()->SetPhy(phy);
}

Ptr<BlePhy>
BleLinkController::GetPhy() const
{
    return GetNetDevice()->GetPhy();
}

void
BleLinkController::SetBBManager(Ptr<BleBBManager> bbManager)
{
    GetNetDevice()->SetBBManager(bbManager);
}

Ptr<BleBBManager>
BleLinkController::GetBBManager() const
{
    return GetNetDevice()->GetBBManager();
}

Ptr<BlePhyChannelPdu>
BleLinkController::GetCurrentPdu() const
{
    return m_currentPkt;
}

void
BleLinkController::SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu)
{
    NS_LOG_FUNCTION(this);
    m_currentPkt = pdu;
}

uint8_t
BleLinkController::GetRetransmissionCount() const
{
    return m_retransmissionCount;
}

void
BleLinkController::SetRetransmissionCount(uint8_t count)
{
    m_retransmissionCount = count;
}

Time
BleLinkController::GetStartTimePacket() const
{
    return m_startTimePacket;
}

void
BleLinkController::SetStartTimePacket(Time time)
{
    m_startTimePacket = Time(time);
}

void
BleLinkController::SetCheckedAckCallback(Callback<void, Ptr<Packet>> callback)
{
    NS_LOG_FUNCTION(this);
    m_ackChecked = callback;
}

void
BleLinkController::SetCheckedAckErrorCallback(Callback<void, Ptr<Packet>> callback)
{
    NS_LOG_FUNCTION(this);
    m_ackCheckedError = callback;
}

void
BleLinkController::SetAllChannels(std::vector<Ptr<SpectrumChannel>> allChannels)
{
    NS_LOG_FUNCTION(this);
    m_allChannels = allChannels;
}

Ptr<SpectrumChannel>
BleLinkController::GetChannelBasedOnChannelIndex(uint8_t channelIndex) const
{
    if (m_allChannels.size() == 0)
    {
        return 0;
    }
    NS_ASSERT(channelIndex < m_allChannels.size());
    return m_allChannels.at(channelIndex);
}

/******************************
 * END OF GETTERS AND SETTERS *
 ******************************/

/******************************
 * CALLBACK related functions *
 ******************************/

void
BleLinkController::SetGenericPhyTxStartCallback(GenericPhyTxStartCallback cb)
{
    NS_LOG_FUNCTION(this);
    m_phyMacTxStartCallback = cb;
}

// void
// BleLinkController::StartTransmissionNoArgs()
// {
//     NS_LOG_FUNCTION(this);
//     NS_ASSERT(GetCurrentPdu());

//     if (StartTransmission(GetCurrentPdu()->Copy(), false))
//     {
//         m_retransmissionCount++;
//         m_llTxTrace(GetCurrentPdu());
//         // Get lastSend time
//         m_lastSend = Simulator::Now();
//     }
//     else
//     {
//         NS_LOG_FUNCTION("Start transmission failed.");
//     }
// }

bool
BleLinkController::StartTransmission(Ptr<BleAirInterfacePacket> aip, bool ackPacket)
{
    NS_LOG_FUNCTION(this);
    // Set parameters of phy device

    if (GetPhy()->GetState() != BlePhy::State::IDLE)
    {
        NS_LOG_WARN("Phy is busy now, not possible to change to TX state, current PHY State = "
                    << GetPhy()->GetState());
        return false;
    }

    return GetPhy()->PrepareTX(aip);
}

void
BleLinkController::PrepareForReception(Ptr<BleLinkManager> lm)
{
    NS_LOG_FUNCTION(this);
    if (GetBBManager()->GetActiveLinkManager())
    {
        if (GetPhy()->GetState() == BlePhy::State::IDLE)
            GetPhy()->PrepareRX();
        else
            NS_LOG_WARN("Phy is still busy, not possible to RX, current PHY state = "
                        << GetPhy()->GetState());
    }
    else
    {
        GetPhy()->ChangeState(BlePhy::State::IDLE);
    }
}

void
BleLinkController::StartPacketTransmission(Ptr<BleLinkManager> lm)
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT(lm->GetCurrentPdu());

    BleAccessAddress accessAddress;
    if (lm->GetAssociatedLink())
    {
        accessAddress = lm->GetAssociatedLink()->GetAccessAddress();
    }
    else
    {
        // If there is no associated link, then it's an advertising PDU
        accessAddress = BleAccessAddress::GetBroadcast();
    }

    Ptr<BlePhyChannelPdu> pdu = lm->GetCurrentPdu()->Copy();
    Ptr<BleAirInterfacePacket> aip =
        Create<BleAirInterfacePacket>(pdu, BleLLPacketHeader(accessAddress), LE_1M_PHY);
    if (StartTransmission(aip, false))
    {
        NS_LOG_INFO("Start transmission successfully.");
        // m_llTxTrace(aip);
    }
    else
    {
        NS_LOG_INFO("Start transmission failed.");
    }
}

// Checks if a received packet is arrived correctly or
// needs an acknowledgement and also sends this acknowledgement
void
BleLinkController::CheckReceivedAckPacket(Ptr<Packet> packet, bool receptionError)
{
    NS_LOG_FUNCTION(this);
    if (GetBBManager()->GetActiveLinkManager())
    {
        BleLLPacketHeader pHeader;
        packet->PeekHeader(pHeader);
        BleAccessAddress accessAddress = pHeader.GetAccessAddress();

        BleLinkLayerTrailer crc;
        packet->PeekTrailer(crc);
        Ptr<Packet> pdu = packet->Copy();
        pdu->RemoveHeader(pHeader);
        pdu->RemoveTrailer(crc);
        if (!crc.CheckCrc24(pdu))
        {
            receptionError = false;
        }

        if (receptionError) // Error during packet reception,
        {
            // Ignore broadcast for error callback
            if (accessAddress != BleAccessAddress::GetBroadcast() ||
                GetBBManager()->GetActiveLinkManager()->GetState() ==
                    BleLinkManager::State::SCANNING)
            {
                NS_LOG_ERROR(
                    "Reception ERROR: packet arrived with a too high BER. Here addr: "
                    << GetNetDevice()->GetAddress() << " My active channel index: "
                    << (int)GetBBManager()->GetActiveLinkManager()->GetCurrentChannelIndex());
                m_ackCheckedError(packet);
            }
        }
        else
        {
            Ptr<BleLinkManager> lm = GetBBManager()->GetActiveLinkManager();
            if (lm->GetState() == BleLinkManager::ADVERTISING ||
                lm->GetState() == BleLinkManager::SCANNING ||
                lm->GetState() == BleLinkManager::INITIATING)
            {
                // m_ackChecked(pdu);
                lm->ReceivePdu(pdu);
            }
            else if (lm->GetAssociatedLink()->GetAccessAddress() == accessAddress)
            {
                m_ackChecked(pdu);
            }
            else
            {
                NS_LOG_INFO("Received a packet that was not for me");
            }
            // if (bmh.GetDestAddr() == GetNetDevice()->GetAddress16())
            // {
            //     if (lm->GetState() == BleLinkManager::State::SCANNING)
            //     {
            //         NS_LOG_INFO(
            //             "Received an ADVERTISING packet, length = " << int(header.GetLength()));
            //         m_ackChecked(packet);
            //     }
            //     else
            //     {
            //         bool keepAlive = (header.GetLLID() == 0b01) && (bmh.GetLength() == 0);

            //         // Acknowledgements and flow control:
            //         lm->SetNESN(bmh.GetNESN());
            //         lm->SetSN(bmh.GetSN());
            //         bool receivedNew = lm->ManageSeqNumRx();
            //         if (receivedNew)
            //         {
            //             lm->SetPeerHasMoreData(bmh.GetMD());
            //             if (keepAlive)
            //             {
            //                 NS_LOG_INFO("Received a Keep Alive packet");
            //             }
            //             else // Received data, callback upper layers
            //             {
            //                 // NS_ASSERT (bmh.GetLength() > 0);
            //                 NS_LOG_INFO(
            //                     "Received a data packet, length = " << int(bmh.GetLength()));
            //                 m_ackChecked(packet);
            //             }
            //         }
            //         else
            //         {
            //             NS_LOG_INFO("Received an old packet, will be ignored");
            //         }

            //         // Set phy back to IDLE
            //         this->GetPhy()->ChangeState(BlePhy::State::IDLE);

            //         // Check if I need to send another packet
            //         if (!(lm->GetMyLastMD() == 0 && bmh.GetMD() == 0 && keepAlive))
            //         {
            //             if (!(lm->GetState() == BleLinkManager::State::SCANNING))
            //             {
            //                 Simulator::Schedule(MicroSeconds(T_IFS),
            //                                     &BleLinkManager::SendNextPacket,
            //                                     lm);
            //             }
            //         }
            //         else
            //         {
            //             NS_LOG_INFO("This connection event is closed");
            //             lm->SetPeerHasMoreData(false);
            //             this->GetBBManager()->SetActiveLinkManager(0);
            //         }
            //     }
            // }
            // else // packet was not for me
            // {
            //     NS_LOG_INFO("Received a packet that was not for me");
            // }
        }
    }
}

} // namespace ns3
