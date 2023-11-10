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

#ifndef BLE_APPLICATION_H
#define BLE_APPLICATION_H

#include "ns3/application.h"
#include "ns3/ble-module.h"
#include "ns3/callback.h"
#include "ns3/event-id.h"
#include "ns3/node.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/ptr.h"

namespace ns3
{

class Node;
class Socket;

/**
 * \ingroup ble
 * \brief Ble default application.
 *
 * This application generates empty packets every X seconds.
 * This application mimics a sensor.
 */
class BleApplication : public Application
{
  public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();
    BleApplication();
    ~BleApplication() override;

    /**
     * Deal with the connection as Central.
     * 
     * \param dest the address of the Peripheral
    */
    void ConnectAsCentral(Mac48Address dest);
    /**
     * Deal with the connection as Peripheral.
     * 
     * \param dest the address of the Central
    */
    void ConnectAsPeripheral(Mac48Address dest);

    /**
     * Process the received BLE packet
     *
     * \param socket the socket between the Application and the Net Device
     */
    void HandleBle(Ptr<Socket> socket);

    /**
     * Set the corresponding BLE Net Device
     *
     * \param device the BLE Net Device
     */
    void SetNetDevice(Ptr<NetDevice> device);

  protected:
    void DoDispose() override;
    void DoInitialize() override;

  private:
    void StartApplication() override;
    void StopApplication() override;

    /**
     * This function is the function to schedule a sensing event.
     * With every sensing event, we generate the packet.
     */
    void Sense();

    Mac48Address m_destination; //!< MAC Address of the destination device
    Ptr<NetDevice> m_device;    //!< The BLE Net Device

    EventId m_senseEvent;   //!< The event that will fire at m_stopTime to end the application
    Ptr<Socket> m_socket;   //!< The socket for this application. It sends directly to the netdevice
                            //!< (no routing!)
    uint8_t m_dataSize;     //!< The size of an empty message
    uint8_t m_port;         //!< The port to use (this is equal to the port MAC field in BLE)
    Time m_interPacketTime; //!< The time between two packets
    Time m_timeOffset;      //!< Time before first packet is send
};

} // namespace ns3

#endif /* BLE_APPLICATION_H */
