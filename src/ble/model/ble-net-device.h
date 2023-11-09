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

#ifndef BLE_NET_DEVICE_H
#define BLE_NET_DEVICE_H

#include "constants.h"

#include "ns3/event-id.h"
#include "ns3/net-device.h"
#include "ns3/nstime.h"
#include "ns3/packet.h"
#include "ns3/random-variable-stream.h"
#include "ns3/traced-callback.h"
#include <ns3/address.h>
#include <ns3/backoff.h>
#include <ns3/callback.h>
#include <ns3/node.h>
#include <ns3/ptr.h>

#include <cstring>

namespace ns3
{

template <typename Item>
class DropTailQueue;

class BlePhy;
class SpectrumChannel;
class Channel;
class BleQueueDiscItem;
class BleChannel;
class SpectrumErrorModel;
class BleGap;
class BleL2cap;
class BleBBManager;
class BleLinkManager;
class BleLinkController;
class BleAirInterfacePacket;
class BlePhyChannelPdu;

/**
 * \brief Hold together all BLE-related objects.
 * \ingroup ble
 *
 * This class holds together ns3::SpectrumChannel, ns3::BlePhy,
 * ns3::BleBBManager, and BleLinkManager, ns3::BleLinkController.
 */
class BleNetDevice : public NetDevice
{
  public:
    /**
     * See also in higher classes
     */
    static TypeId GetTypeId();

    BleNetDevice();
    ~BleNetDevice() override;

    // Delete copy constructor and assignment operator to avoid misuse
    BleNetDevice(const BleNetDevice& o) = delete;
    BleNetDevice& operator=(const BleNetDevice&) = delete;

    /**
     * Set the queue which is going to be used by this device
     *
     * \param queue the wanted queue structure
     */
    void SetQueue(Ptr<DropTailQueue<BleQueueDiscItem>> queue);
    /**
     * \param phy the PHY layer to use.
     */
    void SetPhy(Ptr<BlePhy> phy);
    /**
     * \param gap the generic access profile to use.
     */
    void SetGap(Ptr<BleGap> gap);
    /**
     * \param l2cap the L2CAP to use.
     */
    void SetL2cap(Ptr<BleL2cap> l2cap);
    /**
     * \param bbManager the BaseBand manager to use.
     */
    void SetBBManager(Ptr<BleBBManager> bbManager);
    /**
     * \param linkController the link controller to use.
     */
    void SetLinkController(Ptr<BleLinkController> linkController);

    /**
     * \returns the queue storing the packet to be transmitted.
     */
    Ptr<DropTailQueue<BleQueueDiscItem>> GetQueue() const;
    /**
     * \return the phy we are currently using.
     */
    Ptr<BlePhy> GetPhy() const;
    /**
     * \return the generic access profile we are currently using.
     */
    Ptr<BleGap> GetGap() const;
    /**
     * \return the L2CAP we are currently using.
     */
    Ptr<BleL2cap> GetL2cap() const;
    /**
     * \return the BaseBand manager we are currently using.
     */
    Ptr<BleBBManager> GetBBManager() const;
    /**
     * \return the link controller we are currently using.
     */
    Ptr<BleLinkController> GetLinkController() const;

    /**
     * Notify the LL that the PHY has finished a previously started transmission
     *
     * \param p the transmitted packet
     */
    void NotifyTransmissionEnd(Ptr<const Packet> p);
    /**
     * Notify the LL that the PHY has started a reception
     */
    void NotifyReceptionStart();
    /**
     * Notify the LL that the PHY finished a reception with an error
     *
     * \param p the received packet
     */
    void NotifyReceptionEndError(Ptr<Packet> p);
    /**
     * Notify the LL that the PHY finished a reception successfully
     *
     * \param p the received packet
     */
    void NotifyReceptionEndOk(Ptr<Packet> p);
    /**
     * Notify the LL that the TxWindow is skipped
     */
    void NotifyTxWindowSkipped();

