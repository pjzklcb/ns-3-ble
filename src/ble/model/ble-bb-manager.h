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

#ifndef BLE_BB_MANAGER_H
#define BLE_BB_MANAGER_H

#include "ble-link-manager.h"
#include "ble-phy.h"
#include "ble-queue-disc-item.h"
#include "constants.h"

#include "ns3/ble-access-address.h"
#include "ns3/callback.h"
#include "ns3/generic-phy.h"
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

class BleLinkController;
class BleLink;
class BleNetDevice;
class BleGap;
class BleL2cap;

/**
 * \ingroup ble
 *
 * Scan type (active or passive)
 */
enum class BleScanType : uint8_t
{
    ACTIVE = 0,
    PASSIVE
};

/**
 * \ingroup ble
 *
 * Structure holding scan parameters
 */
struct BleScanParams
{
    BleScanType type;                    ///< indicates either active or passive scanning
    std::vector<Mac48Address> whiteList; ///< desired or wildcard MAC Address
    uint8_t channelIndex;                ///< indices of channels to scan
    Time scanDelay;                      ///< delay prior to transmitting a Scan Request
    Time scanInterval;                   ///< scan interval
    Time scanWindow;                     ///< scan window
};

/**
 * \ingroup ble
 *
 * Implements the basebandmanager of the BLE protocol
 */
class BleBBManager : public Object
{
  public:
    BleBBManager();
    BleBBManager(Ptr<BleNetDevice> bleNetDevice);
    ~BleBBManager();

    static TypeId GetTypeId();

    /**
     * \param netDevice the Net Device to use.
     */
    void SetNetDevice(Ptr<BleNetDevice> netDevice);
    /**
     * \param gap the generic access profile to use.
     */
    void SetGap(Ptr<BleGap> gap);
    /**
     * \param l2cap the L2CAP to use.
     */
    void SetL2cap(Ptr<BleL2cap> l2cap);
    /**
     * \param address the MAC address of the device.
     */
    void SetAddress(Mac48Address address);

    /**
     * \return the Net Device we are currently using.
     */
    Ptr<BleNetDevice> GetNetDevice() const;
    /**
     * \return the generic access profile we are currently using.
     */
    Ptr<BleGap> GetGap() const;
    /**
     * \return the L2CAP we are currently using.
     */
    Ptr<BleL2cap> GetL2cap() const;
    /**
     * \return the MAC address of the device.
     */
    Mac48Address GetAddress() const;
    /**
     * \return the phy we are currently using.
     */
    Ptr<BlePhy> GetPhy() const;
    /**
     * \return the Link Controller we are currently using.
     */
    Ptr<BleLinkController> GetLinkController() const;
    /**
     * \return the queue storing the packet to be transmitted.
     */
    Ptr<DropTailQueue<BleQueueDiscItem>> GetQueue() const;

    /**
     * \return the current PHY State
     */
    BlePhy::State GetPhyState() const;

    /**
     * Add a Link Manager to the list
     *
     * \param linkManager the link manager to be added
     */
    void AddLinkManager(Ptr<BleLinkManager> linkManager);
    /**
     * Remove a Link Manager from the list
     *
     * \param linkManager the link manager to be removed
     */
    void RemoveLinkManager(Ptr<BleLinkManager> linkManager);

    /**
     * Initiator generate CONNECT_IND and creates a link.
     *
     * \param advAddr the MAC address of the advertiser
     * \param payload the payload of the CONNECT_IND
     */
    void SetupConnection(Mac48Address advAddr, Ptr<Packet> payload);
    /**
     * Advertiser received CONNECT_IND and creates a link.
     *
     * \param accessAddress Access address of the link
     * \param connInterval connection interval
     * \param txWindowOffset transmit window offset
     * \param txWindowSize transmit window size
     * \param chMap used channel map
     * \param hop hop increment
     */
    void SetupConnection(BleAccessAddress accessAddress,
                         Time connInterval,
                         Time txWindowOffset,
                         Time txWindowSize,
                         std::vector<uint8_t> chMap,
                         uint8_t hop);
    /**
     * Setup a termination procedure.
     *
     * \param address the address of the device that is about to terminate the connection with
     * \param payload the ErrorCode field of the LL_TERMINATE_IND PDU
     */
    void SetupTermination(Mac48Address address, Ptr<Packet> payload);

    /**
     * Check if a specific link exists
     *
     * \param address the MAC Address of the peer device to be checked
     * \return whether exits or not
     */
    bool LinkExists(Mac48Address address) const;
    /**
     * \param address the Access Address of the link to be checked
     * \return whether exits or not
     */
    bool LinkExists(BleAccessAddress address) const;
    /**
     * Check if a specific link manager exists
     *
     * \param linkManager the link manager to be checked
     * \return whether exits or not
     */
    bool LinkManagerExists(Ptr<BleLinkManager> linkManager) const;
    /**
     * \return the number of links associated to the net device
     */
    uint32_t CountLinks() const;

