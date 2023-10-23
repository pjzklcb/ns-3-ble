/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2018 KU Leuven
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
 *          Based on the lora ns-3 module written by Brecht Reynders.
 *          This module can be found here:
 *https://github.com/networkedsystems/lora-ns3/blob/master/model/lora-mac-header.h

 */

// Include a header file from your module to test.
// #include <ns3/log.h>
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include <ns3/ble-module.h>
#include <ns3/core-module.h>
#include <ns3/drop-tail-queue.h>
#include <ns3/energy-module.h>
#include <ns3/isotropic-antenna-model.h>
#include <ns3/mobility-module.h>
#include <ns3/okumura-hata-propagation-loss-model.h>
#include <ns3/packet.h>
#include <ns3/propagation-delay-model.h>
#include <ns3/propagation-loss-model.h>
#include <ns3/rng-seed-manager.h>
#include <ns3/simulator.h>
#include <ns3/single-model-spectrum-channel.h>
#include <ns3/spectrum-analyzer.h>
#include <ns3/spectrum-module.h>
#include <ns3/spectrum-value.h>
#include <ns3/trace-helper.h>

#include <iostream>
#include <unordered_map>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("BleBroadcastExample");

int
main(int argc, char** argv)
{
    int nbIterations = 1;
    double length = 30;           //<! Square room with length as distance
    int pktsize = 12;             //!< Size of packtets, in bytes
    int duration = 110;           //<! Duration of the simulation in seconds
    int packetSendDuration = 100; //<! Time during which new packets should be quied
    bool verbose = false;         // Enable logging
    bool dynamic = false;         // Wether the nodes are moving yes or no
    bool scheduled = true;        // Schedule the TX windows instead of random parameters.
    bool broadcastAvoidCollisions = true;
    // Try to avoid 2 nodes being in advertising mode at the same time
    uint32_t nNodes = 5; // Number of nodes
    uint32_t nbConnInterval = 3200;
    // [MAX 3200]  nbConnInterval*1,25ms = size of connection interval.
    // if nbConnInterval = 0, each link will get a random conn interval
    int interval = 4 * nNodes; //!< Time between two packets from the same node
                               //(for good results, should be larger than nNodes*nbConnInterval(s)
    Ptr<OutputStreamWrapper> m_stream = 0; // Stream for waterfallcurve
    Ptr<UniformRandomVariable> randT = CreateObject<UniformRandomVariable>();

    CommandLine cmd;
    cmd.AddValue("verbose", "Tell application to log if true", verbose);

    cmd.Parse(argc, argv);

    // Enable logging
    BleHelper helper;
    if (verbose)
        helper.EnableLogComponents();

    // Packet::EnablePrinting();
    // Packet::EnableChecking();

    for (uint8_t iterationI = 0; iterationI < nbIterations; iterationI++)
    {
        std::cout << "Iteration: " << (int)iterationI << std::endl;

        randT->SetAttribute("Max", DoubleValue(600));

        NodeContainer bleNodes;
        bleNodes.Create(nNodes);

        // Create mobility
        MobilityHelper mobility;
        Ptr<ListPositionAllocator> nodePositionList = CreateObject<ListPositionAllocator>();
        for (uint32_t nodePositionsAssigned = 0; nodePositionsAssigned < nNodes;
             nodePositionsAssigned++)
        {
            double x, y;
            x = randT->GetInteger(0, length);
            y = randT->GetInteger(0, length);
            NS_LOG(LOG_INFO, "x = " << x << " y = " << y);
            nodePositionList->Add(Vector(x, y, 1.0));
        }
        mobility.SetPositionAllocator(nodePositionList);
        if (dynamic)
            mobility.SetMobilityModel("ns3::RandomWalk2DMobilityModel");
        else
            mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
        mobility.Install(bleNodes);

        // Create the nodes
        NetDeviceContainer bleNetDevices;
        bleNetDevices = helper.Install(bleNodes);

        // Set addresses
        for (uint32_t nodeI = 0; nodeI < nNodes; nodeI++)
        {
            std::stringstream stream;
            stream << std::hex << nodeI + 1;
            std::string s(stream.str());
            while (s.size() < 8)
                s.insert(0, 1, '0');
            s.insert(2, 1, ':');
            s.insert(5, 1, ':');
            s.insert(8, 1, ':');
            const char* buffer = s.c_str();
            DynamicCast<BleNetDevice>(bleNetDevices.Get(nodeI))
                ->SetAddress(BleAccessAddress(buffer));
            NS_LOG(
                LOG_INFO,
                "address = " << DynamicCast<BleNetDevice>(bleNetDevices.Get(nodeI))->GetAddress());
        }

        // Create links between the nodes
        // helper.CreateAllLinks (bleNetDevices, scheduled, nbConnInterval);
        // helper.CreateBroadcastLink (bleNetDevices, scheduled, nbConnInterval);
        helper.CreateBroadcastLink(bleNetDevices,
                                   scheduled,
                                   nbConnInterval,
                                   broadcastAvoidCollisions);

        ApplicationContainer apps = helper.GenerateBroadcastTraffic(randT,
                                                                    bleNodes,
                                                                    pktsize,
                                                                    0,
                                                                    packetSendDuration,
                                                                    interval);

        // Tracing
        helper.EnablePcap("ble-broadcast", bleNetDevices);
        Simulator::Stop(Seconds(duration));
        Simulator::Run();

        Simulator::Destroy();
    }

    return 0;
}
