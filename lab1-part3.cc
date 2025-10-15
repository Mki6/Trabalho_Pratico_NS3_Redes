/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/ssid.h"
#include "ns3/yans-wifi-helper.h"
#include "ns3/ipv4-global-routing-helper.h"


// Default Network Topology
//
//   Wifi 10.1.3.0
//                 AP
//  *    *    *    *
//  |    |    |    |    10.1.1.0
// n5   n6   n7   n0 -------------- n1   n2   n3   n4
//                   point-to-point  |    |    |    |
//                                   ================
//                                     LAN 10.1.2.0

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Lab1Part3");

int
main(int argc, char* argv[])
{
    bool verbose = true;
    uint32_t nWifi = 3;
    uint32_t nPackets = 10;
    bool tracing = false;

    CommandLine cmd(__FILE__);
    
    cmd.AddValue("nWifi", "Number of wifi STA devices", nWifi);
    cmd.AddValue("nPackets", "Number of echo packets (<=20)", nPackets);
    cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
    cmd.AddValue("tracing", "Enable pcap tracing", tracing);

    cmd.Parse(argc, argv);

    if (nWifi > 9){
        std::cout << "nWifi should be 9 or less; total WiFi STAs = 2*nWifi" << std::endl;
        return 1;}
    if (nPackets > 20) 
        nPackets = 20;


    if (verbose)
    {
        LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    NodeContainer p2pNodes;
    p2pNodes.Create(2);

    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer p2pDevices;
    p2pDevices = pointToPoint.Install(p2pNodes);

    
    
    
    NodeContainer wifiStaNodes;
    wifiStaNodes.Create(nWifi);
    NodeContainer wifiApNode = p2pNodes.Get(0);
    NodeContainer wifiStaNodes2;
    wifiStaNodes2.Create(nWifi);
    NodeContainer wifiApNode2 = p2pNodes.Get(1);

    YansWifiChannelHelper chan1;
    chan1.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    chan1.AddPropagationLoss("ns3::FriisPropagationLossModel");

    YansWifiPhyHelper phy1;
    phy1.SetChannel(chan1.Create());

    

    YansWifiChannelHelper chan2;
    chan2.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    chan2.AddPropagationLoss("ns3::FriisPropagationLossModel");

    YansWifiPhyHelper phy2;
    phy2.SetChannel(chan2.Create());


    WifiHelper wifi;
    WifiMacHelper mac1, mac1ap, mac2, mac2ap;

    Ssid ssid1 = Ssid("wifi-1");
    Ssid ssid2 = Ssid("wifi-2");


    mac1.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid1), "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDevices1 = wifi.Install(phy1, mac1, wifiStaNodes);

    mac1ap.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid1));
    NetDeviceContainer apDevices1 = wifi.Install(phy1, mac1ap, wifiApNode);


    mac2.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid2), "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDevices2 = wifi.Install(phy2, mac2, wifiStaNodes2);

    mac2ap.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid2));
    NetDeviceContainer apDevices2 = wifi.Install(phy2, mac2ap, wifiApNode2);

    MobilityHelper mobility;

    mobility.SetPositionAllocator("ns3::GridPositionAllocator",
                                  "MinX",
                                  DoubleValue(0.0),
                                  "MinY",
                                  DoubleValue(0.0),
                                  "DeltaX",
                                  DoubleValue(5.0),
                                  "DeltaY",
                                  DoubleValue(10.0),
                                  "GridWidth",
                                  UintegerValue(3),
                                  "LayoutType",
                                  StringValue("RowFirst"));

    mobility.SetMobilityModel("ns3::RandomWalk2dMobilityModel",
                              "Bounds",
                              RectangleValue(Rectangle(-50, 50, -50, 50)));
    mobility.Install(wifiStaNodes);

    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(wifiApNode);
    mobility.Install(wifiApNode2);

    mobility.SetMobilityModel("ns3::RandomWalk2dMobilityModel","Bounds", RectangleValue(Rectangle(-50, 50, -50, 50)));
    mobility.Install(wifiStaNodes2);


    InternetStackHelper stack;
    stack.Install(p2pNodes);  
    stack.Install(wifiStaNodes);
    stack.Install(wifiStaNodes2);
    
    
    

        
    Ipv4AddressHelper address;

    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pInterfaces;
    p2pInterfaces = address.Assign(p2pDevices);




    address.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer staIf2 = address.Assign(staDevices2);
    Ipv4InterfaceContainer apIf2  = address.Assign(apDevices2);


    address.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer staIf1 = address.Assign(staDevices1);
    Ipv4InterfaceContainer apIf1  = address.Assign(apDevices1);
    
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    
    UdpEchoServerHelper echoServer(9);

    ApplicationContainer serverApps = echoServer.Install(wifiStaNodes2.Get(nWifi - 1));
    serverApps.Start(Seconds(1));
    serverApps.Stop(Seconds(2 + nPackets + 2));
    UdpEchoClientHelper echoClient(staIf2.GetAddress(nWifi - 1), 9);
    echoClient.SetAttribute("MaxPackets", UintegerValue(nPackets));
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1)));
    echoClient.SetAttribute("PacketSize", UintegerValue(1024));
    ApplicationContainer clientApps = echoClient.Install(wifiStaNodes.Get(nWifi - 1));
    clientApps.Start(Seconds(2));
    clientApps.Stop(Seconds(2 + nPackets + 1));

    Simulator::Stop(Seconds(2 + nPackets + 2));


    if (tracing){
    phy1.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);
    phy2.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);
    pointToPoint.EnablePcapAll("lab1-part3");
    phy1.EnablePcap("lab1-part3-wifi1", apDevices1.Get(0));
    phy2.EnablePcap("lab1-part3-wifi2", apDevices2.Get(0));}


    Simulator::Run();
    Simulator::Destroy();
    return 0;
}