    /**
     * Get the link connected to a specific peer device
     *
     * \param address the address of the peer device
     * \return the corresponding link
     */
    Ptr<BleLink> GetLink(BleAccessAddress address) const;
    /**
     * \param address the address of the peer device
     * \return the link manager of the corresponding link
     */
    Ptr<BleLinkManager> GetLinkManager(BleAccessAddress address) const;

    /**
     * Add LL header to the L2CAP PDU and forwards the packet to the right LinkManager's queue.
     *
     * \param packet the L2CAP PDU wait to be transmitted
     * \param dest the destination MAC address
     */
    void SendPacket(Ptr<Packet> packet, Mac48Address dest);

    /**
     * The link manager that has control over the phy device at the moment.
     * This is necessary so we could reply using the right parameters/window etc.
     *
     * \param lm the current active link manager
     */
    void SetActiveLinkManager(Ptr<BleLinkManager> lm);
    /**
     * \return the current active link manager
     */
    Ptr<BleLinkManager> GetActiveLinkManager() const;

    /**
     * Create and setup advertising link manager and schedule an advertising event.
     *
     * \param advInterval the advertising interval
     * \param advWindow the advertising window size
     * \param advPeriod the advertising window period
     * \param payload the payload of the advertising interval
     */
    void SetupAdvEvent(Time advInterval, Time advWindow, Time advPeriod, Ptr<Packet> payload);
    /**
     * Create and setup the scanning process which trigger active or passive scanning based on the
     * active scanning flag.
     *
     * \param scanInterval the interval of scanning events
     * \param scanWindow the duration of the scan window
     * \param discovery the flag for GAP's operation procedure (1 for discovery, 0 for connection)
     */
    void SetupScanEvent(Time scanInterval, Time scanWindow, bool discovery);
    /**
     * Parse the received advertising PDU.
     *
     * \param payload the payload of the advertising PDU
     * \param type the type of the advertising PDU
     */
    void HandleAdvPdu(Ptr<Packet> payload, BleLinkLayerHeader::BleAdvPduType type);
    /**
     * Parse the received data PDU.
     *
     * \param payload the payload of the data PDU
     * \param llid the LLID of the data PDU
     */
    void HandleDataPdu(Ptr<Packet> payload, BleLinkLayerHeader::BleDataPduLlid llid);

    /**
     * Set the callback when the Central setup a connection.
     */
    void SetCentralConnSetupCallback(Callback<void, Mac48Address> cb);
    /**
     * Set the callback when the Peripheral setup a connection.
     */
    void SetPeripheralConnSetupCallback(Callback<void, Mac48Address> cb);

    /**
     * Notify connection is setup as Central.
     *
     * \param address the Peripheral's address
     */
    void NotifyConnSetupAsCentral(Mac48Address address);
    /**
     * Notify connection is setup as Peripheral.
     *
     * \param address the Central's address
     */
    void NotifyConnSetupAsPeripheral(Mac48Address address);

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
     * Randomly assign an Access Address to a P2P link.
     *
     * \param address the MAC Address of the peer device
     * \return the Access Address for the link
     */
    BleAccessAddress AssignAccessAddress(Mac48Address address);
    /**
     * Return the Access Address of the link corresponding to the given MAC Address of the peer
     * device.
     *
     * \param address the MAC Address of the peer device
     * \return the Access Address for the link
     */
    BleAccessAddress GetAccessAddress(Mac48Address address);

    /**
     * Enable or disable active scanning.
     *
     * \param enable enable or disable active scanning
     */
    void SetActiveScanning(bool enable);
    /**
     * Return whether active scanning is enabled.
     *
     * \return true if active scanning is enabled, false otherwise
     */
    bool GetActiveScanning() const;

    Ptr<BleNetDevice> m_netDevice; //!< net device of the baseband manager
    Ptr<BleGap> m_gap;             //!< generic access profile associated to this device
    Ptr<BleL2cap> m_l2cap;         //!< L2CAP associated to this device
    Mac48Address m_address;        //!< MAC Address of the device
    std::list<Ptr<BleLinkManager>> m_linkManagers;         //!< The LinkManagers list of the device
    std::map<Mac48Address, BleAccessAddress> m_addressMap; //!< address map of P2P links
    Ptr<BleLinkManager>
        m_activeLinkManager; //!< The LinkManager that has control over the device at this moment

    /// Advertising and scanning parameters
    Ptr<BleLinkManager> m_advLinkManager;  //!< advertising link manager
    Ptr<BleLinkManager> m_scanLinkManager; //!< scanning link manager
    bool m_activeScanning;                 //!< active scanning
    Ptr<RandomVariableStream> m_scanDelay; //!< RandomVariable used to randomize the time of the
                                           //!< first Scan Request on each channel

    /// Callbacks
    Callback<void, Mac48Address> m_connSetupCentral;    //!< Connection setup as Central callback
    Callback<void, Mac48Address> m_connSetupPeripheral; //!< Connection setup as Peripheral callback
};

} // namespace ns3

#endif /* BLE_BB_MANAGER_H */
