
#ifdef _WIN32
#pragma comment(lib,"Ws2_32.lib")
#include<winsock2.h>
#include<WS2tcpip.h>
#include<ws2def.h>
#include<Windows.h>
#else
#include<errno.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<sys/ioctl.h>
#include<fcntl.h>
#include<netdb.h>
#include<poll.h>
#include<unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#endif
#include <malloc.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

//orcus headers come later because thanks windows (windows.h is included in orcus.hpp, and conflicts with winsock2.h if included first)
#include"../orcus.hpp"
#include"../orcus_error.hpp"

#include"orcus_lib_net.hpp"



inline int sockettype_to_orcus_enum(int socktype) {
#ifdef _WIN32
	switch (socktype) {
		case SOCK_STREAM:
			return orcus_net_socket_tcp;
		case SOCK_DGRAM:
			return orcus_net_socket_udp;
	}
#else
	switch (socktype) {
		case SOCK_STREAM:
			return orcus_net_socket_tcp;
		case SOCK_DGRAM:
			return orcus_net_socket_udp;
	}
#endif

	return orcus_net_socket_none;
}

inline int protocoltype_to_orcus_enum(int family) {
#ifdef _WIN32
	switch (family) {
		case AF_INET:
			return orcus_net_protocol_ipv4;
		case AF_INET6:
			return orcus_net_protocol_ipv6;
	}
#else
	switch (family) {
		case AF_INET:
			return orcus_net_protocol_ipv4;
		case AF_INET6:
			return orcus_net_protocol_ipv6;
	}
#endif

	return orcus_net_protocol_none;
}

void orcus_lib_network_resolve_address(orcus_state* O,const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O,args_in,1)) { return; }

	orcus_variable var_str;
	orcus_popstack(O,&var_str);
	if (var_str.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_str, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&var_str);
		return;
	}

	if (!args_out) {
		orcus_release_var(&var_str);
		return;
	}

	char* cstr = orcus_mstring_to_cstring((orcus_string*)var_str.data.p);
	if (!cstr) {
		orcus_release_var(&var_str);
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}

	orcus_int n = 0;
	orcus_array* narr = orcus_newarray();
	if (!narr) {
		orcus_release_var(&var_str);
		free(cstr);
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}

#ifdef _WIN32
	addrinfo hint;
	memset(&hint, 0, sizeof(hint));
	hint.ai_family = AF_UNSPEC;
	hint.ai_flags = AI_CANONNAME;

	addrinfo* infodata=nullptr;
	int result = getaddrinfo(cstr,NULL,&hint,&infodata);
	free(cstr);
	orcus_release_var(&var_str);
	if (!result) {
		for(addrinfo* workinginfo=infodata;workinginfo;workinginfo=workinginfo->ai_next){
			//IPV4 or IPV6 only, UDP or TCP only
			if ((workinginfo->ai_family == AF_INET || workinginfo->ai_family == AF_INET6)) {
				orcus_variable temp;
				orcus_table* dataholder = orcus_newtable();
				if (!dataholder) {
					orcus_destroyarray(narr);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					freeaddrinfo(infodata);
					return;
				}

				unsigned char type = (workinginfo->ai_family == AF_INET) ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
				orcus_string* addrstr = (orcus_string*)malloc(sizeof(orcus_string));
				if (!addrstr) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					freeaddrinfo(infodata);
					return;
				}
				memset(addrstr, 0, sizeof(addrstr));

				if (workinginfo->ai_family == AF_INET) { //IPV4
					sockaddr_in* addr = (sockaddr_in*)workinginfo->ai_addr;
					uint32_t ip = addr->sin_addr.S_un.S_addr;
					orcus_mstring_addchars(addrstr, (char*)&ip, sizeof(uint32_t));
				}
				else { //IPV6
					sockaddr_in6* addr = (sockaddr_in6*)workinginfo->ai_addr;
					unsigned char* ip = addr->sin6_addr.u.Byte;
					orcus_mstring_addchars(addrstr, (char*)ip, sizeof(addr->sin6_addr.u.Byte));
				}	
				temp.type = ORCUS_TYPE_STRING;
				temp.data.p = addrstr;
				if (orcus_table_set_cstring_keyvalue(dataholder, "address", &temp) == -1) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					orcus_mstring_delete(addrstr);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				
				if (workinginfo->ai_canonname) {
					orcus_string* cns=orcus_cstring_to_mstring(workinginfo->ai_canonname,strlen(workinginfo->ai_canonname));
					if (!cns) {
						orcus_destroyarray(narr);
						orcus_destroytable(dataholder);
						orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
						return;
					}
					temp.type = ORCUS_TYPE_STRING;
					temp.data.p = cns;
					if (orcus_table_set_cstring_keyvalue(dataholder, "name", &temp) == -1) {
						orcus_destroyarray(narr);
						orcus_destroytable(dataholder);
						orcus_mstring_delete(cns);
						freeaddrinfo(infodata);
						orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
						return;
					}
				}
				

				temp.type = ORCUS_TYPE_INT;
				temp.data.i = protocoltype_to_orcus_enum(workinginfo->ai_family);
				if (orcus_table_set_cstring_keyvalue(dataholder, "protocol", &temp) == -1) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				
				temp.type = ORCUS_TYPE_TABLE;
				temp.data.p = dataholder;
				if (!orcus_setarray(narr, &temp, n)) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				n++;

			}
		}
		freeaddrinfo(infodata);
	}
