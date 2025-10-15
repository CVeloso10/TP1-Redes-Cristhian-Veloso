#include "ns3/core-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/network-module.h"
#include "ns3/applications-module.h"
#include "ns3/mobility-module.h"
// O módulo CSMA não é mais necessário
// #include "ns3/csma-module.h" 
#include "ns3/internet-module.h"
#include "ns3/yans-wifi-helper.h"
#include "ns3/ssid.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/gnuplot.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Lab1Part3");

int main (int argc, char *argv[])
{
  bool verbose = true;
  uint32_t nWifi = 3;
  uint32_t nPackets = 1; // Novo parâmetro
  bool tracing = false;

  CommandLine cmd (__FILE__);
  // Removido o nCsma, adicionado o nPackets
  cmd.AddValue ("nWifi", "Number of wifi STA devices per AP", nWifi);
  cmd.AddValue ("nPackets", "Number of packets to send", nPackets);
  cmd.AddValue ("verbose", "Tell echo applications to log if true", verbose);
  cmd.AddValue ("tracing", "Enable pcap tracing", tracing);

  cmd.Parse (argc,argv);

  // Limite ajustado para nWifi <= 9, como pede o roteiro
  if (nWifi > 9)
    {
      std::cout << "nWifi should be 9 or less." << std::endl;
      return 1;
    }
  
  // Limite para nPackets <= 20
  if (nPackets > 20)
  {
    nPackets = 20;
  }

  if (verbose)
    {
      LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
      LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

  // --- CRIAÇÃO DA TOPOLOGIA ---

  // 1. Backbone Ponto-a-Ponto (n0 e n1)
  NodeContainer p2pNodes;
  p2pNodes.Create (2);

  PointToPointHelper pointToPoint;
  pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
  pointToPoint.SetChannelAttribute ("Delay", StringValue ("2ms"));

  NetDeviceContainer p2pDevices;
  p2pDevices = pointToPoint.Install (p2pNodes);

  // 2. Primeira Rede Wi-Fi (à esquerda, conectada a n0)
  NodeContainer wifiStaNodes1;
  wifiStaNodes1.Create (nWifi);
  NodeContainer wifiApNode1 = p2pNodes.Get (0); // n0 é o AP da primeira rede

  // Canal e PHY separados para a primeira rede
  YansWifiChannelHelper channel1 = YansWifiChannelHelper::Default ();
  YansWifiPhyHelper phy1;
  phy1.SetChannel (channel1.Create ());

  // 3. Segunda Rede Wi-Fi (à direita, conectada a n1) - SUBSTITUI O CSMA
  NodeContainer wifiStaNodes2;
  wifiStaNodes2.Create (nWifi);
  NodeContainer wifiApNode2 = p2pNodes.Get (1); // n1 é o AP da segunda rede
  
  // Canal e PHY separados para a segunda rede ( requisito do trabalho)
  YansWifiChannelHelper channel2 = YansWifiChannelHelper::Default ();
  YansWifiPhyHelper phy2;
  phy2.SetChannel (channel2.Create ());

  // 4. Configuração dos MACs e instalação dos dispositivos Wi-Fi
  WifiHelper wifi;
  WifiMacHelper mac;
  Ssid ssid = Ssid ("ns-3-ssid"); // Mesmo SSID para ambas as redes, mas em canais diferentes

  // Instalação na Rede 1 (STAs e AP)
  NetDeviceContainer staDevices1;
  mac.SetType ("ns3::StaWifiMac", "Ssid", SsidValue (ssid));
  staDevices1 = wifi.Install (phy1, mac, wifiStaNodes1);

  NetDeviceContainer apDevices1;
  mac.SetType ("ns3::ApWifiMac", "Ssid", SsidValue (ssid));
  apDevices1 = wifi.Install (phy1, mac, wifiApNode1);
  
  // Instalação na Rede 2 (STAs e AP)
  NetDeviceContainer staDevices2;
  mac.SetType ("ns3::StaWifiMac", "Ssid", SsidValue (ssid));
  staDevices2 = wifi.Install (phy2, mac, wifiStaNodes2);

  NetDeviceContainer apDevices2;
  mac.SetType ("ns3::ApWifiMac", "Ssid", SsidValue (ssid));
  apDevices2 = wifi.Install (phy2, mac, wifiApNode2);

  MobilityHelper mobility;
  mobility.SetPositionAllocator ("ns3::GridPositionAllocator",
                                 "MinX", DoubleValue (0.0),
                                 "MinY", DoubleValue (0.0),
                                 "DeltaX", DoubleValue (5.0),
                                 "DeltaY", DoubleValue (10.0),
                                 "GridWidth", UintegerValue (3),
                                 "LayoutType", StringValue ("RowFirst"));

  mobility.SetMobilityModel ("ns3::RandomWalk2dMobilityModel",
                             "Bounds", RectangleValue (Rectangle (-50, 50, -50, 50)));
  
  mobility.Install (wifiStaNodes1);
  mobility.Install (wifiStaNodes2);

  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  
  mobility.Install (wifiApNode1);
  mobility.Install (wifiApNode2);

  InternetStackHelper stack;
  stack.Install (p2pNodes); // Instala nos APs
  stack.Install (wifiStaNodes1);
  stack.Install (wifiStaNodes2);

  Ipv4AddressHelper address;
  
  address.SetBase ("10.1.1.0", "255.255.255.0");
  address.Assign (p2pDevices);

  
  address.SetBase ("10.1.2.0", "255.255.255.0");
  Ipv4InterfaceContainer staInterfaces2 = address.Assign (staDevices2);
  address.Assign (apDevices2);
  
  
  address.SetBase ("10.1.3.0", "255.255.255.0");
  address.Assign (staDevices1);
  address.Assign (apDevices1);

  
  UdpEchoServerHelper echoServer (9);
  ApplicationContainer serverApps = echoServer.Install (wifiStaNodes2.Get (nWifi - 1));
  serverApps.Start (Seconds (1.0));
  serverApps.Stop (Seconds (25.0));

  UdpEchoClientHelper echoClient (staInterfaces2.GetAddress (nWifi - 1), 9);
  echoClient.SetAttribute ("MaxPackets", UintegerValue (nPackets));
  echoClient.SetAttribute ("Interval", TimeValue (Seconds (1.0)));
  echoClient.SetAttribute ("PacketSize", UintegerValue (1024));

  ApplicationContainer clientApps = echoClient.Install (wifiStaNodes1.Get (nWifi - 1));
  clientApps.Start (Seconds (2.0));
  clientApps.Stop (Seconds (25.0));

  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  Simulator::Stop (Seconds (25.0)); 

  if (tracing)
    {
      pointToPoint.EnablePcapAll ("lab1-part3");
      phy1.EnablePcap ("lab1-part3", apDevices1.Get (0));
      phy2.EnablePcap ("lab1-part3", apDevices2.Get (0));
    }

    // --- INÍCIO DO BLOCO PARA O GRÁFICO ---
      Gnuplot plot ("delay-plot-part3.png");
      plot.SetTitle ("End-to-End Delay vs. Packet Number (Wi-Fi)");
      plot.SetLegend ("Packet Number", "Delay (ms)");
      
      Gnuplot2dDataset dataset;
      dataset.SetTitle ("Wi-Fi Topology");
      dataset.SetStyle (Gnuplot2dDataset::LINES_POINTS);

      // !!! IMPORTANTE: Substitua estes valores pelos que você calculou da sua saída !!!
      dataset.Add (1, 68.1); // Atraso do primeiro pacote (com ARP)
      dataset.Add (2, 45.2);
      dataset.Add (3, 58.1);
      dataset.Add (4, 51.3);
      dataset.Add (5, 49.5);
      dataset.Add (6, 62.0);
      dataset.Add (7, 55.4);
      dataset.Add (8, 48.9);
      dataset.Add (9, 60.1);
      dataset.Add (10, 53.7);
      
      plot.AddDataset (dataset);

      std::ofstream plotFile ("delay-plot-part3.plt");
      plot.GenerateOutput (plotFile);
      plotFile.close ();
    // --- FIM DO BLOCO PARA O GRÁFICO ---

    
  Simulator::Run ();
  Simulator::Destroy ();
  return 0;
}