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

#ifndef BLE_LINK_CONTROLLER_H
#define BLE_LINK_CONTROLLER_H

#include "ble-air-interface-packet.h"
#include "ble-phy-channel-pdu.h"

#include <ns3/callback.h>
#include <ns3/constants.h>
#include <ns3/generic-phy.h>
#include <ns3/object.h>
#include <ns3/packet.h>
#include <ns3/pointer.h>
#include <ns3/spectrum-channel.h>
#include <ns3/traced-callback.h>

namespace ns3
{

class BleNetDevice;
class BleBBManager;
class BleLinkManager;
class BlePhy;

/**
 * \brief Implementation for the Link Controller of the BLE protocol
 * \ingroup ble
 */
class BleLinkController : public Object
{
  public:
    BleLinkController();
    ~BleLinkController();

    static TypeId GetTypeId();

    /**
     * \param netDevice the associated net device
     */
    void SetNetDevice(Ptr<BleNetDevice> netDevice);
    /**
     * \return the associated net device
     */
    Ptr<BleNetDevice> GetNetDevice() const;
    /**
     * \param phy the related BLE PHY
     */
    void SetPhy(Ptr<BlePhy> phy);
    /**
     * \return the related BLE PHY
     */
    Ptr<BlePhy> GetPhy() const;
    /**
     * \param bbManager the associated baseband manager
     */
    void SetBBManager(Ptr<BleBBManager> bbManager);
    /**
     * \return the associated baseband manager
     */
    Ptr<BleBBManager> GetBBManager() const;
    /**
     * Set the associated channels.
     *
     * \param allChannels
     */
    void SetAllChannels(std::vector<Ptr<SpectrumChannel>> allChannels);
    /**
     * Return the associated channel based on the channel index.
     *
     * \param channelIndex
     * \return the corresponding channel
     */
    Ptr<SpectrumChannel> GetChannelBasedOnChannelIndex(uint8_t channelIndex) const;

    /**
     * \param pdu the next LL Physical Channel PDU to be transmitted
     */
    void SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu);
    /**
     * \return the next LL Physical Channel PDU to be transmitted
     */
    Ptr<BlePhyChannelPdu> GetCurrentPdu() const;

    /**
     * \param count the retransmission count
     */
    void SetRetransmissionCount(uint8_t count);
    /**
     * \return the retransmission count
     */
    uint8_t GetRetransmissionCount() const;
    /**
     * Set the time that device tried to send a packet for the first time
     *
     * \param time the time of first sent packet
     */
    void SetStartTimePacket(Time time);
    /**
     * \return the time of first sent packet
     */
    Time GetStartTimePacket() const;

    /**
     * Transmit the current packet
     */
    // void StartTransmissionNoArgs();
    /**
     * Transmit the packet from the active link manager buffer
     *
     * \param lm the active link manager
     */
    void SendAirInterfacePacket(Ptr<BleLinkManager> lm);

    /**
     * Prepare for the reception after the transmission
     *
     * \param lm the active link manager
     */
    void PrepareForReception(Ptr<BleLinkManager> lm);

    /**
     * Set the callback when the packet is correctly received.
     */
    void SetCheckedAckCallback(Callback<void, Ptr<Packet>> callback);
    /**
     * Set the callback when the packet is received wrongly.
     */
    void SetCheckedAckErrorCallback(Callback<void, Ptr<Packet>> callback);
    /**
     * Trace callback for receiving a packet.
     */
    void SetGenericPhyTxStartCallback(GenericPhyTxStartCallback cb);

    /**
     * Parse the Access address of a received packet.
     * 
     * \param accessAddress the Access address of the received LL air interface packet
    */
    bool StartReceivePreamble(BleAccessAddress accessAddress);
    /**
     * Parse the Access address and check if a received packet is CRC correct
     *
     * \param aip the received LL air interface packet
     */
    void ReceiveOk(Ptr<BleAirInterfacePacket> aip);
    /**
     * Handle the packet that is errorly received.
     *
     * \param aip the received LL air interface packet
     */
    void ReceiveError(Ptr<BleAirInterfacePacket> aip);

  private:
    void DoDispose() override;

    /**
     * Transmit the input LL air interface packet.
     *
     * \param aip the air interface packet to be transmitted
     * \param ackPacket
     * \return true if successfully transmitted
     */
    bool StartTransmission(Ptr<BleAirInterfacePacket> aip, bool ackPacket);

    Ptr<BleNetDevice> m_netDevice;      //!< associated net device
    Ptr<BlePhy> m_phy;                  //!< associated BLE PHY
    Ptr<BlePhyChannelPdu> m_currentPkt; //!< packet that is currently being transmitted
    uint8_t m_retransmissionCount;      //!< number of retransmissions of current packet
    Time m_startTimePacket; //!< time that device tried to send a packet for the first time
    Time m_lastSend;        //!< time at which was last transmission
    std::vector<Ptr<SpectrumChannel>> m_allChannels; //!< associated channels

    Callback<void, Ptr<Packet>> m_ackChecked;      //!< callback if packet received correcly
    Callback<void, Ptr<Packet>> m_ackCheckedError; //!< callback if packet received wrongly
    GenericPhyTxStartCallback
        m_phyMacTxStartCallback; //!< callback to fire if the link changes state (up or down)

    // TracedCallback<Ptr<const BlePhyChannelPdu>> m_llTxTrace; //!< Trace Callback function
};

} // namespace ns3

#endif /* BLE_LINK_CONTROLLER_H */
