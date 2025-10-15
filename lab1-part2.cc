/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"

// Default Network Topology
//
//       10.1.1.0
// n0 -------------- n1   n2   n3   n4
//    point-to-point  |    |    |    |
//                    ================
//                      LAN 10.1.2.0

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("SecondScriptExample");

int
main(int argc, char* argv[])
{
    bool verbose = true;
    uint32_t nCsma = 3;
    uint32_t numeroPacotes=1;


    CommandLine cmd(__FILE__);
    cmd.AddValue("nCsma", "numero de nos a mais", nCsma);
    cmd.AddValue("verbose", "avalia o eco", verbose);
    cmd.AddValue("nPackets", "Number of packets sent by the client (max 20)", numeroPacotes);
    
    cmd.Parse(argc, argv);



    if (verbose)
    {
        LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }


    nCsma    = (nCsma == 0) ? 1 : nCsma;
        if (numeroPacotes == 0) 
            numeroPacotes = 1;
        if (numeroPacotes > 20) 
         numeroPacotes = 20;

    NodeContainer P2PNo;
    P2PNo.Create(2);


    NodeContainer csmaNodes;
    csmaNodes.Add(P2PNo.Get(1));
    csmaNodes.Create(nCsma);

    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("2ms"));
    NetDeviceContainer lISTAP2P = pointToPoint.Install(P2PNo);

    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", StringValue("100Mbps"));
    csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));

    NetDeviceContainer csmaDevices;
    csmaDevices = csma.Install(csmaNodes);

    NodeContainer p2p2No;
    p2p2No.Add(csmaNodes.Get(nCsma)); 
    p2p2No.Create(1);                 

    PointToPointHelper NovoPontoPonto;
    NovoPontoPonto.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    NovoPontoPonto.SetChannelAttribute("Delay", StringValue("2ms"));
    NetDeviceContainer p2pDevices = NovoPontoPonto.Install(p2p2No);


    NodeContainer NosLista;
    NosLista.Add(p2p2No);
    NosLista.Add(csmaNodes.GetN() > 0 ? csmaNodes : NodeContainer());
    NosLista.Add(P2PNo);


 
    InternetStackHelper internet;
    internet.Install(NosLista);
    internet.Install(csmaNodes);
    internet.Install(p2p2No);
    internet.EnablePcapIpv4All("lab1-part2-ip");


    Ipv4AddressHelper endereco;
    endereco.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pInterfaces;
    p2pInterfaces = endereco.Assign(lISTAP2P);

    endereco.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer csmaInterfaces;
    csmaInterfaces = endereco.Assign(csmaDevices);
    endereco.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer p2p2Interfaces = endereco.Assign(p2pDevices);

    UdpEchoServerHelper echoServer(9);

    ApplicationContainer serverApps = echoServer.Install(p2p2No.Get(1));
    serverApps.Start(Seconds(1));
    serverApps.Stop(Seconds(30));

    UdpEchoClientHelper echoClient(p2p2Interfaces.GetAddress(1), 9);
    echoClient.SetAttribute("MaxPackets", UintegerValue(numeroPacotes));
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    echoClient.SetAttribute("PacketSize", UintegerValue(1024));
    ApplicationContainer clientApps = echoClient.Install(P2PNo.Get(0));
    clientApps.Start(Seconds(2.0));
    clientApps.Stop(Seconds(30.0));


    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    pointToPoint.EnablePcapAll("lab1-part2-p2p1");    
    csma.EnablePcap("lab1-part2-csma", csmaDevices.Get(1), true);
    NovoPontoPonto.EnablePcapAll("lab1-part2-p2p2");




    Simulator::Run();
    Simulator::Destroy();
    return 0;
}
