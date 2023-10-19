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
 * Implements the broadbandmanager of the BLE protocol
 */
class BleBBManager : public Object
{
  public:
    BleBBManager();
    BleBBManager(Ptr<BleNetDevice> bleNetDevice);
    ~BleBBManager();
    void DoDispose();

    static TypeId GetTypeId();

    BlePhy::State GetPhyState();

    Ptr<BlePhy> GetPhy();
    Ptr<BleLinkController> GetLinkController();
    Ptr<BleNetDevice> GetNetDevice();
    void SetNetDevice(Ptr<BleNetDevice> netDevice);
    void SetPhy(Ptr<BlePhy> phy);
    Ptr<DropTailQueue<BleQueueDiscItem>> GetQueue();

    // Ptr<Packet> GetCurrentPacket();
    // void SetCurrentPacket(Ptr<Packet> packet);

    // Add a link to the list of links that can be associated
    // to this device
    void AddLinkManager(Ptr<BleLinkManager> linkManager);
    Ptr<BleLink> CreateLink(Ptr<BleBBManager> otherBBManager, BleLinkManager::Role myRole);
    Ptr<BleLink> CreateLinkScheduled(Ptr<BleBBManager> otherBBManager,
                                     BleLinkManager::Role myRole,
                                     bool scheduled,
                                     uint32_t nbTxWindowOffset,
                                     uint32_t nbConnectionInterval);

    // Create a link with multiple nodes. this device will be the master
    Ptr<BleLink> CreateLinkScheduledMultipleNodes(std::list<Ptr<BleBBManager>> otherBBManagers,
                                                  bool scheduled,
                                                  uint32_t nbTxWindowOffset,
                                                  uint32_t nbConnectionInterval,
                                                  bool collAvoid);

    // Check if a specific link exists
    bool LinkExists(Ptr<BleLink> link);
    bool LinkManagerExists(Ptr<BleLinkManager> linkManager);

    // Check if a link to a device with a specific address exists
    bool LinkExists(BleAccessAddress address);
    // Get link to a specific address.
    Ptr<BleLink> GetLink(BleAccessAddress address);
    Ptr<BleLinkManager> GetLinkManager(BleAccessAddress address);

    uint32_t CountLinks();

    void TryAgain();

    /*
     * Checks if there is a new item in the netdevice queue qnd
     * forwards this item to the right LinkManager's queue.
     */
    void HandlePacket();

    /*
     * The link manager that has control over the phy device at the moment
     * this is necessary so we could reply using the right parameters /
     * window etc.
     */
    void SetActiveLinkManager(Ptr<BleLinkManager> lm);
    Ptr<BleLinkManager> GetActiveLinkManager();

  private:
    Ptr<BleNetDevice> m_netDevice;                 //!< net device of the BroadBand manager
    std::list<Ptr<BleLinkManager>> m_linkManagers; //!< The LinkManagers list of the device
    Ptr<BleLinkManager>
        m_activeLinkManager; //!< The LinkManager that has control over the device at this moment
};

} // namespace ns3

#endif /* BLE_BB_MANAGER_H */
