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
     * \param address the MAC address of the device.
     */
    void SetAddress(Mac48Address address);

    /**
     * \return the Net Device we are currently using.
     */
    Ptr<BleNetDevice> GetNetDevice() const;
    /**
     * \return the MAC address of the device.
     */
    Mac48Address GetAddress() const;
    /**
     * \return the current PHY State
     */
    BlePhy::State GetPhyState() const;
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
     * Add a Link Manager to the list
     *
     * \param linkManager the link manager to be added
     */
    void AddLinkManager(Ptr<BleLinkManager> linkManager);
    /**
     * Create a new link
     *
     * \param otherBBManager the baseband manager of the peer device to be linked to
     * \param myRole the role of the net device in this link
     * \return the created link
     */
    Ptr<BleLink> CreateLink(Ptr<BleBBManager> otherBBManager, BleLinkManager::Role myRole);
    /**
     * Create a new link with scheduled connection parameters
     *
     * \param otherBBManager the baseband manager of the peer device to be linked to
     * \param myRole the role of the net device in this link
     * \param scheduled whether is scheduled or not
     * \param nbTxWindowOffset transmitWindowOffset
     * \param nbConnectionInterval connInterval
     * \return the created link
     */
    Ptr<BleLink> CreateLinkScheduled(Ptr<BleBBManager> otherBBManager,
                                     BleLinkManager::Role myRole,
                                     bool scheduled,
                                     uint32_t nbTxWindowOffset,
                                     uint32_t nbConnectionInterval);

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
     * Checks if there is a new item in the net device queue and forwards this item to the right
     * LinkManager's queue.
     */
    void HandlePacket();
    /**
     * Resend the last packet.
     */
    void TryAgain();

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
     * Assign a fixed random variable stream number to the random variables
     * used by this model.  Return the number of streams (possibly zero) that
     * have been assigned.
     *
     * \param stream first stream index to use
     *
     * \return the number of stream indices assigned by this model
     */
    int64_t AssignStreams(int64_t stream);

    /**
     * Setup advertising link manager and schedule an advertising event.
     */
    void SetupAdvEvent();
    /**
     * Setup the scanning process which trigger active or passive scanning based on the
     * active scanning flag.
     * 
     * \param chMap the primary advertising channels
     */
    void SetupScanEvent(std::vector<uint8_t> chMap);

  private:
    void DoDispose() override;
    void DoInitialize() override;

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
     * Randomly assign an Access Address to a P2P link.
     *
     * \param address the MAC Address of the peer device
     */
    void AssignAccessAddress(Mac48Address address);
    /**
     * Return the Access Address of the link corresponding to the given MAC Address of the peer
     * device.
     *
     * \param address the MAC Address of the peer device
     * \return the Access Address fo the link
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

    Ptr<BleNetDevice> m_netDevice;                         //!< net device of the baseband manager
    Mac48Address m_address;                                //!< MAC Address of the device
    std::list<Ptr<BleLinkManager>> m_linkManagers;         //!< The LinkManagers list of the device
    std::map<Mac48Address, BleAccessAddress> m_addressMap; //!< address map of P2P links
    Ptr<BleLinkManager>
        m_activeLinkManager; //!< The LinkManager that has control over the device at this moment

    /// Advertising parameters
    Ptr<BleLinkManager> m_advLinkManager; //!< advertising link manager
    EventId m_advEvent;                   //!< advertising event
    Time m_advInterval;                   //!< advertising interval
    bool m_enableAdvGeneration;           //!< flag whether ADV_INDs are being generated
    bool m_enableAdvJitter; //!< flag whether the first ADV_IND should be generated at random time
    Ptr<UniformRandomVariable>
        m_advJitter; //!< UniformRandomVariable to randomize the time of the first ADV_IND
    Ptr<UniformRandomVariable>
        m_advDelayJitter; //!< UniformRandomVariable to randomize the advDelay time

    /// Scanning parameters
    Ptr<BleLinkManager> m_scanLinkManager; //!< scanning link manager
    EventId m_scanEvent;                   //!< scanning event
    Time m_scanInterval;                   //!< scan interval
    Time m_scanWindow;                     //!< scan window
    bool m_activeScanning;                 //!< active scanning
    Ptr<RandomVariableStream> m_scanDelay; //!< RandomVariable used to randomize the time of the
                                           //!< first Scan Request on each channel
};

} // namespace ns3

#endif /* BLE_BB_MANAGER_H */