#else
	addrinfo hint;
	memset(&hint, 0, sizeof(hint));
	hint.ai_family = AF_UNSPEC;
	hint.ai_flags = AI_CANONNAME;

	addrinfo* infodata = nullptr;
	int result = getaddrinfo(cstr, NULL, &hint, &infodata);
	free(cstr);
	orcus_release_var(&var_str);
	if (!result) {
		for (addrinfo* workinginfo = infodata; workinginfo; workinginfo = workinginfo->ai_next) {
			//IPV4 or IPV6 only, UDP or TCP only
			if ((workinginfo->ai_family == AF_INET || workinginfo->ai_family == AF_INET6)) {
				orcus_variable temp;
				orcus_table* dataholder = orcus_newtable();
				if (!dataholder) {
					orcus_destroyarray(narr);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					freeaddrinfo(infodata);
					return;
				}

				unsigned char type = (workinginfo->ai_family == AF_INET) ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
				orcus_string* addrstr = (orcus_string*)malloc(sizeof(orcus_string));
				if (!addrstr) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					freeaddrinfo(infodata);
					return;
				}
				memset(addrstr, 0, sizeof(addrstr));

				if (workinginfo->ai_family == AF_INET) { //IPV4
					sockaddr_in* addr = (sockaddr_in*)workinginfo->ai_addr;
					orcus_mstring_addchars(addrstr, (char*)&addr->sin_addr, orcus_size_ipv4_addr);
				}
				else { //IPV6
					sockaddr_in6* addr = (sockaddr_in6*)workinginfo->ai_addr;
					orcus_mstring_addchars(addrstr, (char*)&addr->sin6_addr, orcus_size_ipv6_addr);
				}
				temp.type = ORCUS_TYPE_STRING;
				temp.data.p = addrstr;
				if (orcus_table_set_cstring_keyvalue(dataholder, "address", &temp) == -1) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					orcus_mstring_delete(addrstr);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}

				if (workinginfo->ai_canonname) {
					orcus_string* cns = orcus_cstring_to_mstring(workinginfo->ai_canonname, strlen(workinginfo->ai_canonname));
					if (!cns) {
						orcus_destroyarray(narr);
						orcus_destroytable(dataholder);
						orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
						return;
					}
					temp.type = ORCUS_TYPE_STRING;
					temp.data.p = cns;
					if (orcus_table_set_cstring_keyvalue(dataholder, "name", &temp) == -1) {
						orcus_destroyarray(narr);
						orcus_destroytable(dataholder);
						orcus_mstring_delete(cns);
						freeaddrinfo(infodata);
						orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
						return;
					}
				}


				temp.type = ORCUS_TYPE_INT;
				temp.data.i = protocoltype_to_orcus_enum(workinginfo->ai_family);
				if (orcus_table_set_cstring_keyvalue(dataholder, "protocol", &temp) == -1) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}

				temp.type = ORCUS_TYPE_TABLE;
				temp.data.p = dataholder;
				if (!orcus_setarray(narr, &temp, n)) {
					orcus_destroyarray(narr);
					orcus_destroytable(dataholder);
					freeaddrinfo(infodata);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				n++;

			}
		}
		freeaddrinfo(infodata);
	}
#endif


	orcus_variable out;
	out.type = ORCUS_TYPE_ARRAY;
	out.data.p = narr;
	orcus_pushstack(O, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_addr_tostring(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable var_str;
	orcus_popstack(O, &var_str);
	if (var_str.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_str, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&var_str);
		return;
	}
	orcus_string* in_str = (orcus_string*)var_str.data.p;

	if (!args_out) {
		orcus_release_var(&var_str);
		return;
	}

	char buffer[64] = {'\0'};
	orcus_string* nstr = nullptr;
	char* in_chars = in_str->ptr;
	if (in_str->size == sizeof(uint32_t)) { //ipv4 address
		int n=snprintf(buffer, sizeof(buffer), "%hhu.%hhu.%hhu.%hhu", in_chars[0], in_chars[1], in_chars[2], in_chars[3]);
		nstr = orcus_cstring_to_mstring(buffer, n);
	}else if(in_str->size==16) { //ipv6 address
		unsigned short b1 = (((short)in_chars[0])<<8) | in_chars[1];
		unsigned short b2 = (((short)in_chars[2])<<8) | in_chars[3];
		unsigned short b3 = (((short)in_chars[4])<<8) | in_chars[5];
		unsigned short b4 = (((short)in_chars[6])<<8) | in_chars[7];
		unsigned short b5 = (((short)in_chars[8])<<8) | in_chars[9];
		unsigned short b6 = (((short)in_chars[10])<<8) | in_chars[11];
		unsigned short b7 = (((short)in_chars[12])<<8) | in_chars[13];
		unsigned short b8 = (((short)in_chars[14])<<8) | in_chars[15];
		int n = snprintf(buffer, sizeof(buffer), "%hX:%hX:%hX:%hX:%hX:%hX:%hX:%hX",b1,b2,b3,b4,b5,b6,b7,b8);
		nstr = orcus_cstring_to_mstring(buffer, n);
	}
	else { //idiot address
		nstr = orcus_cstring_const_to_mstring("invalid address", 15);
	}

	if (!nstr) {
		orcus_release_var(&var_str);
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}

	orcus_variable out;
	out.type = ORCUS_TYPE_STRING;
	out.data.p = nstr;
	orcus_pushstack(O, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}

void orcus_lib_network_addr_fromstring(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	orcus_variable var_str;
	orcus_popstack(O, &var_str);
	if (var_str.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_str, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&var_str);
		return;
	}
	orcus_string* in_str = (orcus_string*)var_str.data.p;

	if (!args_out) {
		orcus_release_var(&var_str);
		return;
	}

	char* cstr = orcus_mstring_to_cstring(in_str);
	if (!cstr) {
		orcus_release_var(&var_str);
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}
	orcus_release_var(&var_str);

	char buffer[orcus_size_ipv6_addr] = {'\0'};

	int len = 0;
	if (inet_pton(AF_INET, cstr, buffer)== 1) { //IPv4
		len = orcus_size_ipv4_addr;
	}else if(inet_pton(AF_INET6, cstr, buffer) == 1) {//IPv6
		len = orcus_size_ipv6_addr;
	}
	else {
		len = 0;
	}

	free(cstr);

	if (len > 0) {
		orcus_string* nstr = orcus_cstring_to_mstring(buffer, len);
		if (!nstr) {
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			return;
		}
		orcus_variable out;
		out.type = ORCUS_TYPE_STRING;
		out.data.p = nstr;
		orcus_pushstack(O, &out);
	}
	else {
		orcus_variable out;
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
		orcus_pushstack(O, &out);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


//takes: port (optional) returns: socket object, opened port 
void orcus_lib_network_create_udp(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 0,2)) { return; }

	bool ipv4 = false;
	if (args_in >= 2) {
		orcus_variable v;
		orcus_popstack(O, &v);
		ipv4 = orcus_checkbool(&v);
		orcus_release_var(&v);
	}

	unsigned short port = 0;
	if (args_in>=1) {
		orcus_variable v;
		orcus_popstack(O, &v);
		if (v.type != ORCUS_TYPE_INT && v.type) {
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_INT, 1);
			orcus_release_var(&v);
			return;
		}
		if(v.type)port = (unsigned short)(v.data.i&0xFFFF);
	}
	

	orcus_socketwrapper* swrap =(orcus_socketwrapper*)malloc(sizeof(orcus_socketwrapper));
	if (!swrap) {
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}
	memset(swrap, 0, sizeof(orcus_socketwrapper));
	swrap->sockettype = orcus_net_socket_udp;

	size_t size_addr = 0;
	sockaddr_storage addrptr = { 0 };
	int zero = 0;
