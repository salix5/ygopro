#ifndef NETSERVER_H
#define NETSERVER_H

#include "network.h"

namespace ygo {

class NetServer {
public:
	static bool StartServer(unsigned short port, unsigned int ip = 0, unsigned short* out_actual_port = nullptr, bool enable_broadcast = true);
	static bool StartBroadcast();
	static void StopServer();
	static void StopBroadcast();
	static void StopListen();
	static void StartDuelTimer();
	static void StopDuelTimer();
	static void BroadcastEvent(EventSocket fd, short events, void* arg);
	static void ServerAccept(evconnlistener* listener, EventSocket fd, sockaddr* address, int socklen, void* ctx);
	static void ServerAcceptError(evconnlistener *listener, void* ctx);
	static void ServerEchoRead(bufferevent* bev, void* ctx);
	static void ServerEchoEvent(bufferevent* bev, short events, void* ctx);
	static void ServerThread();
	static void DisconnectPlayer(DuelPlayer* dp);
	static void HandleCTOSPacket(DuelPlayer* dp, unsigned char* data, size_t len);
	static size_t CreateChatPacket(unsigned char* src, int src_size, unsigned char* dst, uint16_t dst_player_type);
	static bool ShouldHideFacedownCode(uint8_t position);
	// TODO: remove this function in the next protocol version, let the client handle the POS_REVEAL flag instead.
	static uint8_t StripRevealFlag(unsigned char* qbuf, size_t offset);
	static void SendPacketToPlayer(DuelPlayer* dp, unsigned char proto);
	template<typename ST>
	static void SendPacketToPlayer(DuelPlayer* dp, unsigned char proto, const ST& st) {
		static_assert(sizeof(ST) <= MAX_DATA_SIZE, "Packet size is too large.");
		SendBufferToPlayer(dp, proto, &st, sizeof(ST));
	}
	static void SendBufferToPlayer(DuelPlayer* dp, unsigned char proto, const void* buffer, size_t len);
	static void ReSendToPlayer(DuelPlayer* dp);
};

}

#endif //NETSERVER_H
