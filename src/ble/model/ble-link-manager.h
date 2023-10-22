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

#ifndef BLE_LINK_MANAGER_H
#define BLE_LINK_MANAGER_H

#include "ble-link.h"
#include "ble-phy-channel-pdu.h"
#include "ble-queue-disc-item.h"
#include "constants.h"

#include "ns3/ble-access-address.h"
#include "ns3/callback.h"
#include "ns3/drop-tail-queue.h"
#include "ns3/generic-phy.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/packet.h"
#include "ns3/pointer.h"
#include "ns3/ptr.h"
#include "ns3/simulator.h"
#include "ns3/traced-callback.h"

namespace ns3
{

template <typename Item>
class DropTailQueue;

class BleBBManager;
class BleLinkController;
class BleNetDevice;

/**
 * \brief Link Layer state machine
 * \ingroup ble
 *
 * Handle scanning, advertising and connection of BLE devices.
 */
class BleLinkManager : public Object
{
  public:
    /**
     * The state of the Link Layer
     */
    enum State
    {
        STANDBY,
        ADVERTISER,
        SCANNER,
        INITIATOR,
        SLAVE,
        MASTER
    };

    /**
     * The role of this device in the corresponding link
     */
    enum Role
    {
        SLAVE_ROLE,
        MASTER_ROLE,
        STANDBY_ROLE,
        CONNECTIONLESS_ROLE
    };

    BleLinkManager();
    ~BleLinkManager();

    static TypeId GetTypeId();

    /**
     * Set the state of Link Layer
     *
     * \param state the state of the LL to be set
     */
    void SetState(State state);
    /**
     * Return the current state of Link Layer
     *
     * \return the current state of Link Layer
     */
    State GetState() const;
    /**
     * Transfer the Link Layer state machine to the next state
     */
    void NextState();

    /**
     * Setup a Link to a specific receiver with the role as expected role at the end of the setup
     * process. FYI, nbConnectionInterval == 0 means random connectioninterval
     *
     * \param myRole the expected role of the device
     * \param otherLinkManager the link manager of the peer device
     * \param scheduled whether the connection parameters are preset or not
     * \param nbTxWindowOffset transmitWindowOffset
     * \param nbConnectionInterval connInterval
     */
    void SetupLink(Role myRole,
                   Ptr<BleLinkManager> otherLinkManager,
                   bool scheduled,
                   uint32_t nbTxWindowOffset,
                   uint32_t nbConnectionInterval);
    /**
     * Setup a Link to multiple receivers as a master role.
     *
     * \param otherLinkManager the link manager of the peer device
     * \param scheduled whether the connection parameters are preset or not
     * \param nbTxWindowOffset transmitWindowOffset
     * \param nbConnectionInterval connInterval
     * \param collAvoid collision avoidance offset
     */
    void SetupLink(std::vector<Ptr<BleLinkManager>> otherLinkManagers,
                   bool scheduled,
                   uint32_t nbTxWindowOffset,
                   uint32_t nbConnectionInterval,
                   bool collAvoid);
    /**
     * \return whether the link manager associated with a link or not
     */
    bool IsConnected() const;
    /**
     * Associate the link manager to a given link
     *
     * \param link the link to be associated
     */
    void SetAssociatedLink(Ptr<BleLink> link);
    /**
     * Return the link that the link manager associated to
     *
     * \return the associated link
     */
    Ptr<BleLink> GetAssociatedLink() const;

    /**
     * Associate a baseband manager to the link manager
     *
     * \param bbm baseband manager to be associated
     */
    void SetBBManager(Ptr<BleBBManager> bbm);
    /**
     * Return the baseband manager of this device
     *
     * \return the associated baseband manager
     */
    Ptr<BleBBManager> GetBBManager() const;

    /**
     * Return the transmit queue.
     *
     * \return the queue stores the packets to be transmitted
     */
    Ptr<DropTailQueue<BleQueueDiscItem>> GetQueue();

    /**
     * Returns the last Time that the connection was established.
     * This equals the end of the last CONNECT_IND PDU that was received.
     *
     * \return the last connection established time
     */
    Time GetLastTimeConnectionEstablished() const;
    /**
     * Record the last connection established time.
     *
     * \param lastTime the received time of the CONNECT_IND PDU
     */
    void SetLastTimeConnectionEstablished(Time lastTime);

    /**
     * Returns the start of the previous transmit window.
     *
     * \return the start time of the previous TxWindow
     */
    Time GetLastTxWindowTime() const;
    /**
     * Record the last TxWindow start time.
     *
     * \param lastTime the start time of the TxWindow
     */
    void SetLastTxWindowTime(Time lastTime);
    /**
     * Returns the next time that the device can send a packet over the associated link.
     * Also, this time is set to be the beginning of the last TxWindow and will be used for
     * the calculation of the next TxWindow.
     */
    Time GetNextTxWindowTime() const;
    /**
     * Check if the input time is within the TxWindow that was last calculated.
     *
     * \param thisTime the time to be checked
     * \return true if 'thisTime' is inside the TxWindow
     */
    bool IsInsideLastTxWindow(Time thisTime);
    /**
     * Start the next TxWindow.
     */
    void StartTxWindow();
    /**
     * End the current TxWindow.
     */
    void EndTxWindow();
    /**
     * Prepare for the next TxWindow.
     */
    void PrepareNextTxWindow();

