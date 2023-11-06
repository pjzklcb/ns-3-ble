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

#include "ble-phy.h"

#include "ble-bb-manager.h"
#include "ble-link-controller.h"
#include "ble-net-device.h"
#include "ble-spectrum-signal-parameters.h"

#include "ns3/antenna-model.h"
#include "ns3/double.h"
#include "ns3/log.h"
#include "ns3/mobility-model.h"
#include "ns3/net-device.h"
#include "ns3/object.h"
#include "ns3/spectrum-model.h"
#include "ns3/spectrum-value.h"
#include "ns3/trace-source-accessor.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BlePhy");

NS_OBJECT_ENSURE_REGISTERED(BlePhy);

TypeId
BlePhy::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BlePhy")
            .SetParent<SpectrumPhy>()
            .SetGroupName("Ble")
            .AddConstructor<BlePhy>()
            .AddAttribute("State",
                          "The state of the PHY layer.",
                          EnumValue(IDLE),
                          MakeEnumAccessor(&BlePhy::m_currentState),
                          MakeEnumChecker(IDLE,
                                          "PHY is currently IDLE",
                                          TX,
                                          "TX",
                                          TX_BUSY,
                                          "TX_BUSY",
                                          RX,
                                          "RX",
                                          RX_BUSY,
                                          "TX_BUSY"))
            .AddAttribute("NetDevice",
                          "The net device connected to the PHY layer.",
                          PointerValue(),
                          MakePointerAccessor(&BlePhy::SetDevice, &BlePhy::GetDevice),
                          MakePointerChecker<BleNetDevice>())
            // .AddTraceSource("PhyRxBegin",
            //                 "Trace source indicating a packet has begun being received from the "
            //                 "channel medium by the device",
            //                 MakeTraceSourceAccessor(&BlePhy::m_phyRxBeginTrace),
            //                 "ns3::BlePhy::PhyRxBeginTracedCallback")
            .AddTraceSource("MonitorSnifferTx",
                            "Trace source simulating a BLE device in monitor mode "
                            "sniffing all transmitted frames",
                            MakeTraceSourceAccessor(&BlePhy::m_phyMonitorSniffTxTrace),
                            "ns3::BlePhy::MonitorSnifferRxTracedCallback")
            .AddTraceSource("MonitorSnifferRx",
                            "Trace source simulating a BLE device in monitor mode "
                            "sniffing all received frames",
                            MakeTraceSourceAccessor(&BlePhy::m_phyMonitorSniffRxTrace),
                            "ns3::BlePhy::MonitorSnifferRxTracedCallback");
    return tid;
}

TypeId
BlePhy::GetInstanceTypeId() const
{
    return GetTypeId();
}

BlePhy::BlePhy()
    : m_receiver(false),
      m_bandWidth(BANDWIDTH),
      m_bitrate(1000000),
      m_power(0.010), // BLE specifications: min output power: 0.01 mW, max 10 mW
      m_channelIndex(20)
{
    NS_LOG_FUNCTION(this);

    m_random = CreateObject<UniformRandomVariable>();
    m_channelSelector = CreateObject<UniformRandomVariable>();
    m_errorModel = Create<BleErrorModel>();
    InitTxPowerSpectralDensity(m_channelIndex, m_power); // 0.001);
    m_receivingPower = Create<SpectrumValue>(m_txPsd->GetSpectrumModel());
}

BlePhy::~BlePhy()
{
    NS_LOG_FUNCTION(this);

    m_netDevice = nullptr;
    m_mobility = nullptr;
    m_channel = nullptr;
    if (m_antenna)
    {
        m_antenna = nullptr;
    }
    m_txPsd = nullptr;
}

void
BlePhy::SetDevice(Ptr<NetDevice> d)
{
    NS_LOG_FUNCTION(this);
    m_netDevice = d;
}

Ptr<NetDevice>
BlePhy::GetDevice() const
{
    NS_LOG_FUNCTION(this);
    return m_netDevice;
}

Ptr<BleBBManager>
BlePhy::GetBBManager() const
{
    NS_LOG_FUNCTION(this);
    Ptr<BleNetDevice> nd = DynamicCast<BleNetDevice>(GetDevice());
    return nd->GetBBManager();
}

Ptr<BleLinkController>
BlePhy::GetLinkController() const
{
    NS_LOG_FUNCTION(this);
    Ptr<BleNetDevice> nd = DynamicCast<BleNetDevice>(GetDevice());
    return nd->GetLinkController();
}

