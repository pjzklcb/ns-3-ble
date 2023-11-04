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

#ifndef BLE_PHY_H
#define BLE_PHY_H

#include "ble-air-interface-packet.h"
#include "ble-error-model.h"
#include "ble-link-controller.h"
#include "ble-spectrum-signal-parameters.h"
#include "constants.h"

#include "ns3/event-id.h"
#include "ns3/nstime.h"
#include "ns3/packet.h"
#include "ns3/random-variable-stream.h"
#include "ns3/spectrum-channel.h"
#include "ns3/spectrum-phy.h"

namespace ns3
{

const int NB_BANDS = 40;
const double BANDWIDTH = 2e6;
const double TX_PREP_TIME = 1;
// time needed to start up transmitter in microseconds
const double RX_PREP_TIME = 1;
// time needed to start up receiver in microseconds

class SpectrumChannel;
class MobilityModel;
class AntennaModel;
class SpectrumValue;
class SpectrumModel;
class NetDevice;
struct SpectrumSignalParameters;

class BleBBManager;

/**
 * \brief BLE PHY layer model
 * \ingroup ble
 *
 */
class BlePhy : public SpectrumPhy
{
  public:
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;

    BlePhy();
    ~BlePhy();

    /**
     * State of the transceiver
     */
    enum State
    {
        IDLE,
        TX,
        TX_BUSY,
        RX,
        RX_BUSY
    };

    /**
     * Set the associated NetDevice
     *
     * \param device the NetDevice
     */
    void SetDevice(Ptr<NetDevice> device);
    /**
     * Set the mobility model associated with this device.
     *
     * \param mobility the mobility model
     */
    void SetMobility(Ptr<MobilityModel> mobility);
    /**
     * Set the channel attached to this device.
     *
     * \param channel the channel
     */
    void SetChannel(Ptr<SpectrumChannel> channel);

    /**
     * Get the associated NetDevice
     *
     * \return the associated NetDevice
     */
    Ptr<NetDevice> GetDevice() const;
    /**
     * Get the associated baseband manager
     *
     * \return the associated baseband manager
     */
    Ptr<BleBBManager> GetBBManager() const;
    /**
     * Get the associated link controller
     *
     * \return the associated link controller
     */
    Ptr<BleLinkController> GetLinkController() const;
    /**
     * Get the associated MobilityModel
     *
     * \return the associated MobilityModel
     */
    Ptr<MobilityModel> GetMobility() const;
    /**
     * Get the used channel
     *
     * \return the used channel
     */
    Ptr<SpectrumChannel> GetChannel() const;

    /**
     * \return the SpectrumModel that this SpectrumPhy expects to be used for all SpectrumValues
     * that are passed to StartRx. If 0 is returned, it means that any model will be accepted.
     */
    Ptr<const SpectrumModel> GetRxSpectrumModel() const;
    void SetRxSpectrumModel(Ptr<const SpectrumModel> model);

    /**
     * Set the Tx power spectrum by setting channel and power
     *
     * \param channeloffset number of channel used
     * \param power total radiated power
     */
    void InitTxPowerSpectralDensity(uint8_t channeloffset, double power);
    void SetTxPowerSpectralDensity(uint8_t channeloffset, double power);

    /**
     * Get the AntennaModel used by the NetDevice for reception
     *
     * \return the AntennaModel used by the NetDevice for reception
     */
    Ptr<Object> GetAntenna() const;
    void SetAntenna(Ptr<AntennaModel> a);

    /**
     * Indicate the transmit starts.
     *
     * \param aip the air interface packet to be transmitted
     */
    bool StartTx(Ptr<BleAirInterfacePacket> aip);
    /**
     * Indicate the transmission is done.
     *
     * \param params the transmit spectrum signal parameters
     */
    void EndTx(Ptr<BleSpectrumSignalParameters> params);
    /**
     * Notify the SpectrumPhy instance of an incoming signal
     *
     * \param params the parameters of the signals being received
     */
    void StartRx(Ptr<SpectrumSignalParameters> params);
    /**
     * Verify if packet is correctly received.
     *
     * \param params the parameters of the signals being received
     */
    void EndRx(Ptr<BleSpectrumSignalParameters> params);
    void EndNoise(Ptr<SpectrumValue> sv);

    /**
     *
     */
    void SetReceiverMode(bool receiver);

    void SetChannelIndex(uint8_t channelIndex);
    uint8_t GetChannelIndex() const;
    void SetPower(double power);
    void SetBandwidth(uint32_t bandwidth);

    /**
     * Get the PHY state.
     *
     * \return the current PHY state
     */
    BlePhy::State GetState();
    /**
     * Change the PHY state.
     *
     * \param state the PHY state that changes to
     */
    void ChangeState(BlePhy::State state);
    /**
     * Return to the IDLE state and turn transceiver off.
     */
    bool SetIdle();

    /**
     * Startup transmitter and change state to TX for transmission.
     *
     * \param aip the link layer air interface packet
     *
     * \return true if the PHY state successfully changes to TX
     */
    bool PrepareTX(Ptr<BleAirInterfacePacket> aip);

    /**
     * Startup receiver and change state to RX to look for preamble
     *
     * \return true if the PHY state successfully changes to RX
     */
    bool PrepareRX();

    /**
     *
     */
    void SetTransmissionEndCallback(Callback<void, Ptr<const Packet>> callback);

    /**
     *
     */
    void SetReceptionStartCallback(Callback<void> callback);

    /**
     *
     */
    void SetReceptionEndCallback(Callback<void, Ptr<Packet>, bool> callback);

