
#ifdef _WIN32
#pragma comment(lib,"Ws2_32.lib")
#include<winsock2.h>
#include<WS2tcpip.h>
#include<ws2def.h>
#include<Windows.h>
#else
#include<sys/types.h>
#include<sys/socket.h>
#include<sys/netdb.h>
#include<fcntl.h>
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
			orcus_release_var(&v);
			orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_INT, 1);
			return;
		}
		if(v.type)port = (unsigned short)(v.data.i&0xFFFF);
	}
	

	orcus_socketwrapper* swrap =(orcus_socketwrapper*)malloc(sizeof(orcus_socketwrapper));
	if (!swrap) {
		orcus_raise_error(O, ORCUS_ERROR_ALLOCATION);
		return;
	}
	memset(swrap, 0, sizeof(swrap));
	swrap->sockettype = orcus_net_socket_udp;

#ifdef _WIN32
	char zero = 0;
	u_long one = 1;
	SOCKET s;
	size_t size_addr = 0;
	void* addrptr=nullptr;

	if (ipv4) {
		s = socket(AF_INET, SOCK_DGRAM, 0);
		ioctlsocket(s, FIONBIO, &one);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr = in4addr_any;
		size_addr = sizeof(sockaddr_in);
		addrptr = &addr; //this SHOULD be alive in the stack until it is used immediately later, right?
	}
	else {
		s = socket(AF_INET6, SOCK_DGRAM, 0);
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, &zero, sizeof(zero));
		ioctlsocket(s, FIONBIO, &one);
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		addrptr = &addr; //this SHOULD be alive in the stack until it is used immediately later, right?
	}

	if (bind(s, (sockaddr*)addrptr, size_addr) == 0) {
		int len = size_addr;
		getsockname(s, (sockaddr*)addrptr, &len);
		if (ipv4) {
			port = ntohs( ((sockaddr_in*)addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		
		
		listen(s, udp_backlog_num);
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
	char zero = 0;
	int s;
	size_t size_addr = 0;
	void* addrptr = nullptr;

	if (ipv4) {
		s = socket(AF_INET, SOCK_DGRAM, 0);
		int flags = fnctl(s, F_GETFL, 0);
		fcntl(s,F_SETFL,flags | O_NONBLOCK);
		sockaddr_in addr = { 0 };
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr = in4addr_any;
		size_addr = sizeof(sockaddr_in);
		addrptr = &addr; //this SHOULD be alive in the stack until it is used immediately later, right?
	}
	else {
		s = socket(AF_INET6, SOCK_DGRAM, 0);
		int flags = fnctl(s, F_GETFL, 0);
		fcntl(s, F_SETFL, flags | O_NONBLOCK);
		setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, &zero, sizeof(zero));
		sockaddr_in6 addr = { 0 };
		addr.sin6_family = AF_INET6;
		addr.sin6_port = htons(port);
		addr.sin6_addr = in6addr_any;
		size_addr = sizeof(sockaddr_in6);
		addrptr = &addr; //this SHOULD be alive in the stack until it is used immediately later, right?
	}

	if (bind(s, (sockaddr*)addrptr, size_addr) == 0) {
		int len = size_addr;
		getsockname(s, (sockaddr*)addrptr, &len);
		if (ipv4) {
			port = ntohs(((sockaddr_in*)addrptr)->sin_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}
		else {
			port = ntohs(((sockaddr_in6*)addrptr)->sin6_port); //retrieve port it was assigned to, to catch port 0 (auto)
		}


		listen(s, udp_backlog_num);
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
	if (v.type != ORCUS_TYPE_SOCKET && v.type) {
		orcus_release_var(&v);
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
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
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 0);
}

//takes: socket
void orcus_lib_network_socket_accept(orcus_state* O, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(O, args_in, 1)) { return; }

	orcus_variable v;
	orcus_popstack(O, &v);
	if (v.type != ORCUS_TYPE_SOCKET && v.type) {
		orcus_release_var(&v);
		orcus_raise_error_firstargpointeronly(O, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &v, ORCUS_TYPE_SOCKET, 1);
		return;
	}

	orcus_socketwrapper* s = (orcus_socketwrapper*)v.data.p;
	if (s->open) {
#ifdef _WIN32
		read_additional_connection:
		SOCKET news=accept(s->sockethandle, NULL, NULL);
		if (news != INVALID_SOCKET) {

			goto read_additional_connection;
		}
#else
		
#endif

	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(O, args_out, 0);
}