void
BlePhy::SetMobility(Ptr<MobilityModel> m)
{
    NS_LOG_FUNCTION(this);
    m_mobility = m;
}

Ptr<MobilityModel>
BlePhy::GetMobility() const
{
    return m_mobility;
}

void
BlePhy::SetChannel(Ptr<SpectrumChannel> c)
{
    NS_LOG_FUNCTION(this);
    // Remove the PHY of this device from the previous channel
    if (m_channel)
    {
        m_channel->RemoveRx(this);
    }
    c->AddRx(this);
    m_channel = c;
}

Ptr<SpectrumChannel>
BlePhy::GetChannel() const
{
    return m_channel;
}

void
BlePhy::InitTxPowerSpectralDensity(uint8_t channeloffset, double power)
{
    NS_LOG_FUNCTION(this);
    Bands bands;
    for (int i = 0; i < NB_BANDS + 6; i++)
    { // 0 to 40
        BandInfo bi;
        bi.fc = 2402e6 + (i - 3) * BANDWIDTH;
        bi.fl = bi.fc - BANDWIDTH / 2;
        bi.fh = bi.fc + BANDWIDTH / 2;
        bands.push_back(bi);
    }
    Ptr<SpectrumModel> sm = Create<SpectrumModel>(bands);
    m_txPsd = Create<SpectrumValue>(sm);
    double txPowerDensity = power;
    //			channeloffset = 0;
    NS_ASSERT(channeloffset >= 0);
    NS_ASSERT(channeloffset <= 40);
    (*m_txPsd)[channeloffset + 3] = txPowerDensity * 0.7737;
    (*m_txPsd)[channeloffset + 2] = txPowerDensity * 0.0787;
    (*m_txPsd)[channeloffset + 1] = txPowerDensity * 0.0140;
    (*m_txPsd)[channeloffset + 0] = txPowerDensity * 0.0059;
    (*m_txPsd)[channeloffset + 4] = txPowerDensity * 0.0787;
    (*m_txPsd)[channeloffset + 5] = txPowerDensity * 0.0140;
    (*m_txPsd)[channeloffset + 6] = txPowerDensity * 0.0059;
}

void
BlePhy::SetTxPowerSpectralDensity(uint8_t channeloffset, double power)
{
    NS_LOG_FUNCTION(this << channeloffset << power);
    double txPowerDensity = power / m_bandWidth;
    // reset m_txPsd
    for (uint32_t i = 0; i < NB_BANDS + 6; i++) // 40
    {
        (*m_txPsd)[i] = 0;
    }
    NS_ASSERT(channeloffset >= 0);
    NS_ASSERT(channeloffset <= 40);
    (*m_txPsd)[channeloffset + 3] = txPowerDensity * 0.7737;
    (*m_txPsd)[channeloffset + 2] = txPowerDensity * 0.0787;
    (*m_txPsd)[channeloffset + 1] = txPowerDensity * 0.0140;
    (*m_txPsd)[channeloffset + 0] = txPowerDensity * 0.0059;
    (*m_txPsd)[channeloffset + 4] = txPowerDensity * 0.0787;
    (*m_txPsd)[channeloffset + 5] = txPowerDensity * 0.0140;
    (*m_txPsd)[channeloffset + 6] = txPowerDensity * 0.0059;
}

Ptr<const SpectrumModel>
BlePhy::GetRxSpectrumModel() const
{
    NS_LOG_FUNCTION(this);
    return m_txPsd->GetSpectrumModel();
}

void
BlePhy::SetRxSpectrumModel(Ptr<const SpectrumModel> model)
{
    m_txPsd = 0;
    m_txPsd = Create<SpectrumValue>(model);
    m_receivingPower = Create<SpectrumValue>(m_txPsd->GetSpectrumModel());
}

void
BlePhy::SetAntenna(Ptr<AntennaModel> a)
{
    NS_LOG_FUNCTION(this);
    m_antenna = a;
}

Ptr<Object>
BlePhy::GetAntenna() const
{
    NS_LOG_FUNCTION(this);
    return m_antenna;
}

void
BlePhy::SetTransmissionEndCallback(Callback<void, Ptr<const Packet>> callback)
{
    NS_LOG_FUNCTION(this);
    m_transmissionEnd = callback;
}

