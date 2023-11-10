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

#ifndef BLE_L2CAP_H
#define BLE_L2CAP_H

#include "ble-bb-manager.h"
#include "constants.h"
#include "ll-control-header.h"

#include "ns3/callback.h"
#include "ns3/object.h"
#include "ns3/packet.h"
#include "ns3/pointer.h"
#include "ns3/ptr.h"
#include "ns3/simulator.h"
#include "ns3/traced-callback.h"

namespace ns3
{

class BleLinkController;
class BleBBManager;
class BleNetDevice;

/**
 * \ingroup ble
 *
 * Implements the Logic Link Control and Adaptation of the BLE protocol
 */
class BleL2cap : public Object
{
  public:
    BleL2cap();
    ~BleL2cap();

    static TypeId GetTypeId();

    /**
     * \param netDevice the Net Device to use.
     */
    void SetNetDevice(Ptr<BleNetDevice> netDevice);
    /**
     * \param bbManager the baseband manager to use.
     */
    void SetBBManager(Ptr<BleBBManager> bbManager);
    /**
     * \param address the MAC address of the device.
     */
    void SetAddress(Mac48Address address);

    /**
     * \return the Net Device we are currently using.
     */
    Ptr<BleNetDevice> GetNetDevice() const;
    /**
     * \return the baseband manager we are currently using.
     */
    Ptr<BleBBManager> GetBBManager() const;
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
     * Checks if there is a new item in the net device queue, add L2CAP header and forwards to the
     * baseband manager.
     *
     * \param packet the packet from the upper layer
     */
    void SendData(Ptr<Packet> packet);
    /**
     * Parse the L2CAP PDUs and forward up to the upper layers.
     *
     * \param packet the packet received from lower layers
     * \param from the source address of the packet
     */
    void ReceiveData(Ptr<Packet> packet, Mac48Address from);

    /**
     * Forward the packet up to the device.
     *
     * \param packet the packet that we are forwarding up to the device
     * \param from the address of the source
     * \param to the address of the destination
     */
    void ForwardUp(Ptr<const Packet> packet, Mac48Address from, Mac48Address to);

    /**
     * This type defines the callback of a higher layer that a
     * BleGap object invokes to pass a packet up the stack.
     *
     * \param packet the packet that has been received.
     * \param from the MAC address of the device that sent the packet.
     * \param to the MAC address of the device that the packet is destined for.
     */
    typedef Callback<void, Ptr<const Packet>, Mac48Address, Mac48Address> ForwardUpCallback;

    /**
     * \param upCallback the callback to invoke when a packet must be
     *        forwarded up the stack.
     */
    void SetForwardUpCallback(ForwardUpCallback upCallback);

  private:
    void DoDispose() override;

    Ptr<BleNetDevice> m_netDevice; //!< net device of the baseband manager
    Ptr<BleBBManager> m_bbManager; //!< The LinkManagers list of the device

    /// Callbacks
    ForwardUpCallback m_forwardUp; //!< Callback to forward packet up the stack
};

} // namespace ns3

#endif /* BLE_L2CAP_H */