#ifdef _WIN32	
	u_long one = 1;
	SOCKET s;

	if (ipv4) {
		s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#ifdef ORCUS_DEBUG
		if (s == INVALID_SOCKET)printf("IPv4 UDP socket failed to be created, code %i (%s)\n", WSAGetLastError(),strerror(WSAGetLastError()));
#endif
		ioctlsocket(s, FIONBIO, &one);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr = in4addr_any;
		size_addr = sizeof(sockaddr_in);
		*((sockaddr_in*)&addrptr) = addr;
	}
	else {
		s = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
#ifdef ORCUS_DEBUG
		if (s == INVALID_SOCKET)printf("IPv6 UDP socket failed to be created, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, (char*)&zero, sizeof(zero));
		ioctlsocket(s, FIONBIO, &one);
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		*((sockaddr_in6*)&addrptr) = addr;
	}

	if (s!=INVALID_SOCKET && bind(s, (sockaddr*)&addrptr, (int)size_addr) == 0) {
		int len = (int)size_addr;
		getsockname(s, (sockaddr*)&addrptr, &len);
		if (ipv4) {
			port = ntohs( ((sockaddr_in*)&addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)&addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		
		swrap->open = true;
		swrap->sockethandle = s;
		swrap->protocoltype = ipv4 ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_SOCKET;
			out.data.p = swrap;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = port;
			orcus_pushstack(O, &out);
		}
		
	}
	else {
		if (s != INVALID_SOCKET) {
#ifdef ORCUS_DEBUG
			printf("UDP socket failed to bind, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
			closesocket(s);
		}
		free(swrap);
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_NIL;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
	}
	
#else
	int s;

	if (ipv4) {
		s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#ifdef ORCUS_DEBUG
		if (s == -1)printf("IPv4 UDP socket failed to be created, code %i (%s)\n", errno, strerror(errno));
#endif
		int flags = fcntl(s, F_GETFL, 0);
		fcntl(s,F_SETFL,flags | O_NONBLOCK);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr.s_addr = INADDR_ANY;
		size_addr = sizeof(sockaddr_in);
		*((sockaddr_in*)&addrptr) = addr;
	}
	else {
		s = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
#ifdef ORCUS_DEBUG
		if (s == -1)printf("IPv6 UDP socket failed to be created, code %i (%s)\n", errno, strerror(errno));
#endif
		int flags = fcntl(s, F_GETFL, 0);
		fcntl(s, F_SETFL, flags | O_NONBLOCK);
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, &zero, sizeof(zero));
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		*((sockaddr_in6*)&addrptr) = addr;
	}

	if (s != -1 && bind(s, (sockaddr*)&addrptr, size_addr) == 0) {
		int len = size_addr;
		getsockname(s, (sockaddr*)&addrptr, &len);
		if (ipv4) {
			port = ntohs(((sockaddr_in*)&addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)&addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}

		swrap->open = true;
		swrap->sockethandle = s;
		swrap->protocoltype = ipv4 ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_SOCKET;
			out.data.p = swrap;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = port;
			orcus_pushstack(O, &out);
		}

	}
	else {

		if (s != -1) { 
#ifdef ORCUS_DEBUG
			printf("UDP socket failed to bind, code %i (%s)\n", errno, strerror(errno));
#endif
			close(s); 
		}
		free(swrap);
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_NIL;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
	}

#endif



	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 2);
}


//takes: port (optional) returns: socket object, opened port 
void orcus_lib_network_create_tcp(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 0, 2)) { return; }

	bool ipv4 = false;
	if (args_in >= 2) {
		orcus_variable v;
		orcus_popstack(O, &v);
		ipv4 = orcus_checkbool(&v);
		orcus_release_var(&v);
	}

	unsigned short port = 0;
	if (args_in >= 1) {
		orcus_variable v;
		orcus_popstack(O, &v);
		if (v.type != ORCUS_TYPE_INT && v.type) {
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_INT, 1);
			orcus_release_var(&v);
			return;
		}
		if (v.type)port = (unsigned short)(v.data.i & 0xFFFF);
	}


	orcus_socketwrapper* swrap = (orcus_socketwrapper*)malloc(sizeof(orcus_socketwrapper));
	if (!swrap) {
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}
	memset(swrap, 0, sizeof(orcus_socketwrapper));
	swrap->sockettype = orcus_net_socket_tcp;

#ifdef _WIN32
	SOCKET* clientbuffer=(SOCKET*)malloc(orcus_max_connections * sizeof(SOCKET));
#else
	int* clientbuffer = (int*)malloc(orcus_max_connections * sizeof(int));
#endif
	swrap->connected_sockets = clientbuffer;
	if (!clientbuffer) {
		free(swrap);
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}

	size_t size_addr = 0;
	sockaddr_storage addrptr = { 0 };
	int zero = 0;
	int one = 1;
#ifdef _WIN32
	u_long one_ul = 1;
	SOCKET s;
	

	if (ipv4) {
		s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#ifdef ORCUS_DEBUG
		if (s == INVALID_SOCKET)printf("IPv4 TCP socket failed to be created, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
		setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof(one));
		ioctlsocket(s, FIONBIO, &one_ul);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr = in4addr_any;
		size_addr = sizeof(sockaddr_in);
		*((sockaddr_in*)&addrptr) = addr;
	}
	else {
		s = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
#ifdef ORCUS_DEBUG
		if (s == INVALID_SOCKET)printf("IPv6 TCP socket failed to be created, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, (char*)&zero, sizeof(zero));
		setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof(one));
		ioctlsocket(s, FIONBIO, &one_ul);
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		*((sockaddr_in6*)&addrptr) = addr;
	}

	if (s != INVALID_SOCKET && bind(s, (sockaddr*)&addrptr, (int)size_addr) == 0) {
		int len = (int)size_addr;
		getsockname(s, (sockaddr*)&addrptr, &len);
		if (ipv4) {
			port = ntohs(((sockaddr_in*)&addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)&addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}

		swrap->open = true;
		swrap->sockethandle = s;
		swrap->protocoltype = ipv4 ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_SOCKET;
			out.data.p = swrap;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = port;
			orcus_pushstack(O, &out);
		}

	}
	else {
		if (s != INVALID_SOCKET) {
#ifdef ORCUS_DEBUG
			printf("TCP socket failed to bind, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
			closesocket(s);
		}
		free(swrap);
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_NIL;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
	}

#else
	int s;

	if (ipv4) {
		s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#ifdef ORCUS_DEBUG
		if (s == -1)printf("IPv4 TCP socket failed to be created, code %i (%s)\n", errno, strerror(errno));
#endif
		setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
		int flags = fcntl(s, F_GETFL, 0);
		fcntl(s, F_SETFL, flags | O_NONBLOCK);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr.s_addr = INADDR_ANY;
		size_addr = sizeof(sockaddr_in);
		*((sockaddr_in*)&addrptr) = addr;
	}
	else {
		s = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
#ifdef ORCUS_DEBUG
		if (s == -1)printf("IPv6 TCP socket failed to be created, code %i (%s)\n", errno, strerror(errno));
#endif
		setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
		int flags = fcntl(s, F_GETFL, 0);
		fcntl(s, F_SETFL, flags | O_NONBLOCK);
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, &zero, sizeof(zero));
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		*((sockaddr_in6*)&addrptr) = addr;
	}

	if (s != -1 && bind(s, (sockaddr*)&addrptr, size_addr) == 0) {
		int len = size_addr;
		getsockname(s, (sockaddr*)&addrptr, &len);
		if (ipv4) {
			port = ntohs(((sockaddr_in*)&addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)&addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}

		swrap->open = true;
		swrap->sockethandle = s;
		swrap->protocoltype = ipv4 ? orcus_net_protocol_ipv4 : orcus_net_protocol_ipv6;
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_SOCKET;
			out.data.p = swrap;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = port;
			orcus_pushstack(O, &out);
		}

	}
	else {
		if (s != -1) {
#ifdef ORCUS_DEBUG
			printf("TCP socket failed to bind, code %i (%s)\n", errno, strerror(errno));
#endif
			close(s);
		}
		free(swrap);
		orcus_variable out;
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_NIL;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i = 0;
			orcus_pushstack(O, &out);
		}
	}