    /**
     * Collect the next pdu to be transmitted.
     *
     * \param pdu the next pdu to be transmitted
     */
    void SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu);
    /**
     * Return the next pdu to be transmitted.
     *
     * \return the next transmitted pdu
     */
    Ptr<BlePhyChannelPdu> GetCurrentPdu() const;
    /**
     * Transmit the next pdu.
     */
    void SendNextPdu();

    /**
     *
     */
    void HandleTxDone();

    /**
     * \param md the MD bit of the received PDU
     */
    void SetPeerHasMoreData(bool md);
    /**
     * \return the MD bit of the received PDU
     */
    bool GetPeerHasMoreData() const;

    /**
     * \param keepAliveActive if true: SLAVE will answer so the connection is not lost event if
     * there is no data to send.
     */
    void SetKeepAliveActive(bool keepAliveActive);

    /**
     * \return true if the device needs to send at least one packet in this TxWindow, even though it
     * has no data in the queue
     */
    bool NeedToSendAtLeastOne();

    /**
     * \param md the last MD bit that this device send to peer.
     */
    void SetMyLastMD(bool md);
    /**
     * \return the last MD bit that this device send to peer.
     */
    bool GetMyLastMD() const;

    /**
     * \return true if TX new data
     */
    bool ManageSeqNumTx();
    /**
     * \return true if RX new data
     */
    bool ManageSeqNumRx();

    /**
     * \param sn the SN bit in the PDU to be transmitted
     */
    void SetSN(bool sn);
    /**
     * \param nesn the NESN bit the PDU to be transmitted
     */
    void SetNESN(bool nesn);
    /**
     * \param hopIncrement used for channel selection algorithm (should be a random number)
     */
    void SetHopIncrement(uint8_t hopIncrement);
    /**
     * Channel Selection algorithm
     */
    void ManageChannelSelection();
    /**
     * Check if the input channel is in the channel map.
     *
     * \param channelIndex channel index to be checked
     * \return true if is one of the used channels
     */
    bool IsUsedChannel(uint8_t channelIndex) const;
    /**
     * Set the used channels.
     *
     * \param usedChannels used channels from the channel map
     */
    void SetUsedChannels(std::vector<uint8_t> usedChannels);
    /**
     * \return the used channels
     */
    uint8_t GetCurrentChannelIndex() const;

    /**
     * \param cntr
     */
    void SetAdvSleepCounter(uint16_t cntr);
    /**
     * \param maxCounter
     */
    void SetMaxAdvSleep(uint16_t maxCounter);
    /**
     * \param collAvoid
     */
    void SetAdvCollisionAvoidance(bool collAvoid);

    void DoDispose() override;

  private:
    Ptr<DropTailQueue<BleQueueDiscItem>> m_queue; //!< queue for PDUs to be transmitted on the link
    Ptr<BleBBManager> m_bbManager;                //!< associated baseband manager
    Ptr<BlePhyChannelPdu> m_currentPdu;           //!< the PDU to be transmitted next
    bool m_currentIsDummy;                        //!< true if there is no data in the current PDU

    bool m_firstTxWindowDone; //!< false as long as no TxWindow has ended since last connection
                              //!< establishment.
                              //!< This value is set to false by SetLastTimeConnectionEstablished(),
                              //!< and set to true by SetLastTxWindowTime()

    EventId m_nextWindow;                 //!< next TxWindow
    EventId m_endOfCurrentWindow;         //!< end of current TxWindow
    State m_currentState;                 //!< current LL state
    Role m_expectedRole;                  //!< expected role of the device in the associated link
    Ptr<BleLink> m_associatedLink;        //!< the associated link
    Time m_lastTimeConnectionEstablished; //!< the received time of last CONNECT_IND
    Time m_lastTxWindowTime;              //!< the start time of the last TxWindow

    uint16_t m_advSleepCounter; //!< Keeps track of the number of advertising events in which this
                                //!< link manager cannot send a packet.
                                //!< Only valid if broadcastCollisionAvoidance is enabled.
    uint16_t m_advSleepMax; //!< max number of advertising events in which this link manager cannot
                            //!< send a packet
    bool m_broadcastCollisionAvoidance; //!<

    // Scheduling parameters
    Time m_connInterval;              //!< connection interval
    uint16_t m_connPeripheralLatency; //!< number of subrated connection events that Peripheral is
                                      //!< not required to listen.
    Time m_connSupervisionTimeout; //!< Max time between two received Data PDUs before connection is
                                   //!< considered lost
    uint16_t m_connEventCounter;   //!< the counter for the connection events
    Time m_txWindowOffset;         //!< transmit window offset
    Time m_txWindowSize;           //!< transmit window size

    /// Local flow control parameters
    bool m_nextExpectedSeqNum; //!< next expected sequence number in local
    bool m_seqNum;             //!< sequence number in local
    bool m_peerHasMoreData;    //!< MD bit of the received PDU
    bool m_onePacketSend;      //!< true if there was one packet send inside this TxWindow
    bool m_keepAliveActive;    //!<
    bool m_lastMD;             //!< MD bit of the PDU transmitted last time

    uint8_t m_lastUnmappedChannelIndex;  //!< unmapped channel index for previous connection event
    uint8_t m_unmappedChannelIndex;      //!< unmapped channel index for current connection event
    uint8_t m_hopIncrement;              //!< hop increment
    uint8_t m_dataChannelIndex;          //!< data channel index for the connection event
    std::vector<uint8_t> m_usedChannels; //!< used channels in the channel map
};

} // namespace ns3

#endif /* BLE_LINK_MANAGER_H */
