#pragma once
#include"../orcus.hpp"

#define ORCUS_LIB_NETWORK



void orcus_lib_network_resolve_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_addr_tostring(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_udp(orcus_state* O, const orcus_int args_in, const orcus_int args_out);
void orcus_lib_network_create_close_socket(orcus_state* O, const orcus_int args_in, const orcus_int args_out);

const orcus_int orcus_net_protocol_none = 0;
const orcus_int orcus_net_protocol_ipv4 = 1;
const orcus_int orcus_net_protocol_ipv6 = 2;

const orcus_int orcus_net_socket_none = 0;
const orcus_int orcus_net_socket_tcp = 1;
const orcus_int orcus_net_socket_udp = 2;




constexpr int udp_backlog_num=32;