#endif



	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 2);
}


//takes: socket
void orcus_lib_network_close_socket(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}
	
	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	if (s->open) {
#ifdef _WIN32
		closesocket(s->sockethandle);
#else
		close(s->sockethandle);
#endif
		s->open = false;

		if (s->connected_sockets) {
			while (s->num_connected_sockets--) {
#ifdef _WIN32
				closesocket(s->connected_sockets[s->num_connected_sockets]);
#else
				close(s->connected_sockets[s->num_connected_sockets]);
#endif
			}
			s->connected_sockets = nullptr;
		}
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 0);
}

//takes: socket
void orcus_lib_network_socket_accept(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1, 2)) { return; }

	orcus_variable max;
	if (args_in > 1) {
		if (max.type && max.type != ORCUS_TYPE_INT && max.type) {
			orcus_release_var(&max);
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &max, ORCUS_TYPE_INT, 2);
			return;
		}
	}
	else {
		max.type = ORCUS_TYPE_NIL;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_array* narr = nullptr;
	if (args_out) {
		narr = orcus_newarray();
		if (!narr) {
			orcus_release_var(&v);
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			return;
		}
	}
	int one = 1;

	orcus_int n = 0;
	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	if (s->open && s->sockettype == orcus_net_socket_tcp && s->num_connected_sockets < orcus_max_connections) {
#ifdef _WIN32
		u_long one_ul = 1;
	read_additional_connection:
		if (!max.type || max.data.i > n) {
			SOCKET news = accept(s->sockethandle, NULL, NULL);
			if (news != INVALID_SOCKET) {
				setsockopt(news, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof(one));
				ioctlsocket(news, FIONBIO, &one_ul);
				s->connected_sockets[s->num_connected_sockets] = news;
				s->num_connected_sockets++;
				if (narr) {
					orcus_variable v;
					v.type = ORCUS_TYPE_INT;
					v.data.i = (orcus_int)news;
					if (!orcus_setarray(narr, &v, n)) {
						orcus_release_var(&v);
						orcus_destroyarray(narr);
						orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
						return;
					}
				}
				n++;
				if (s->num_connected_sockets < orcus_max_connections)goto read_additional_connection;
			}
		}
#else
	read_additional_connection:
	if (!max.type || max.data.i > n) {
		int news = accept(s->sockethandle, NULL, NULL);
		if (news != -1) {
			setsockopt(news, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
			int flags = fcntl(news, F_GETFL, 0);
			fcntl(news, F_SETFL, flags | O_NONBLOCK);
			s->connected_sockets[s->num_connected_sockets] = news;
			s->num_connected_sockets++;
			if (narr) {
				orcus_variable v;
				v.type = ORCUS_TYPE_INT;
				v.data.i = (orcus_int)news;
				if (!orcus_setarray(narr, &v, n)) {
					orcus_release_var(&v);
					orcus_destroyarray(narr);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
			}
			n++;
			if (s->num_connected_sockets < orcus_max_connections)goto read_additional_connection;
		}
	}
#endif

	}
	orcus_release_var(&v);

	if (args_out) {
		orcus_variable out;
		out.data.p = narr;
		out.type = ORCUS_TYPE_ARRAY;
		orcus_pushstack(O, &out);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_socket_get_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	if (!args_out) {
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;

	orcus_array* narr = orcus_newarray();

	if (!narr) {
		orcus_release_var(&v);
		orcus_raise_error(O,ORCUS_ERROR_ALLOCATION);
		return;
	}

	auto n=s->num_connected_sockets;
	while (n--) {
		orcus_variable v;
		v.type = ORCUS_TYPE_INT;
		v.data.i = s->connected_sockets[n];
		if (!orcus_setarray(narr, &v, n)) {
			orcus_release_var(&v);
			orcus_destroyarray(narr);
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			return;
		}
	}


	orcus_variable out;
	out.type = ORCUS_TYPE_ARRAY;
	out.data.p=narr;


	orcus_release_var(&v);

	orcus_pushstack(O, &out);
	
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_socket_remove_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 2)) { return; }


	orcus_variable idx;
	orcus_popstack(O, &idx);
	if (idx.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &idx, ORCUS_TYPE_INT, 2);
		orcus_release_var(&idx);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}


	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;

	auto n = s->num_connected_sockets;
	while (n--) {
		if ( (orcus_int)s->connected_sockets[n] == idx.data.i) {
#ifdef _WIN32
			closesocket(s->connected_sockets[n]);
#else
			pclose(s->connected_sockets[n]);
#endif
			s->num_connected_sockets--;
			s->connected_sockets[n] = s->connected_sockets[s->num_connected_sockets]; //swap with the last valid socket to keep the list continuous. works even if this is the last element
			break;
		}
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 0);
}


//takes: socket, address, port, data. returns: number of bytes that will be sent
void orcus_lib_network_socket_send_to_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 4)) { return; }


	orcus_variable msgrvar;
	orcus_popstack(O, &msgrvar);
	if (msgrvar.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &msgrvar, ORCUS_TYPE_STRING, 4);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable portvar;
	orcus_popstack(O, &portvar);
	if (portvar.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &portvar, ORCUS_TYPE_INT, 3);
		orcus_release_var(&portvar);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable addrvar;
	orcus_popstack(O, &addrvar);
	if (addrvar.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &addrvar, ORCUS_TYPE_STRING, 2);
		orcus_release_var(&addrvar);
		orcus_release_var(&portvar);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		orcus_release_var(&addrvar);
		orcus_release_var(&portvar);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	orcus_string* msg = (orcus_string*)msgrvar.data.p;
	orcus_string* ip = (orcus_string*)addrvar.data.p;
	portvar.data.i &= 0xFFFF; //only look at lowest 16 bits

	orcus_variable out;
	out.type = ORCUS_TYPE_INT;
	out.data.i = 0;

	sockaddr_storage addr = {0};
	int addr_size = 0;

