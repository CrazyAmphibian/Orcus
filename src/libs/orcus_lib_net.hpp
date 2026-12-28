#pragma once
#include"../orcus.hpp"

#define ORCUS_LIB_NETWORK



void orcus_lib_network_resolve_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_addr_tostring(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_addr_fromstring(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_udp(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_close_socket(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_accept(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_remove_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_send_to_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_receive(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_tcp(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_connect(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_listen(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_send_to_handle(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_send_to_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_send_to_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_handle_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_open(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_protocol(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_get_type(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_buffered(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_socket_receive_bytes(orcus_state* O, const orcus_int args_in, const orcus_int args_out);

const orcus_int orcus_net_protocol_none = 0;
const orcus_int orcus_net_protocol_ipv4 = 1;
const orcus_int orcus_net_protocol_ipv6 = 2;

const orcus_int orcus_net_socket_none = 0;
const orcus_int orcus_net_socket_tcp = 1;
const orcus_int orcus_net_socket_udp = 2;




const orcus_int orcus_max_pending_connections =32; //how many connections can pend at any given point

const orcus_int orcus_max_connections=256; // how many total connection sockets we will store. only applicable to TCP.

const orcus_int orcus_size_ipv4_addr=4 ; // how large a IPv4 address is
const orcus_int orcus_size_ipv6_addr=16; // how large a IPv6 address is