void
BlePhy::SetReceptionStartCallback(Callback<void> callback)
{
    NS_LOG_FUNCTION(this);
    m_ReceptionStart = callback;
}

bool
BlePhy::StartTx(Ptr<BleAirInterfacePacket> aip)
{
    NS_LOG_FUNCTION(this);
    if (GetState() == BlePhy::State::TX)
    {
        ChangeState(BlePhy::State::TX_BUSY);
        Ptr<BleSpectrumSignalParameters> txParams = Create<BleSpectrumSignalParameters>();
        txParams->duration = Seconds((aip->GetSize() - 1) * 8 / m_bitrate);
        txParams->aip = aip;
        txParams->txPhy = GetObject<SpectrumPhy>();
        SetTxPowerSpectralDensity(m_channelIndex, m_power);
        txParams->psd = m_txPsd;
        txParams->txAntenna = m_antenna;
        txParams->SetChannel(m_channelIndex);
        NS_ASSERT(m_channel);
        m_channel->StartTx(txParams);
        Simulator::Schedule(txParams->duration, &BlePhy::EndTx, this, txParams);
        NS_LOG_INFO("EndTx event scheduled in: " << txParams->duration);
        return true;
    }
    return false;
}

void
BlePhy::EndTx(Ptr<BleSpectrumSignalParameters> params)
{
    NS_LOG_FUNCTION(this);
    ChangeState(BlePhy::State::IDLE);

    NS_ASSERT(GetBBManager()->GetActiveLinkManager());
    GetBBManager()->GetActiveLinkManager()->HandleTxDone();
    NS_LOG_INFO("Packet transmission done");
    NotifyMonitorSniffTx(params->aip->GetProtocolDataUnit(), params->GetChannel());
    m_transmissionEnd(params->aip->GetBlePhyChannelPdu()->GetProtocolDataUnit());
}

void
BlePhy::StartRx(Ptr<SpectrumSignalParameters> params)
{
    NS_LOG_FUNCTION(this);
    if (GetState() != BlePhy::State::RX_BUSY) // m_receiver
    {
        NS_LOG_INFO("Cannot start receiving without being in receive state.");
        return;
    }

    NS_LOG_INFO("Receiving starts now");
    // update BER
    UpdateBer();
    // do something with params
    Ptr<BleSpectrumSignalParameters> sfParams = DynamicCast<BleSpectrumSignalParameters>(params);
    // add power to received power
    Simulator::Schedule(params->duration, &BlePhy::EndNoise, this, params->psd);
    *m_receivingPower += *params->psd;
    // m_ReceptionStart();
    if (!sfParams)
    {
        NS_LOG_WARN("RX_VECTOR is empty!");
        return;
    }

    // Stop receiving if the packet is not for me
    bool isForMe = GetLinkController()->StartReceivePreamble(sfParams->aip->GetBleAccessAddress());
    if (!isForMe)
    {
        NS_LOG_INFO("Receiving stops now");

        int temp = 0;
        for (auto& it : m_params)
        {
            if (it == params)
            {
                m_params.erase(m_params.begin() + temp);
            }
            temp++;
        }
        ChangeState(BlePhy::State::IDLE);
        return;
    }

    uint8_t channel = sfParams->GetChannel();
    NS_LOG_UNCOND("packet channel = " << int(channel) <<", phy channel = " << int(GetChannelIndex()));
    // Choose highest SNR if multiple
    if (m_params.size() < 1)
    {
        m_params.push_back(sfParams);
        sfParams->SetBer(0);
        // generate ending event
        sfParams->SetEvent(Simulator::Schedule(sfParams->duration, &BlePhy::EndRx, this, sfParams));
    }
    else
    {
        // check if there is a collision
        sfParams->SetBer(0);
        sfParams->SetEvent(Simulator::Schedule(sfParams->duration, &BlePhy::EndRx, this, sfParams));
        for (auto& it : m_params)
        {
            if (it->GetChannel() == channel)
            {
                // Co-channel rejection:
                // 6 dB ==> 4.0
                // 11 dB ==> 12.6
                double ccrejection = 12.6;

                // if there is a collision,
                //   No problem if 6dB power difference,
                //   but other is corrupted;
                if (Integral(*it->psd) * ccrejection < Integral(*sfParams->psd))
                {
                    it->SetBer(10);
                }
                else
                {
                    // if 6dB lower power, there is no detection
                    if (Integral(*it->psd) > ccrejection * Integral(*sfParams->psd))
                    {
                        sfParams->SetBer(10);
                    }
                    else
                    {
                        // in all the other cases,
                        // the signal gets not detected,
                        // but the other packet is corrupted.
                        sfParams->SetBer(10);
                        it->SetBer(10);
                    }
                }
            }
        }
        m_params.push_back(sfParams);
    }
}