#ifdef _WIN32
	int size_sent;

	if (s->protocoltype == orcus_net_protocol_ipv4) { //ipv4
		if (ip->size != sizeof(uint32_t)) { //invalid IP check
			goto exit;
		}
		sockaddr_in d_addr = {};
		addr_size = sizeof(d_addr);
		memcpy( &(d_addr.sin_addr) , ip->ptr, 4);
		d_addr.sin_port = htons((unsigned short)portvar.data.i);
		d_addr.sin_family = AF_INET;
		*((sockaddr_in*)&addr) = d_addr;
	}
	else { //ipv6
		if (ip->size != 16) { //invalid IP check
			goto exit;
		}
		sockaddr_in6 d_addr = {};
		addr_size = sizeof(d_addr);
		memcpy(&(d_addr.sin6_addr), ip->ptr, 16);
		d_addr.sin6_port = htons((unsigned short)portvar.data.i);
		d_addr.sin6_family = AF_INET6;
		*((sockaddr_in6*)&addr) = d_addr;
	}

	size_sent = sendto(s->sockethandle,msg->ptr ,(int)msg->size,0, (sockaddr*)&addr,(int)addr_size);
	if (size_sent == SOCKET_ERROR) {//error
		size_sent = 0;
#ifdef ORCUS_DEBUG
		printf("socket failed to send to address, code %i (%s)\n", WSAGetLastError(), strerror(WSAGetLastError()));
#endif
	}
	out.data.i = size_sent;
#else
	size_t size_sent;

	if (s->protocoltype == orcus_net_protocol_ipv4) { //ipv4
		if (ip->size != sizeof(uint32_t)) { //invalid IP check
			goto exit;
		}
		sockaddr_in d_addr = {};
		addr_size = sizeof(d_addr);
		memcpy(&(d_addr.sin_addr), ip->ptr, 4);
		d_addr.sin_port = htons(portvar.data.i);
		d_addr.sin_family = AF_INET;
		*((sockaddr_in*)&addr) = d_addr;
	}
	else { //ipv6
		if (ip->size != 16) { //invalid IP check
			goto exit;
		}
		sockaddr_in6 d_addr = {};
		addr_size = sizeof(d_addr);
		memcpy(&(d_addr.sin6_addr), ip->ptr, 16);
		d_addr.sin6_port = htons(portvar.data.i);
		d_addr.sin6_family = AF_INET6;
		*((sockaddr_in6*)&addr) = d_addr;
	}

	size_sent = sendto(s->sockethandle, msg->ptr, msg->size, 0, (sockaddr*)&addr, addr_size);
	if (size_sent==-1) {//error
#ifdef ORCUS_DEBUG
		printf("socket to send to address, code %i (%s)\n", errno, strerror(errno));
#endif
		size_sent = 0;
	}
	out.data.i = size_sent;
#endif

	exit:

	if (args_out) {
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);
	orcus_release_var(&addrvar);
	orcus_release_var(&portvar);
	orcus_release_var(&msgrvar);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


//takes: socket, handle, data. returns: number of bytes that will be sent
void orcus_lib_network_socket_send_to_handle(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 3)) { return; }


	orcus_variable msgrvar;
	orcus_popstack(O, &msgrvar);
	if (msgrvar.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &msgrvar, ORCUS_TYPE_STRING, 4);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable handlevar;
	orcus_popstack(O, &handlevar);
	if (handlevar.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &handlevar, ORCUS_TYPE_INT, 3);
		orcus_release_var(&handlevar);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	orcus_string* msg = (orcus_string*)msgrvar.data.p;

	orcus_variable out;
	out.type = ORCUS_TYPE_INT;
	out.data.i = 0;

#ifdef _WIN32
	int size_sent=0;
	
	auto n = s->num_connected_sockets;
	while (n--) {
		if (s->connected_sockets[n] == handlevar.data.i) {
			size_sent = send(s->connected_sockets[n], msg->ptr, (int)msg->size, 0);
			if (size_sent == SOCKET_ERROR) {//error
				size_sent = 0;
			}
			break;
		}
	}

	out.data.i = size_sent;
#else
	size_t size_sent=0;

	auto n = s->num_connected_sockets;
	while (n--) {
		if (s->connected_sockets[n] == handlevar.data.i) {
			size_sent = send(s->connected_sockets[n], msg->ptr, msg->size, 0);
			if (size_sent==-1) {//error
				size_sent = 0;
			}
			break;
		}
	}

	out.data.i = size_sent;
#endif


	if (args_out) {
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);
	orcus_release_var(&msgrvar);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


//takes: socket, data. returns: number of bytes that will be sent
void orcus_lib_network_socket_send_to_connected(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 2)) { return; }


	orcus_variable msgrvar;
	orcus_popstack(O, &msgrvar);
	if (msgrvar.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &msgrvar, ORCUS_TYPE_STRING, 4);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		orcus_release_var(&msgrvar);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	orcus_string* msg = (orcus_string*)msgrvar.data.p;

	orcus_variable out;
	out.type = ORCUS_TYPE_INT;
	out.data.i = 0;

#ifdef _WIN32
	int size_sent = 0;

	
	size_sent = send(s->sockethandle, msg->ptr, (int)msg->size, 0);
	if (size_sent == SOCKET_ERROR) {//error
		size_sent = 0;
	}

	out.data.i = size_sent;
#else
	size_t size_sent = 0;

	size_sent = send(s->sockethandle, msg->ptr, msg->size, 0);
	if (size_sent==-1) {//error
		size_sent = 0;
	}

	out.data.i = size_sent;
#endif


	if (args_out) {
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);
	orcus_release_var(&msgrvar);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


//takes: socket, optional handle (TCP only). returns: string, ip and port (UDP) or handle (TCP)
void orcus_lib_network_socket_receive(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1,2)) { return; }


	orcus_variable handlevar;
	handlevar.type = ORCUS_TYPE_NIL;
	if (args_in >= 2) {
		orcus_popstack(O, &handlevar);
		if (handlevar.type && handlevar.type != ORCUS_TYPE_INT) {
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &handlevar, ORCUS_TYPE_INT, 2);
			orcus_release_var(&handlevar);
			return;
		}
	}


	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	
	char* data = nullptr;
	orcus_int data_size = 0;
	unsigned short port=0;
	orcus_string* address=nullptr;
	orcus_string* data_str = nullptr;
	int readsockettype = 0;


	sockaddr_storage addr = {0};
	int size_addr = sizeof(sockaddr_storage);

