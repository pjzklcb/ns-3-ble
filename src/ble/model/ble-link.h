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

#ifndef BLE_LINK_H
#define BLE_LINK_H

#include "ns3/ble-access-address.h"
#include "ns3/callback.h"
#include "ns3/object.h"
#include "ns3/pointer.h"
#include "ns3/ptr.h"
#include "ns3/spectrum-channel.h"
#include "ns3/traced-callback.h"

namespace ns3
{

class BleBBManager;

/**
 * \brief Implementation for the Link of the BLE protocol
 * \ingroup ble
 */
class BleLink : public Object
{
  public:
    /**
     * Although not real 'links', a node that is broadcasting or scanning can also be assigned a
     * LinkType.
     */
    enum LinkType
    {
        UNCONNECTED_LINK,
        POINT_TO_POINT_LINK,
        BROADCAST_LINK,
        SCAN_LINK
    };

    BleLink();
    ~BleLink();

    static TypeId GetTypeId();

    /**
     * Change the link type according to the input.
     *
     * \param linkType link type changed to
     */
    void SetLinkType(LinkType linkType);
    /**
     * \return the type of the link
     */
    LinkType GetLinkType() const;

    /**
     * Assign the Access Address of the link.
     *
     * \param address the assigned Access Address
     */
    void SetAccessAddress(BleAccessAddress address);
    /**
     * \return the Access Address of the link
     */
    BleAccessAddress GetAccessAddress();

    /**
     * Add devices that are worked as SLAVE in the link.
     *
     * \param bleBBManager the baseband managers of the receivers
     */
    void AddSlave(Ptr<BleBBManager> bleBBManager);
    /**
     * Set the MASTER device of the link
     *
     * \param bleBBManager the baseband manager of the transmitter
     */
    void SetMaster(Ptr<BleBBManager> bleBBManager);
    /**
     * \return the MASTER's baseband manager
     */
    Ptr<BleBBManager> GetMaster() const;

    /**
     * Get the list of devices associated to the link.
     *
     * \return the list of baseband managers of the linked devices
     */
    std::list<Ptr<BleBBManager>> GetLinkedDevices() const;
    /**
     * Return the baseband manager of the linked device based on the address.
     *
     * \param addr the address of the linked device
     * \return the baseband manager of the linked device
     */
    Ptr<BleBBManager> GetLinkedDevice(Address addr) const;

    /**
     * Set the used channel.
     *
     * \param channel the channel that used by the link
     */
    void SetChannel(Ptr<SpectrumChannel> channel);
    /**
     * \return the used channel
     */
    Ptr<SpectrumChannel> GetChannel() const;

    /**
     * \param connInterval the connection interval
    */
    void SetConnInterval(Time connInterval);
    /**
     * \param connPeripheralLatency the Peripheral latency
    */
    void SetConnPeripheralLatency(uint16_t connPeripheralLatency);
    /**
     * \param connSupervisionTimeout the supervision timeout
    */
    void SetConnSupervisionTimeout(Time connSupervisionTimeout);
    /**
     * \param connEventCounter the connection event counter
    */
    void SetConnEventCounter(uint16_t connEventCounter);
    /**
     * \param txWindowOffset the transmit window offset
    */
    void SetTxWindowOffset(Time txWindowOffset);
    /**
     * \param txWindowSize the transmit window size
    */
    void SetTxWindowSize(Time txWindowSize);
    /**
     * \return the connection interval
    */
    Time GetConnInterval() const;
    /**
     * \return the Peripheral latency
    */
    uint16_t GetConnPeripheralLatency() const;
    /**
     * \return the supervision timeout
    */
    Time GetConnSupervisionTimeout() const;
    /**
     * \return the connection event counter
    */
    uint16_t GetConnEventCounter() const;
    /**
     * \return the transmit window offset
    */
    Time GetTxWindowOffset() const;
    /**
     * \return the transmit window size
    */
    Time GetTxWindowSize() const;

  private:
    LinkType m_currentLinkType;            //!< the type of the current link
    std::list<Ptr<BleBBManager>> m_slaves; //!< the list of SLAVE's baseband managers
    Ptr<BleBBManager> m_master;            //!< the MASTER's baseband manager
    Ptr<SpectrumChannel> m_channel;        //!< the used channel

    /// link parameters
    BleAccessAddress m_address;       //!< the Access Address given in CONNECT_IND by Central.
    Time m_connInterval;              //!< connection interval
    uint16_t m_connPeripheralLatency; //!< number of subrated connection events that Peripheral is
                                      //!< not required to listen.
    Time m_connSupervisionTimeout; //!< Max time between two received Data PDUs before connection is
                                   //!< considered lost
    uint16_t m_connEventCounter;   //!< the counter for the connection events
    Time m_txWindowOffset;         //!< transmit window offset
    Time m_txWindowSize;           //!< transmit window size
};

} // namespace ns3

#endif /* BLE_LINK_H */
