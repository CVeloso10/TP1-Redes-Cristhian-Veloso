#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("lab1-part1-code");

int
main (int argc, char *argv[])
{
  uint32_t nClients = 1;
  uint32_t nPackets = 1;

  CommandLine cmd (__FILE__);
  cmd.AddValue ("nClients", "number of clients", nClients);
  cmd.AddValue ("nPackets", "number of packets per client", nPackets);
  cmd.Parse (argc, argv);
  
  Time::SetResolution (Time::NS);
  LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
  LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);

  NodeContainer clients;
  clients.Create (nClients);

  NodeContainer server;
  server.Create (1);

  InternetStackHelper stack;
  stack.Install (clients);
  stack.Install (server);

  PointToPointHelper pointToPoint;
  pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
  pointToPoint.SetChannelAttribute ("Delay", StringValue ("2ms"));

  Ipv4AddressHelper address;
  Ipv4Address serverAddress;

  for (uint32_t i=0; i<nClients; i++)
  {
    NetDeviceContainer devices;
    devices = pointToPoint.Install (server.Get(0), clients.Get(i));
    std::string subnetpart1 = "10.1.";
    std::string subnetpart2 = std::to_string(i+1);
    std::string subnetpart3 = ".0";
    std::string subnet = subnetpart1 + subnetpart2 + subnetpart3;
    address.SetBase(subnet.c_str(), "255.255.255.0");
    Ipv4InterfaceContainer interfaces = address.Assign (devices);
    if (i == 0)
    { 
      serverAddress = interfaces.GetAddress(0);
    }
  }

  UdpEchoServerHelper echoServer (9);
  echoServer.SetAttribute("Port", UintegerValue(15));

  ApplicationContainer serverApps = echoServer.Install (server.Get (0));
  serverApps.Start (Seconds (1.0));
  serverApps.Stop (Seconds (20.0));

  Ptr<UniformRandomVariable> x = CreateObject<UniformRandomVariable>();
  x -> SetAttribute("Min", DoubleValue(2.0));
  x -> SetAttribute("Max", DoubleValue(7.0));
    
  for (uint32_t i=0; i<nClients; i++)
  {
    UdpEchoClientHelper echoClient(serverAddress, 15);
    echoClient.SetAttribute("MaxPackets", UintegerValue(nPackets));
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    echoClient.SetAttribute("PacketSize", UintegerValue(1024));
    ApplicationContainer clientApp = echoClient.Install(clients.Get(i));
    clientApp.Start(Seconds(x->GetValue()));
    clientApp.Stop(Seconds(20.0));
  }

  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();
  Simulator::Stop (Seconds (20.0));
  Simulator::Run ();
  Simulator::Destroy ();
  return 0;
}