#ifdef _WIN32

	SOCKET readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = INVALID_SOCKET; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				WSAPoll(&pd, 1, 0);
				if (pd.revents & POLLIN ) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != INVALID_SOCKET) {
			u_long neededlen = 0;
			ioctlsocket(readfrom, FIONREAD, &neededlen);

			data = (char*)malloc(neededlen);
			if (!data && neededlen > 0) {
				orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
				orcus_release_var(&v);
				return;
			}
			data_size = neededlen;

			int charsread = recv(readfrom, data, (int)data_size, 0);
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
			readsockettype = orcus_net_socket_tcp;
		}

	}
	else if(s->sockettype == orcus_net_socket_udp) {
		u_long neededlen=0;
		ioctlsocket(readfrom, FIONREAD, &neededlen);
		
		data=(char*)malloc(neededlen);
		if (!data && neededlen>0) {
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			orcus_release_var(&v);
			return;
		}
		data_size = neededlen;
			
		int charsread=recvfrom(readfrom, data, (int)data_size, 0, (sockaddr*)&addr, &size_addr);
		if(charsread>=0){
			if (addr.ss_family==AF_INET) {
				sockaddr_in addr_data = *(sockaddr_in*)&addr;
				port = ntohs(addr_data.sin_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin_addr,sizeof(uint32_t));
				readsockettype = s->sockettype;
			}
			else if (addr.ss_family == AF_INET6) {
				sockaddr_in6 addr_data = *(sockaddr_in6*)&addr;
				port = ntohs(addr_data.sin6_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin6_addr, 16);
				readsockettype = s->sockettype;
			}
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
		}
		
	}
	
#else
	int readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = -1; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				poll(&pd, 1, 0);
				if (pd.revents & POLLIN) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != -1) {
			int neededlen = 0;
			ioctl(readfrom, FIONREAD, &neededlen);

			data = (char*)malloc(neededlen);
			if (!data && neededlen > 0) {
				orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
				orcus_release_var(&v);
				return;
			}
			data_size = neededlen;

			int charsread = recv(readfrom, data, data_size, 0);
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
			readsockettype = orcus_net_socket_tcp;
		}

	}
	else if (s->sockettype == orcus_net_socket_udp) {
		int neededlen = 0;
		ioctl(readfrom, FIONREAD, &neededlen);

		data = (char*)malloc(neededlen);
		if (!data && neededlen > 0) {
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			orcus_release_var(&v);
			return;
		}
		data_size = neededlen;

		int charsread = recvfrom(readfrom, data, data_size, 0, (sockaddr*)&addr, &size_addr);
		if (charsread >= 0) {
			if (addr.ss_family == AF_INET) {
				sockaddr_in addr_data = *(sockaddr_in*)&addr;
				port = ntohs(addr_data.sin_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin_addr, sizeof(uint32_t));
				readsockettype = s->sockettype;
			}
			else if (addr.ss_family == AF_INET6) {
				sockaddr_in6 addr_data = *(sockaddr_in6*)&addr;
				port = ntohs(addr_data.sin6_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin6_addr, 16);
				readsockettype = s->sockettype;
			}
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
		}

	}
#endif

	orcus_variable out;
	bool yay = false;
	if (readsockettype == orcus_net_socket_udp) {
		if (data_str && address) {
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
				out.data.p = data_str; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(data_str);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
				out.data.p = address; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(address);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) { out.data.i = port; out.type = ORCUS_TYPE_INT; orcus_pushstack(O, &out); }
			yay = true;
		}
	}else if (readsockettype == orcus_net_socket_tcp) {
		if (data_str) {
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
				out.data.p = data_str; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(data_str);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) { out.data.i = (orcus_int)readfrom; out.type = ORCUS_TYPE_INT; orcus_pushstack(O, &out); }
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
			if (address)free(address->ptr);
			free(address);
			yay = true;
		}
	}

	if (!yay){
		free(data); //FAILIURE
		if(address)free(address->ptr);
		free(address);
		free(data_str);

		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {out.data.i = 0;out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) {out.data.i = 0;out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
	}

	orcus_release_var(&v);


	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 3);
}


//takes: socket, int, optional handle (TCP only). returns: string, ip and port (UDP) or handle (TCP)
void orcus_lib_network_socket_receive_bytes(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 2, 3)) { return; }


	orcus_variable handlevar;
	handlevar.type = ORCUS_TYPE_NIL;
	if (args_in >= 3) {
		orcus_popstack(O, &handlevar);
		if (handlevar.type && handlevar.type != ORCUS_TYPE_INT) {
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &handlevar, ORCUS_TYPE_INT, 3);
			orcus_release_var(&handlevar);
			return;
		}
	}

	orcus_variable bytesvar;
	bytesvar.type = ORCUS_TYPE_NIL;
	orcus_popstack(O, &bytesvar);
	if (bytesvar.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &bytesvar, ORCUS_TYPE_INT, 2);
		orcus_release_var(&bytesvar);
		return;
	}
	


	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;

	char* data = nullptr;
	orcus_int data_size = 0;
	unsigned short port = 0;
	orcus_string* address = nullptr;
	orcus_string* data_str = nullptr;
	int readsockettype = 0;


	sockaddr_storage addr = { 0 };
	int size_addr = sizeof(sockaddr_storage);

#ifdef _WIN32

	SOCKET readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = INVALID_SOCKET; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				WSAPoll(&pd, 1, 0);
				if (pd.revents & POLLIN) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != INVALID_SOCKET) {
			data = (char*)malloc(bytesvar.data.i);
			if (!data && bytesvar.data.i > 0) {
				orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
				orcus_release_var(&v);
				return;
			}
			data_size = bytesvar.data.i;

			int charsread = recv(readfrom, data, (int)data_size, 0);
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
			readsockettype = orcus_net_socket_tcp;
		}

	}
	else if (s->sockettype == orcus_net_socket_udp) {
		data = (char*)malloc(bytesvar.data.i);
		if (!data && bytesvar.data.i > 0) {
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			orcus_release_var(&v);
			return;
		}
		data_size = bytesvar.data.i;

		int charsread = recvfrom(readfrom, data, (int)data_size, 0, (sockaddr*)&addr, &size_addr);
		int err = WSAGetLastError();
		if (err == WSAEMSGSIZE) {
			charsread = (int)data_size;
		}
		if (charsread >= 0) {
			if (addr.ss_family == AF_INET) {
				sockaddr_in addr_data = *(sockaddr_in*)&addr;
				port = ntohs(addr_data.sin_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin_addr, sizeof(uint32_t));
				readsockettype = s->sockettype;
			}
			else if (addr.ss_family == AF_INET6) {
				sockaddr_in6 addr_data = *(sockaddr_in6*)&addr;
				port = ntohs(addr_data.sin6_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin6_addr, 16);
				readsockettype = s->sockettype;
			}
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
		}

	}