void
BlePhy::EndNoise(Ptr<SpectrumValue> sv)
{
    NS_LOG_FUNCTION(this);
    UpdateBer();
    *m_receivingPower -= *sv;
}

void
BlePhy::EndRx(Ptr<BleSpectrumSignalParameters> params)
{
    NS_LOG_FUNCTION(this);
    NS_LOG_INFO("Receiving stops now");
    // update BER
    UpdateBer();
    int temp = 0;
    for (auto& it : m_params)
    {
        if (it == params)
        {
            m_params.erase(m_params.begin() + temp);
        }
        temp++;
    }
    ChangeState(BlePhy::State::IDLE);
    // decide packet error or not
    // if(m_random->GetValue()>=per)
    NotifyMonitorSniffRx(params->aip->GetProtocolDataUnit(), params->GetChannel());
    if (params->GetBer() < 1)
    {
        // no packet error
        GetLinkController()->ReceiveOk(params->aip);
    }
    else
    {
        // packet error
        GetLinkController()->ReceiveError(params->aip);
    }
}

BlePhy::State
BlePhy::GetState()
{
    return m_currentState;
}

void
BlePhy::ChangeState(BlePhy::State state)
{
    NS_LOG_FUNCTION(this << m_currentState << state);
    switch (m_currentState)
    {
    case IDLE:
        NS_ASSERT(state != TX_BUSY);
        NS_ASSERT(state != RX_BUSY);
        m_currentState = state;
        break;
    case TX:
        NS_ASSERT(state != RX);
        NS_ASSERT(state != RX_BUSY);
        m_currentState = state;
        break;
    case RX:
        NS_ASSERT(state != TX);
        NS_ASSERT(state != TX_BUSY);
        m_currentState = state;
        break;
    case TX_BUSY:
        NS_ASSERT(state != RX);
        NS_ASSERT(state != RX_BUSY);
        NS_ASSERT(state != TX);
        m_currentState = state;
        break;
    case RX_BUSY:
        NS_ASSERT(state != TX);
        NS_ASSERT(state != TX_BUSY);
        NS_ASSERT(state != RX);
        m_currentState = state;
        break;
    default:
        NS_LOG_ERROR(" Current PHY state is not part of the FSM ");
        m_currentState = state;
        break;
    }
}

void
BlePhy::SetBandwidth(uint32_t bandwidth)
{
    NS_LOG_FUNCTION(this);
    m_bandWidth = bandwidth;
}

void
BlePhy::SetChannelIndex(uint8_t channelIndex)
{
    NS_LOG_FUNCTION(this << channelIndex);
    m_channelIndex = channelIndex;
    SetChannel(GetLinkController()->GetChannelBasedOnChannelIndex(channelIndex));
}

uint8_t
BlePhy::GetChannelIndex() const
{
    return m_channelIndex;
}

bool
BlePhy::PrepareTX(Ptr<BleAirInterfacePacket> aip)
{
    NS_LOG_FUNCTION(this);

    // Can only be the case if coming from IDLE or TX
    if (m_currentState == IDLE || m_currentState == TX)
    {
        this->ChangeState(TX);
        SetReceiverMode(false);
        // Schedule TX on event
        Simulator::Schedule(MicroSeconds(TX_PREP_TIME), &BlePhy::StartTx, this, aip);
        // Manage battery?
        return true;
    }
    else
    {
        return false;
    }
}

bool
BlePhy::PrepareRX()
{
    NS_LOG_FUNCTION(this);

    // Can only be the case if current state is RX or IDLE
    if (m_currentState == RX || m_currentState == IDLE)
    {
        this->ChangeState(RX);
        Simulator::Schedule(MicroSeconds(RX_PREP_TIME),
                            &BlePhy::ChangeState,
                            this,
                            BlePhy::State::RX_BUSY);
        SetReceiverMode(true);
        // Reset look for preamble timer
        return true;
    }
    else
    {
        return false;
    }
}

