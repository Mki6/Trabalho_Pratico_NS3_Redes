/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include <vector>
#include <sstream>

// Default Network Topology
//
//       10.1.1.0
// n0 -------------- n1
//    point-to-point
//

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("FirstScriptExample");

int
main(int argc, char* argv[]){
    uint32_t nClients = 1;   
    uint32_t nPackets = 1;   

    CommandLine cmd;
    cmd.AddValue("nClients", "numero de clientes", nClients);
    cmd.AddValue("nPackets", "numero de pacotes por cliente", nPackets);
    cmd.Parse(argc, argv);

    if (nClients > 5) 
        nClients = 5;
    if (nPackets > 5) 
        nPackets = 5;


    Time::SetResolution(Time::NS);
    LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
    LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);

    NodeContainer Servidor;
    Servidor.Create(1);             

    NodeContainer Cliente;
    Cliente.Create(nClients);      


    PointToPointHelper PontoPonto;
    PontoPonto.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    PontoPonto.SetChannelAttribute("Delay", StringValue("2ms"));

    std::vector<NetDeviceContainer> vetorDispositivos;
    vetorDispositivos.reserve(nClients);

    if (nClients >= 1) {
        NodeContainer ligacao0(Cliente.Get(0), Servidor.Get(0));
        vetorDispositivos.push_back(PontoPonto.Install(ligacao0));}

    for (uint32_t i = 1; i < nClients; ++i) {
        NodeContainer ligacao(Servidor.Get(0), Cliente.Get(i));
        vetorDispositivos.push_back(PontoPonto.Install(ligacao));}


    InternetStackHelper stack;
    stack.Install(Servidor);
    stack.Install(Cliente);
    

    Ipv4AddressHelper enderecoIP;
    std::vector<Ipv4InterfaceContainer> interfaces;
    interfaces.reserve(nClients);

    for (uint32_t i = 0; i < nClients; ++i) {
        std::ostringstream subnet;
        subnet << "10.1." << (i + 1) << ".0";
        enderecoIP.SetBase(subnet.str().c_str(), "255.255.255.0");
        interfaces.push_back(enderecoIP.Assign(vetorDispositivos[i]));}
   
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();


    uint16_t port = 15;
    UdpEchoServerHelper echoServer(port);
    ApplicationContainer serverApps = echoServer.Install(Servidor.Get(0));
    serverApps.Start(Seconds(1.0));
    serverApps.Stop(Seconds(20.0));

    Ptr<UniformRandomVariable> rng = CreateObject<UniformRandomVariable>();
    rng->SetAttribute("Min", DoubleValue(2.0));
    rng->SetAttribute("Max", DoubleValue(7.0));

    for (uint32_t i = 0; i < nClients; ++i) {
        UdpEchoClientHelper echoClient(Ipv4Address("10.1.1.2"), port);
        echoClient.SetAttribute("MaxPackets", UintegerValue(nPackets));
        echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0)));
        echoClient.SetAttribute("PacketSize", UintegerValue(1024));
        ApplicationContainer clientApp = echoClient.Install(Cliente.Get(i)); 
        clientApp.Start(Seconds(rng->GetValue()));
        clientApp.Stop(Seconds(20.0));
    }

    Simulator::Stop(Seconds(20.0));
    Simulator::Run();
    Simulator::Destroy();
    return 0;

    

   
}
