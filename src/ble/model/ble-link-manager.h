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
        ADVERTISING,
        SCANNING,
        INITIATING,
        SLAVE,
        MASTER
    };

    /**
     * The role of this device in the corresponding link
     */
    enum Role
    {
        LL_PERIPHERAL_ROLE,
        LL_CENTRAL_ROLE,
        STANDBY_ROLE,
        CONNECTIONLESS_ROLE
    };

    BleLinkManager();
    ~BleLinkManager();

    static TypeId GetTypeId();

    /**
     * Set the state of Link Layer.
     *
     * \param state the state of the LL to be set
     */
    void SetState(State state);
    /**
     * Return the current state of Link Layer.
     *
     * \return the current state of Link Layer
     */
    State GetState() const;
    /**
     * Transfer the Link Layer state machine to the next state based on the exprected role.
     */
    void NextState();

    /**
     * Create and setup a Link to a specific receiver with the role as expected role at the end of
     * the setup process. FYI, connInterval == 0 means random connectioninterval
     *
     * \param accessAddress Access address of the link
     * \param connInterval connection interval
     * \param txWindowOffset transmit window offset
     * \param txWindowSize transmit window size
     */
    void SetupLink(BleAccessAddress accessAddress,
                   Time connInterval,
                   Time txWindowOffset,
                   Time txWindowSize);

    /**
     * Setup a link manager after the state transferred.
     *
     * \param role the expected role of the device
     */
    void SetupLinkManager(Role role);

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
     * Record the MAC address of the peer device.
     *
     * \param address the address of the peer device
     */
    void SetPeerAddress(Mac48Address address);
    /**
     * \return the MAC address of the peer device
     */
    Mac48Address GetPeerAddress() const;

    /**
     * Set the terminate timer once LL_TERMINATE_IND is queued or received.
     *
     * \param timer the initial value of terminate timer
     */
    void SetTerminateTimer(bool timer);
    /**
     * \return the current value of the terminate timer
     */
    bool GetTerminateTimer() const;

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
    Ptr<DropTailQueue<QueueItem>> GetQueue() const;
    /**
     * \return the used channels
     */
    uint8_t GetCurrentChannelIndex() const;

    /**
     * Returns the next time that the device can send a packet over the associated link.
     * Also, this time is set to be the beginning of the last TxWindow and will be used for
     * the calculation of the next TxWindow.
     */
    Time GetNextTxWindowTime() const;
    /**
     * Check if the input time is within the TxWindow that was last calculated.
     *
     * \param time the time to be checked
     * \return true if input time is inside the TxWindow
     */
    bool IsInsideConnEvent(Time time);
    /**
     * Prepare for the next TxWindow.
     */
    void PrepareTxWindow();
    /**
     * Start the next TxWindow.
     */
    void StartTxWindow();
    /**
     * End the current TxWindow.
     */
    void EndTxWindow();

    /**
     * Collect the next pdu to be transmitted.
     *
     * \param pdu the next pdu to be transmitted
     */
    void SetCurrentPdu(Ptr<BlePhyChannelPdu> pdu);
    /**
     * Return the next pdu to be transmitted.
     *
     * \return the next transmitted PDU
     */
    Ptr<BlePhyChannelPdu> GetCurrentPdu() const;

    /**
     * Transmit an advertising PDU.
     *
     * \param type the type of the Advertising PDU
     */
    void SendAdvPdu(BleLinkLayerHeader::BleAdvPduType type);
    /**
     * Transmit the next PDU.
     */
    void SendDataPdu();
    /**
     * Deal with the Link Layer when a transmission is finished.
     */
    void HandleTxDone();

    /**
     * Parse the LL header of an advertising PDU forwardup from the link controller.
     *
     * \param pdu the PDU with LL header and payload
     */
    void ReceiveAdvPdu(Ptr<const BlePhyChannelPdu> pdu);
    /**
     * Parse the LL header of a data PDU forwardup from the link controller.
     *
     * \param pdu the PDU with LL header and payload
     */
    void ReceiveDataPdu(Ptr<const BlePhyChannelPdu> pdu);

    /**
     * Start a connection setup by sending CONNECT_IND.
     */
    void StartConnSetup();
    /**
     * Start a connection event.
     */
    void StartConnEvent();

    /**
     * Excute termination procedure.
     */
    void DoTerminate();

    /**
     * Record the anchor point time.
     *
     * \param time the time of the first C->P packet in a connection event
     */
    void SetAnchorPoint(Time time);
    /**
     * Return the anchor point time.
     *
     * \return the time of the first C->P packet in the current connection event
     */
    Time GetAnchorPoint() const;

    /**
     * Channel Selection algorithm
     */
    void ChannelSelectionAlgorithm1();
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
     * \param hopIncrement used for channel selection algorithm (should be a random number)
     */
    void SetHopIncrement(uint8_t hopIncrement);

    /**
     * \param winSize the advertising window size.
     */
    void SetAdvWindow(Time winSize);
    /**
     * \return the advertising window size.
     */
    Time GetAdvWindow() const;
    /**
     * \param winPeriod the advertising window period.
     */
    void SetAdvPeriod(Time winPeriod);
    /**
     * \return the advertising window period.
     */
    Time GetAdvPeriod() const;
    /**
     * \param interval the interval between two ADV_INDs.
     */
    void SetAdvInterval(Time interval);
    /**
     * \return the interval between two ADV_INDs.
     */
    Time GetAdvInterval() const;

    /**
     * \param interval the interval between two scan windows.
     */
    void SetScanInterval(Time interval);
    /**
     * \return the interval between two scan windows.
     */
    Time GetScanInterval() const;
    /**
     * \param window the size of the scan window.
     */
    void SetScanWindow(Time window);
    /**
     * \return the size of the scan window.
     */
    Time GetScanWindow() const;

    /**
     * Assign a fixed random variable stream number to the random variables
     * used by this model.  Return the number of streams (possibly zero) that
     * have been assigned.
     *
     * \param stream first stream index to use
     *
     * \return the number of stream indices assigned by this model
     */
    int64_t AssignStreams(int64_t stream);

  private:
    void DoDispose() override;

    /**
     * Start an advertising window.
     */
    void StartAdvWindow();
    /**
     * Terminate advertising window.
     */
    void EndAdvWindow();

    /**
     * Start an advertising event.
     */
    void StartAdvEvent();
    /**
     * Start an advertising subevent on a particular channel.
     */
    void StartAdvSubEvent();
    /**
     * Terminate advertising event.
     */
    void EndAdvEvent();

    /**
     * Start the scan window.
     */
    void StartScanWindow();
    /**
     * End the scan window.
     */
    void EndScanWindow();

    /**
     * \return true if the device needs to send at least one packet in this TxWindow, even though it
     * has no data in the queue
     */
    bool NeedToSendAtLeastOne();
    /**
     * \param nesn the NESN bit of the received PDU
     * \return true if TX new data
     */
    bool ManageSeqNumTx(bool nesn);
    /**
     * \param sn the SN bit of the received PDU
     * \return true if RX new data
     */
    bool ManageSeqNumRx(bool sn);

    /**
     * \param md the MD bit of the received PDU
     */
    void SetPeerHasMoreData(bool md);
    /**
     * \return the MD bit of the received PDU
     */
    bool GetPeerHasMoreData() const;
    /**
     * \param md the last MD bit that this device send to peer.
     */
    void SetMyLastMD(bool md);
    /**
     * \return the last MD bit that this device send to peer.
     */
    bool GetMyLastMD() const;
    /**
     * \param sn the SN bit in the PDU to be transmitted
     */
    void SetSN(bool sn);
    /**
     * \param nesn the NESN bit the PDU to be transmitted
     */
    void SetNESN(bool nesn);

    Ptr<DropTailQueue<QueueItem>> m_queue; //!< queue for PDUs to be transmitted on the link
    Ptr<BleBBManager> m_bbManager;         //!< associated baseband manager
    Mac48Address m_peerAddress;            //!< MAC address of peer device
    State m_state;                         //!< current LL state
    Role m_expectedRole;                   //!< expected role of the device in the associated link
    std::vector<uint8_t> m_advChMap;       //!< primary advertising channel indices
    Ptr<BleLink> m_associatedLink;         //!< the associated link

    /// Advertising parameters
    EventId m_advWinStart; //!< advertising window start
    EventId m_advWinEnd;   //!< advertising window end
    Time m_advWindow;      //!< advertising window size;
    Time m_advPeriod;      //!< advertising window period; <= m_advWindow means always on
    EventId m_advStart;    //!< advertising start
    EventId m_advSubEvent; //!< advertising subevent on a particular channel
    EventId m_advEnd;      //!< advertising ends
    Time m_advInterval;    //!< advertising interval
    Ptr<UniformRandomVariable>
        m_advDelayJitter; //!< UniformRandomVariable to randomize the advDelay time

    /// Scanning parameters
    EventId m_scanStart; //!< scan window starts
    EventId m_scanEnd;   //!< scan window ends
    Time m_scanWindow;   //!< scan window
    Time m_scanInterval; //!< scan interval

    /// Connection event parameters
    bool m_firstTxWindowDone;           //!< false if no Tx Window has ended
    bool m_connEstablished;             //!< flag of connection establishment
    EventId m_txWindowStart;            //!< next TxWindow
    EventId m_txWindowEnd;              //!< end of current TxWindow
    EventId m_connEvent;                //!< connection event
    EventId m_rxEnd;                    //!< the end of the listen on the channel
    Time m_anchor;                      //!< the time of the anchor point
    Ptr<BlePhyChannelPdu> m_currentPdu; //!< the PDU to be transmitted next
    bool m_terminateTimer;              //!< termination timer

    uint8_t m_lastUnmappedChannelIndex;  //!< unmapped channel index for previous connection event
    uint8_t m_unmappedChannelIndex;      //!< unmapped channel index for current connection event
    uint8_t m_hopIncrement;              //!< hop increment
    uint8_t m_dataChannelIndex;          //!< data channel index for the connection event
    std::vector<uint8_t> m_usedChannels; //!< used channels in the channel map

    /// Local flow control parameters
    bool m_txNewData;     //!< true if the next TX will send new data
    bool m_nExSqNo;       //!< next expected sequence number in local
    bool m_tSqNo;         //!< sequence number in local
    bool m_peerMD;        //!< MD bit of the received PDU
    bool m_onePacketSend; //!< true if there was one packet send inside this TxWindow
    bool m_lastMD;        //!< MD bit of the PDU transmitted last time
};

} // namespace ns3

#endif /* BLE_LINK_MANAGER_H */