#else
	int readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = -1; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				poll(&pd, 1, 0);
				if (pd.revents & POLLIN) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != -1) {
			data = (char*)malloc(bytesvar.data.i);
			if (!data && bytesvar.data.i > 0) {
				orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
				orcus_release_var(&v);
				return;
			}
			data_size = bytesvar.data.i;

			int charsread = recv(readfrom, data, data_size, 0);
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
			readsockettype = orcus_net_socket_tcp;
		}

	}
	else if (s->sockettype == orcus_net_socket_udp) {
		data = (char*)malloc(bytesvar.data.i);
		if (!data && bytesvar.data.i > 0) {
			orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
			orcus_release_var(&v);
			return;
		}
		data_size = bytesvar.data.i;

		int charsread = recvfrom(readfrom, data, data_size, 0, (sockaddr*)&addr, &size_addr);
		if (charsread >= 0) {
			if (addr.ss_family == AF_INET) {
				sockaddr_in addr_data = *(sockaddr_in*)&addr;
				port = ntohs(addr_data.sin_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin_addr, sizeof(uint32_t));
				readsockettype = s->sockettype;
			}
			else if (addr.ss_family == AF_INET6) {
				sockaddr_in6 addr_data = *(sockaddr_in6*)&addr;
				port = ntohs(addr_data.sin6_port);
				address = orcus_cstring_to_mstring((char*)&addr_data.sin6_addr, 16);
				readsockettype = s->sockettype;
			}
			data_str = orcus_cstring_promote_to_mstring(data, charsread);
		}

	}
#endif

	orcus_variable out;
	bool yay = false;
	if (readsockettype == orcus_net_socket_udp) {
		if (data_str && address) {
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
				out.data.p = data_str; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(data_str);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
				out.data.p = address; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(address);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) { out.data.i = port; out.type = ORCUS_TYPE_INT; orcus_pushstack(O, &out); }
			yay = true;
		}
	}
	else if (readsockettype == orcus_net_socket_tcp) {
		if (data_str) {
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
				out.data.p = data_str; out.type = ORCUS_TYPE_STRING; orcus_pushstack(O, &out);
			}
			else {
				orcus_mstring_delete(data_str);
			}
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) { out.data.i = (orcus_int)readfrom; out.type = ORCUS_TYPE_INT; orcus_pushstack(O, &out); }
			if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
			if (address)free(address->ptr);
			free(address);
			yay = true;
		}
	}

	if (!yay) {
		free(data); //FAILIURE
		if (address)free(address->ptr);
		free(address);
		free(data_str);

		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 3)) { out.data.i = 0; out.type = ORCUS_TYPE_NIL; orcus_pushstack(O, &out); }
	}

	orcus_release_var(&v);


	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 3);
}





//takes: socket, ip, port. returns: int
void orcus_lib_network_socket_connect(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 3)) { return; }

	orcus_variable var_prot;
	orcus_popstack(O, &var_prot);
	if (var_prot.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_prot, ORCUS_TYPE_INT, 3);
		orcus_release_var(&var_prot);
		return;
	}

	orcus_variable var_addr;
	orcus_popstack(O, &var_addr);
	if (var_addr.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_addr, ORCUS_TYPE_STRING, 2);
		orcus_release_var(&var_addr);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	orcus_string* adstr = (orcus_string*)var_addr.data.p;
	var_prot.data.i &= 0xFFFF;

	orcus_variable out;
	out.type = ORCUS_TYPE_INT;
	out.data.i = 0;

	sockaddr_storage addr = {0};
	int size_addr = 0;

#ifdef _WIN32
	
	if (adstr->size == orcus_size_ipv4_addr) {
		sockaddr_in data_addr = {};
		size_addr = sizeof(data_addr);
		data_addr.sin_family = AF_INET;
		data_addr.sin_port = htons((unsigned short)var_prot.data.i);
		memcpy(&data_addr.sin_addr, adstr->ptr, orcus_size_ipv4_addr);
		*(sockaddr_in*)&addr = data_addr;
	}else if (adstr->size == orcus_size_ipv6_addr) {
		sockaddr_in6 data_addr = {};
		size_addr = sizeof(data_addr);
		data_addr.sin6_family = AF_INET6;
		data_addr.sin6_port = htons((unsigned short)var_prot.data.i);
		memcpy(&data_addr.sin6_addr, adstr->ptr, orcus_size_ipv6_addr);
		*(sockaddr_in6*)&addr = data_addr;
	}
	else {
		out.data.i = 0;
		goto noattempt;
	}

	if (size_addr && connect(s->sockethandle, (sockaddr*)&addr, size_addr) == -1) {
		int err = WSAGetLastError();
		if (err == WSAEISCONN) { //already connected
			out.data.i = 1;
		}
		else if (err == WSAEWOULDBLOCK || err == WSAEALREADY) { //pending
			out.data.i = -1;
		}
		else { //failed
			out.data.i = 0;
		}
	}
	else if (size_addr) {//success
		out.data.i = 1;
	}
	noattempt:

#else
	if (adstr->size == orcus_size_ipv4_addr) {
		sockaddr_in data_addr = {};
		size_addr = sizeof(data_addr);
		data_addr.sin_family = AF_INET;
		data_addr.sin_port = htons((unsigned short)var_prot.data.i);
		memcpy(&data_addr.sin_addr, adstr->ptr, orcus_size_ipv4_addr);
		*(sockaddr_in*)&addr = data_addr;
	}
	else if (adstr->size == orcus_size_ipv6_addr) {
		sockaddr_in6 data_addr = {};
		size_addr = sizeof(data_addr);
		data_addr.sin6_family = AF_INET6;
		data_addr.sin6_port = htons((unsigned short)var_prot.data.i);
		memcpy(&data_addr.sin6_addr, adstr->ptr, orcus_size_ipv6_addr);
		*(sockaddr_in6*)&addr = data_addr;
	}
	else {
		out.data.i = 0;
		goto noattempt;
	}

	if (size_addr && connect(s->sockethandle, (sockaddr*)&addr, size_addr) == -1) {
		if (errno == EISCONN) { //already connected
			out.data.i = 1;
		}
		else if (errno == EALREADY || errno == EAGAIN || errno == EINPROGRESS) { //pending
			out.data.i = -1;
		}
		else { //failed
			out.data.i = 0;
		}
	}
	else if(size_addr){//success
		out.data.i = 1;
	}
	noattempt:

#endif

	if (args_out) {
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);
	orcus_release_var(&var_prot);
	orcus_release_var(&var_addr);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_socket_listen(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;

	orcus_variable out;
	out.type = ORCUS_TYPE_BOOL;
	out.data.i = 0;

	if (s->sockettype == orcus_net_socket_tcp) {
#ifdef _WIN32

		int result = listen(s->sockethandle, orcus_max_pending_connections);
		if (result == SOCKET_ERROR) {
			int errcode = WSAGetLastError();
			if (errcode == WSAEISCONN) { //already listening, so success
				out.data.i = 1;
			}
			else {//error
				out.data.i = 0;
			}
		}
		else { //success
			out.data.i = 1;
		}
#else
		int result = listen(s->sockethandle, orcus_max_pending_connections);
		if (result == -1) { //error
			out.data.i = 0;
		}
		else { //success
			out.data.i = 1;
		}
#endif
	}

	if (args_out) {
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_socket_get_handle_address(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 2)) { return; }

	orcus_variable var_handle;
	orcus_popstack(O, &var_handle);
	if (var_handle.type != ORCUS_TYPE_INT) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &var_handle, ORCUS_TYPE_INT, 2);
		orcus_release_var(&var_handle);
		return;
	}

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	if (!args_out) {
		orcus_release_var(&v);
		return;
	}

	orcus_variable out;

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	orcus_string* addr_str=nullptr;
	unsigned short port = 0;

	auto n = s->num_connected_sockets;
	while (n--) {
		if (s->connected_sockets[n] == var_handle.data.i) {
#ifdef _WIN32
			sockaddr_storage addr = {};
			int size_addr=sizeof(sockaddr_storage);
			getsockname(s->connected_sockets[n], (sockaddr*)&addr, &size_addr);
			if (size_addr == sizeof(sockaddr_in)) { //ipv4
				sockaddr_in* addr_dat = (sockaddr_in*)&addr;
				addr_str = orcus_cstring_to_mstring((char*)&addr_dat->sin_addr, orcus_size_ipv4_addr);
				if (!addr_str) {
					orcus_release_var(&v);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				port = ntohs(addr_dat->sin_port);
			}else if (size_addr == sizeof(sockaddr_in6)) { //ipv6
				sockaddr_in6* addr_dat = (sockaddr_in6*)&addr;
				addr_str = orcus_cstring_to_mstring((char*)&addr_dat->sin6_addr, orcus_size_ipv6_addr);
				if (!addr_str) {
					orcus_release_var(&v);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				port = ntohs(addr_dat->sin6_port);
			}
#else
			sockaddr_storage addr = {};
			int size_addr = sizeof(sockaddr_storage);
			getsockname(s->connected_sockets[n], (sockaddr*)&addr, &size_addr);
			if (size_addr == sizeof(sockaddr_in)) { //ipv4
				sockaddr_in* addr_dat = (sockaddr_in*)&addr;
				addr_str = orcus_cstring_to_mstring((char*)&addr_dat->sin_addr, orcus_size_ipv4_addr);
				if (!addr_str) {
					orcus_release_var(&v);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				port = ntohs(addr_dat->sin_port);
			}
			else if (size_addr == sizeof(sockaddr_in6)) { //ipv6
				sockaddr_in6* addr_dat = (sockaddr_in6*)&addr;
				addr_str = orcus_cstring_to_mstring((char*)&addr_dat->sin6_addr, orcus_size_ipv6_addr);
				if (!addr_str) {
					orcus_release_var(&v);
					orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
					return;
				}
				port = ntohs(addr_dat->sin6_port);
			}
#endif
		}
	}

	if (addr_str) {
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 1)) {
			out.type = ORCUS_TYPE_STRING;
			out.data.p = addr_str;
			orcus_pushstack(O, &out);
		}
		if (ORCUS_CFUNCTION_SHOULD_EMIT_OUTPUT_ARG(args_out, 2)) {
			out.type = ORCUS_TYPE_INT;
			out.data.i=port;
			orcus_pushstack(O, &out);
		}
		ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 2);
	}
	else {
		ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 0);
	}

}



void orcus_lib_network_socket_get_open(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	if (args_out) {
		orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
		orcus_variable out;
		out.type = ORCUS_TYPE_BOOL;
		out.data.i = s->open;
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}

void orcus_lib_network_socket_get_protocol(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	if (args_out) {
		orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
		orcus_variable out;
		out.type = ORCUS_TYPE_INT;
		out.data.i = s->protocoltype;
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


void orcus_lib_network_socket_get_type(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	if (args_out) {
		orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
		orcus_variable out;
		out.type = ORCUS_TYPE_INT;
		out.data.i = s->sockettype;
		orcus_pushstack(O, &out);
	}

	orcus_release_var(&v);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}


//takes: socket, handle (optional, with TCP). returns: int
void orcus_lib_network_socket_buffered(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1, 2)) { return; }


	orcus_variable handlevar;
	handlevar.type = ORCUS_TYPE_NIL;
	if (args_in >= 2) {
		orcus_popstack(O, &handlevar);
		if (handlevar.type && handlevar.type != ORCUS_TYPE_INT) {
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &handlevar, ORCUS_TYPE_INT, 2);
			orcus_release_var(&handlevar);
			return;
		}
	}


	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET) {
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		orcus_release_var(&v);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;


	orcus_int data_size = 0;
#ifdef _WIN32

	SOCKET readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = INVALID_SOCKET; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				WSAPoll(&pd, 1, 0);
				if (pd.revents & POLLIN) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != INVALID_SOCKET) {
			u_long neededlen = 0;
			ioctlsocket(readfrom, FIONREAD, &neededlen);
			data_size = neededlen;
		}
	}
	else if (s->sockettype == orcus_net_socket_udp) {
		u_long neededlen = 0;
		ioctlsocket(readfrom, FIONREAD, &neededlen);
		data_size = neededlen;
	}

#else
	int readfrom = s->sockethandle;
	if (s->sockettype == orcus_net_socket_tcp) {
		readfrom = -1; //so we don't read from a place we shouldn't
		if (handlevar.type) { //search for specific connection
			auto n = s->num_connected_sockets;
			while (n--) {
				if ((orcus_int)s->connected_sockets[n] == handlevar.data.i) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}
		else { //search for first avalible connection with data in it
			auto n = s->num_connected_sockets;
			pollfd pd;
			pd.events = POLLIN;
			while (n--) {
				pd.fd = s->connected_sockets[n];
				poll(&pd, 1, 0);
				if (pd.revents & POLLIN) {
					readfrom = s->connected_sockets[n];
					break;
				}
			}
		}

		if (readfrom != -1) {
			int neededlen = 0;
			ioctl(readfrom, FIONREAD, &neededlen);
			data_size = neededlen;
		}

	}
	else if (s->sockettype == orcus_net_socket_udp) {
		int neededlen = 0;
		ioctl(readfrom, FIONREAD, &neededlen);
		data_size = neededlen;
	}
#endif

	orcus_release_var(&v);

	if (args_out) {
		orcus_variable out;
		out.type = ORCUS_TYPE_INT;
		out.data.i = data_size;
		orcus_pushstack(O, &out);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 1);
}