bool
BlePhy::SetIdle()
{
    NS_LOG_FUNCTION(this);
    // Delete possible scheduled events

    m_currentState = IDLE;
    SetReceiverMode(false);
    return true;
}

void
BlePhy::UpdateBer()
{
    const double BOLTZMANN = 1.3803e-23; // boltzman
    const double TEMPERATURE = 273;      // temperature
    double timeNow = Simulator::Now().GetSeconds();
    for (auto& i : m_params)
    {
        uint8_t paramsChannelIndex = i->GetChannel();
        if (m_channelIndex == paramsChannelIndex)
        {
            int m_bitErrors = 0;
            // calculate SNR
            Ptr<SpectrumValue> noise = m_receivingPower->Copy();
            *noise -= *i->psd;
            uint32_t channel = i->GetChannel();
            double snr = (*i->psd)[channel + 3] / ((*noise)[channel + 3] + BOLTZMANN * TEMPERATURE);
            // getBER
            long double berEs = m_errorModel->GetBER(snr);
            int bits = (timeNow - m_lastCheck) * m_bitrate / 4;
            // Divided by 4 to compensate for higher bitrate
            //  (see other remark at bitrate instantiation)
            for (int it = 0; it < bits; it++)
            {
                if (m_random->GetValue() < berEs)
                {
                    // calculate numbers of biterrors
                    m_bitErrors += 1;
                }
            }
            i->SetBer(m_bitErrors + i->GetBer());
        }
    }
    m_lastCheck = timeNow;
}

void
BlePhy::SetReceiverMode(bool receiver)
{
    m_receiver = receiver;
}

// void
// BlePhy::NotifyTxBegin(WifiConstPsduMap psdus, double txPowerW)
// {
//     if (!m_phyTxBeginTrace.IsEmpty())
//     {
//         for (const auto& psdu : psdus)
//         {
//             for (auto& mpdu : *PeekPointer(psdu.second))
//             {
//                 m_phyTxBeginTrace(mpdu->GetProtocolDataUnit(), txPowerW);
//             }
//         }
//     }
// }

// void
// BlePhy::NotifyTxEnd(WifiConstPsduMap psdus)
// {
//     if (!m_phyTxEndTrace.IsEmpty())
//     {
//         for (const auto& psdu : psdus)
//         {
//             for (auto& mpdu : *PeekPointer(psdu.second))
//             {
//                 m_phyTxEndTrace(mpdu->GetProtocolDataUnit());
//             }
//         }
//     }
// }

// void
// BlePhy::NotifyTxDrop(Ptr<const WifiPsdu> psdu)
// {
//     if (!m_phyTxDropTrace.IsEmpty())
//     {
//         for (auto& mpdu : *PeekPointer(psdu))
//         {
//             m_phyTxDropTrace(mpdu->GetProtocolDataUnit());
//         }
//     }
// }

// void
// BlePhy::NotifyRxBegin(Ptr<BleAirInterfacePacket> aip)
// {
//     if (!m_phyRxBeginTrace.IsEmpty())
//     {
//         m_phyRxBeginTrace(aip);
//     }
// }

// void
// BlePhy::NotifyRxEnd(Ptr<const WifiPsdu> psdu)
// {
//     if (psdu && !m_phyRxEndTrace.IsEmpty())
//     {
//         for (auto& mpdu : *PeekPointer(psdu))
//         {
//             m_phyRxEndTrace(mpdu->GetProtocolDataUnit());
//         }
//     }
// }

// void
// BlePhy::NotifyRxDrop(Ptr<const WifiPsdu> psdu, WifiPhyRxfailureReason reason)
// {
//     if (psdu && !m_phyRxDropTrace.IsEmpty())
//     {
//         for (auto& mpdu : *PeekPointer(psdu))
//         {
//             m_phyRxDropTrace(mpdu->GetProtocolDataUnit(), reason);
//         }
//     }
// }

void
BlePhy::NotifyMonitorSniffTx(Ptr<const Packet> packet, uint8_t channel)
{
    if (!m_phyMonitorSniffTxTrace.IsEmpty())
    {
        m_phyMonitorSniffTxTrace(packet, channel);
    }
}

void
BlePhy::NotifyMonitorSniffRx(Ptr<const Packet> packet, uint8_t channel)
{
    if (!m_phyMonitorSniffRxTrace.IsEmpty())
    {
        m_phyMonitorSniffRxTrace(packet, channel);
    }
}

} // namespace ns3
