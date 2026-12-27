
localhost_ipv6="\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\1"

//UDP socket testing

udp_socket1,udp_port1=netsock.create_udp()

if !!udp_socket1 then
	print("failed to create UDP socket 1")
	return 1
end

udp_socket2,udp_port2=netsock.create_udp()

if !!udp_socket2 then
	print("failed to create UDP socket 2")
	return 1
end

//test send_address and receive (UDP)
n=netsock.send_address(udp_socket2,localhost_ipv6,udp_port1,"TESTING")
if n!=7 then
	print("failed to send data. expected 7 bytes sent, sent "..n)
	return 1
end

m,ip,p=netsock.receive(udp_socket1)

if !!m then
	print("message was not received by first socket")
	return 1
end
if m!="TESTING" then
	print("message does not match sent data")
	return 1
end
if p!=udp_port2 then
	print("message originated from wrong port")
	return 1
end

//test receive_bytes (UDP)
n=netsock.send_address(udp_socket2,localhost_ipv6,udp_port1,"TEST")
if n!=4 then
	print("failed to send second data. expected 4 bytes sent, sent "..n)
	return 1
end

m,ip,p=netsock.receive_bytes(udp_socket1,2)

if !!m then
	print("second message was not received by first socket")
	return 1
end
if m!="TE" then
	print("second message does not match sent data")
	return 1
end
if p!=udp_port2 then
	print("second message originated from wrong port")
	return 1
end
//since UDP, the datagram should have been removed.
m=netsock.receive_bytes(udp_socket1,2)

if m then
	print("second receive_bytes call should return nil. returned "..m)
	return 1
end

netsock.close(udp_socket1)
netsock.close(udp_socket2)

//TCP socket testing

print("UDP socket test completed successfully")


tcp_socket_sv,tcp_port_sv=netsock.create_tcp()

if !!tcp_socket_sv then
	print("failed to create TCP server socket")
	return 1
end

tcp_socket_cl,tcp_port_cl=netsock.create_tcp()

if !!tcp_socket_cl then
	print("failed to create TCP client socket")
	return 1
end

if !!netsock.listen(tcp_socket_sv) then
	print("failed to mark server socket as listening")
	return 1
end

local n=-1
while n==-1 do
	n=netsock.connect(tcp_socket_cl,localhost_ipv6,tcp_port_sv)
end
if n==0 then
	print("client TCP socket failed to connect to server socket")
	return 1
end

local st=os.clock()+1.0 //give 1 second to connect the client
n=0
while n==0 do
	n=netsock.acceptcons(tcp_socket_sv)
	if st<os.clock() then
		print("server failed to accept a client connection in 1 second.")
		return 1
	end
end


if !!n then
	print("server did not accept any connections")
	return 1
end

//test send_connected, buffered, and receive (TCP)
n=netsock.send_connected(tcp_socket_cl,"HELLO")
if n!=5 then
	print("client did not send the correct number of bytes")
	return 1
end

local st=os.clock()+1.0 //give 1 second to receive the msg
while (netsock.buffered(tcp_socket_sv)<1) do
	if st<os.clock() then
		print("server failed to receive message after 1 second.")
		return 1
	end
end

msg=netsock.receive(tcp_socket_sv)
if msg!="HELLO" then
	print("server received invalid message")
	return 1
end

//test receive_bytes (TCP)
n=netsock.send_connected(tcp_socket_cl,"HELLO")
if n!=5 then
	print("client did not send the correct number of bytes")
	return 1
end

local st=os.clock()+1.0 //give 1 second to receive the msg
while (netsock.buffered(tcp_socket_sv)<1) do
	if st<os.clock() then
		print("server failed to receive message after 1 second.")
		return 1
	end
end

msg=netsock.receive_bytes(tcp_socket_sv,2)
if msg!="HE" then
	print("server received invalid second message, first read")
	return 1
end

msg=netsock.receive_bytes(tcp_socket_sv,3)
if msg!="LLO" then
	print("server received invalid second message, second read")
	return 1
end

netsock.close(tcp_socket_sv)
netsock.close(tcp_socket_cl)

print("TCP socket test completed successfully")