    /**
     *
     */
    void SetReceptionErrorCallback(Callback<void> callback);

    // /**
    //  * Public method used to fire a PhyTxBegin trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param psdus the PSDUs being transmitted (only one unless DL MU transmission)
    //  * \param txPowerW the transmit power in Watts
    //  */
    // void NotifyTxBegin(WifiConstPsduMap psdus, double txPowerW);
    // /**
    //  * Public method used to fire a PhyTxEnd trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param psdus the PSDUs being transmitted (only one unless DL MU transmission)
    //  */
    // void NotifyTxEnd(WifiConstPsduMap psdus);
    // /**
    //  * Public method used to fire a PhyTxDrop trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param psdu the PSDU being transmitted
    //  */
    // void NotifyTxDrop(Ptr<const WifiPsdu> psdu);
    // /**
    //  * Public method used to fire a PhyRxBegin trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param aip the received air interface packet
    //  */
    // void NotifyRxBegin(Ptr<BleAirInterfacePacket> aip);
    // /**
    //  * TracedCallback signature for PhyRxBegin trace source.
    //  *
    //  * \param aip the received air interface packet
    //  */
    // typedef void (*PhyRxBeginTracedCallback)(Ptr<BleAirInterfacePacket> aip);
    // /**
    //  * Public method used to fire a PhyRxEnd trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param psdu the PSDU being transmitted
    //  */
    // void NotifyRxEnd(Ptr<const WifiPsdu> psdu);
    // /**
    //  * Public method used to fire a PhyRxDrop trace.
    //  * Implemented for encapsulation purposes.
    //  *
    //  * \param psdu the PSDU being transmitted
    //  * \param reason the reason the packet was dropped
    //  */
    // void NotifyRxDrop(Ptr<const WifiPsdu> psdu, WifiPhyRxfailureReason reason);

    /**
     * Public method used to fire a MonitorSniffer trace for a BLE LL packet being transmitted.
     * Implemented for encapsulation purposes.
     *
     * \param packet the BLE Packet except the preamble being transmitted
     * \param channel the used channel
     */
    void NotifyMonitorSniffTx(Ptr<const Packet> packet, uint8_t channel);
    /**
     * TracedCallback signature for monitor mode transmit events.
     *
     * \param packet the BLE Packet except the preamble being transmitted
     * \param channel the used channel
     */
    typedef void (*MonitorSnifferTxTracedCallback)(Ptr<const Packet> packet, uint8_t channel);
    /**
     * Public method used to fire a MonitorSniffer trace for a BLE LL packet being received.
     * Implemented for encapsulation purposes.
     *
     * \param packet the BLE Packet except the preamble being received
     * \param channel the used channel
     */
    void NotifyMonitorSniffRx(Ptr<const Packet> packet, uint8_t channel);
    /**
     * TracedCallback signature for monitor mode receive events.
     *
     * \param packet the BLE Packet except the preamble being received
     * \param channel the used channel
     */
    typedef void (*MonitorSnifferRxTracedCallback)(Ptr<const Packet> packet, uint8_t channel);

  private:
    /**
     * Create spectrumValues for BLE signal
     *
     * \param channeloffset tells system where signal is situated in spectrum
     * \param power tells system how strong the signal is (in W)
     *
     * \return spectrum value for BLE signal
     */
    void CreateTxPowerSpectralDensity(uint32_t channeloffset, double power);

    /**
     * Update the BER for all receiving transmissions based on latest information
     */
    void UpdateBer();

    Ptr<NetDevice> m_netDevice;     // upper layer
    Ptr<MobilityModel> m_mobility;  // position
    Ptr<SpectrumChannel> m_channel; // channel to transmit on
    Ptr<SpectrumValue> m_txPsd;     // Current transmit psd
    Ptr<AntennaModel> m_antenna;    // antenna to be used
    bool m_receiver;                // whether or not this physical layer
                                    // is a sender or receiver
                                    // (only monodirectional traffic)
    double m_bandWidth;             // bandwith
    double m_bitrate;               // bitrate
    double m_power;                 // power of transmission
    uint8_t m_channelIndex;         // channel to transmit on
    double m_bitErrors[40];         // biterrors collected
    std::vector<Ptr<BleSpectrumSignalParameters>> m_params;
    // all transmissions that are happening at the moment
    EventId m_events[40];                         // current receiving events for sending
    double m_lastCheck;                           // last time check
    Ptr<SpectrumValue> m_receivingPower;          // all the power at the receiving antenna
    Ptr<BleErrorModel> m_errorModel;              // error model for this device
    Ptr<UniformRandomVariable> m_random;          // determines whether received package
                                                  // is lost are not
    Ptr<UniformRandomVariable> m_channelSelector; // selects the channel
    // callbackfunctions
    Callback<void, Ptr<const Packet>> m_transmissionEnd;
    Callback<void> m_ReceptionStart;

    BlePhy::State m_currentState;

    TracedCallback<Ptr<BleAirInterfacePacket>>
        m_phyRxBeginTrace; //!< Trace source recording the RX beginning time
    TracedCallback<Ptr<const Packet>, uint8_t>
        m_phyMonitorSniffTxTrace; //!< Trace source simulating a BLE device in monitor mode sniffing
                                  //!< all transmitted frames
    TracedCallback<Ptr<const Packet>, uint8_t>
        m_phyMonitorSniffRxTrace; //!< Trace source simulating a BLE device in monitor mode sniffing
                                  //!< all received frames
};

} // namespace ns3

#endif /* BLE_PHY_H */
