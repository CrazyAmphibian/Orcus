#pragma once
#include"../orcus.hpp"

#define ORCUS_LIB_NETWORK



void orcus_lib_network_resolve_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_addr_tostring(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_udp(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_close_socket(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_accept(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_remove_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_send_to_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_receive(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_tcp(orcus_state* O, const orcus_int args_in, const orcus_int args_out);

const orcus_int orcus_net_protocol_none = 0;
const orcus_int orcus_net_protocol_ipv4 = 1;
const orcus_int orcus_net_protocol_ipv6 = 2;

const orcus_int orcus_net_socket_none = 0;
const orcus_int orcus_net_socket_tcp = 1;
const orcus_int orcus_net_socket_udp = 2;




constexpr int orcus_max_pending_connections =32; //how many connections can pend at any given point
constexpr int orcus_max_connections=256; // how many total connection sockets we will store. only applicable to TCP.
