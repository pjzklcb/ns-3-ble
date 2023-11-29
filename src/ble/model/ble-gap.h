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

#ifndef BLE_GAP_H
#define BLE_GAP_H

#include "ble-bb-manager.h"
#include "ll-control-header.h"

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
class BleBBManager;
class BleNetDevice;

/**
 * \ingroup ble
 *
 * Implements the generic access profile of the BLE protocol
 */
class BleGap : public Object
{
  public:
    /**
     * Generic Access Profile Role
     */
    enum Role
    {
        BROADCASTER = 0,
        OBSERVER,
        PERIPHERAL,
        CENTRAL
    };

    /**
     * Discovery modes
     */
    enum DiscoveryMode
    {
        NON_DISCOVERABLE_MODE = 0,
        LIMITED_DISCOVERABLE_MODE,
        GENERAL_DISCOVERABLE_MODE
    };

    /**
     * Discovery procedures
     */
    enum DiscoveryProcedure
    {
        LIMITED_DISCOVERY_PROCEDURE = 0,
        GENERAL_DISCOVERY_PROCEDURE,
        NAME_DISCOVERY_PROCEDURE
    };

    /**
     * Connection modes
     */
    enum ConnectionMode
    {
        NON_CONNECTABLE_MODE = 0,
        DIRECTED_CONNECTABLE_MODE,
        UNDIRECTED_CONNECTABLE_MODE
    };

    /**
     * Connection procedures
     */
    enum ConnectionProcedure
    {
        AUTO_CONNECTION_ESTABLISHMENT_PROCEDURE = 0,
        GENERAL_CONNECTION_ESTABLISHMENT_PROCEDURE,
        SELECTIVE_CONNECTION_ESTABLISHMENT_PROCEDURE,
        DIRECT_CONNECTION_ESTABLISHMENT_PROCEDURE,
        CONNECTION_PARAMETER_UPDATE_PROCEDURE,
        TERMINATE_CONNECTION_PROCEDURE
    };

    BleGap();
    ~BleGap();

    static TypeId GetTypeId();

    /**
     * Set the GAP role for device operating over an LE physical transport.
     *
     * \param role the role of the GAP
     */
    void SetRole(Role role);
    /**
     * Return the GAP role for device operating over the current LE physical transport.
     *
     * \return the role of the GAP
     */
    Role GetRole() const;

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
     * Set the discoverable mode.
     *
     * \param mode the discoverable mode to use
     */
    void SetDiscoveryMode(DiscoveryMode mode);
    /**
     * \return the used discoverable mode
     */
    DiscoveryMode GetDiscoveryMode() const;
    /**
     * Set the discovery procedure.
     *
     * \param procedure the discovery procedure to use
     */
    void SetDiscoveryProcedure(DiscoveryProcedure procedure);
    /**
     * \return the used discovery procedure
     */
    DiscoveryProcedure GetDiscoveryProcedure() const;

    /**
     * Set the connectable mode.
     *
     * \param mode the connectable mode to use
     */
    void SetConnectionMode(ConnectionMode mode);
    /**
     * \return the used connectable mode
     */
    ConnectionMode GetConnectionMode() const;
    /**
     * Set the connection procedure.
     *
     * \param procedure the connection procedure to use
     */
    void SetConnectionProcedure(ConnectionProcedure procedure);
    /**
     * \return the used connection procedure
     */
    ConnectionProcedure GetConnectionProcedure() const;

    /**
     * Initiate advertising event.
     */
    void InitAdvEvent();
    /**
     * Initiate scanning event.
     */
    void InitScanEvent();
    /**
     * Initiate a connection.
     */
    void InitConnection();
    /**
     * Initiate a termination procedure.
     *
     * \param address the address of the device that is about to terminate connection with
     */
    void InitTermination(Mac48Address address);

    /**
     * Check if the device is discoverable and shall send advertising events.
     *
     * \return true if the device is discoverable
     */
    bool IsDiscoverable();
    /**
     * Check if setup a connection to the initiator
     *
     * \param initAddr the MAC address of the initiator
     * \return true if the device is connectable
     */
    bool IsConnectable(Mac48Address initAddr);

    /**
     * Check if the advertiser is in the list that the current device try to connect with.
     *
     * \param advAddr the MAC address of the scanned device
     * \return true if is in the list
     */
    bool IsTryToConnectWith(Mac48Address advAddr);
    /**
     * Add scanned discoverable devices into the list.
     *
     * \param payload the payload of the advertising PDU that contains AdvA and Flags
     */
    void AddDiscoverableDevice(Ptr<Packet> payload);
    /**
     * Check if the scanned device is in the list. If true send a CONNECT_IND.
     *
     * \param payload the payload of the advertising PDU
     */
    void CheckDiscoverableDevice(Ptr<Packet> payload);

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
     * Generate the payload of advertising PDUs.
     *
     * \param type the type of the advertising PDU
     */
    Ptr<Packet> GenerateAdvData(BleLinkLayerHeader::BleAdvPduType type);

    /**
     * Generate the payload of LL Control PDUs.
     *
     * \param opCode the OpCode of the LL Control PDU
     */
    Ptr<Packet> GenerateLLControl(BleLLControlOpcode opCode);

    Ptr<BleNetDevice> m_netDevice; //!< net device of the baseband manager
    Ptr<BleBBManager> m_bbManager; //!< The LinkManagers list of the device

    /// Operation Modes and Procedures
    Role m_role;                         //!< GAP role at this moment
    DiscoveryMode m_discMode;            //!< current discoverable mode
    DiscoveryProcedure m_discProcedure;  //!< used discovery procedure
    ConnectionMode m_connMode;           //!< current connectable mode
    ConnectionProcedure m_connProcedure; //!< used connection procedure

    /// Advertising and scanning parameters
    Time m_advInterval;                  //!< advertising interval
    Time m_advWindow;                    //!< advertising window size
    Time m_advPeriod;                    //!< advertising window period
    Time m_scanWindow;                   //!< scan window
    Time m_scanInterval;                 //!< scan interval
    std::set<Mac48Address> m_deviceList; //!< list of scanned discoverable devices' MAC addresses

    bool m_enableAdvJitter;   //!< flag whether the first ADV_IND should be generated at random time
    bool m_initConnMannually; //!< flag whether initiate the connection mannually
    Ptr<UniformRandomVariable>
        m_advJitter; //!< UniformRandomVariable to randomize the time of the first ADV_IND
    Ptr<UniformRandomVariable>
        m_initConnDelay; //!< UniformRandomVariable to randomize the time to initiate a connection
};

} // namespace ns3

#endif /* BLE_GAP_H */