    void SetIfIndex(const uint32_t index) override;
    uint32_t GetIfIndex() const override;
    Ptr<Channel> GetChannel() const override;
    void SetAddress(Address address) override;
    Address GetAddress() const override;
    bool SetMtu(uint16_t mtu) override;
    uint16_t GetMtu() const override;
    bool IsLinkUp() const override;
    void AddLinkChangeCallback(Callback<void> cb) override;
    bool IsBroadcast() const override;
    Address GetBroadcast() const override;
    bool IsMulticast() const override;
    Address GetMulticast(Ipv4Address addr) const override;
    Address GetMulticast(Ipv6Address addr) const override;
    bool IsPointToPoint() const override;
    bool IsBridge() const override;
    bool Send(Ptr<Packet> packet, const Address& dest, uint16_t protocolNumber) override;
    bool SendFrom(Ptr<Packet> packet,
                  const Address& source,
                  const Address& dest,
                  uint16_t protocolNumber) override;
    Ptr<Node> GetNode() const override;
    void SetNode(Ptr<Node> node) override;
    bool NeedsArp() const override;
    void SetReceiveCallback(NetDevice::ReceiveCallback cb) override;
    void SetPromiscReceiveCallback(PromiscReceiveCallback cb) override;
    bool SupportsSendFrom() const override;

  protected:
    void DoDispose() override;
    void DoInitialize() override;

    /**
     * Receive a packet from the lower layer and pass the
     * packet up the stack.
     *
     * \param packet the packet to forward up
     * \param from the source address
     * \param to the destination address
     */
    void ForwardUp(Ptr<const Packet> packet, Mac48Address from, Mac48Address to);

  private:
    /**
     * Complete the configuration of this BLE device by
     * connecting all lower components (e.g. BBManager, LinkController) together.
     */
    void CompleteConfig();

    Ptr<DropTailQueue<BleQueueDiscItem>> m_queue; //!< queue for packets to send
    Ptr<Node> m_node;                             //!< node of this netdevice

    uint32_t m_ifIndex; //!< indexnumber of the interface
    uint32_t m_mtu;     //!< maximal amount of bytes to transmit
    bool m_linkUp;      //!< tells if the link is up

    Ptr<BlePhy> m_phy;                       //!< physical layer of this device associated objects
    Ptr<BleGap> m_gap;                       //!< generic access profile associated to this device
    Ptr<BleL2cap> m_l2cap;                   //!< L2CAP associated to this device
    Ptr<BleBBManager> m_bbManager;           //!< the BaseBand manager associated to this device
    Ptr<BleLinkController> m_linkController; //!< the link controller associated to this device
    bool m_configComplete;                   //!< configuration complete

    // traceback functions
    TracedCallback<Ptr<const Packet>> m_llTxTrace; //!< Trace source indicating a packet has arrived
                                                   //!< for transmission by this device
    TracedCallback<Ptr<const Packet>> m_llTxDropTrace;
    TracedCallback<Ptr<const Packet>> m_llPromiscRxTrace;
    TracedCallback<Ptr<const Packet>> m_llRxTrace;
    TracedCallback<Ptr<const Packet>, uint8_t>
        m_llMonitorSniffRxTrace; //!< Trace source simulating a BLE device in monitor mode sniffing
                                 //!< all received frames
    TracedCallback<Ptr<const Packet>> m_llRxErrorTrace;
    TracedCallback<Ptr<const BleNetDevice>> m_llTxWindowSkipped;

    /**
     * List of callbacks to fire if the link changes state (up or down).
     */
    TracedCallback<> m_linkChangeCallbacks;
    NetDevice::ReceiveCallback m_forwardUp;        //!< forward up callback
    NetDevice::PromiscReceiveCallback m_promiscRx; //!< promiscuous receive callback
};

} // namespace ns3

#endif /* BLE_NET_DEVICE_H */
