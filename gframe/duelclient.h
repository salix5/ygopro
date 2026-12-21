#ifndef DUELCLIENT_H
#define DUELCLIENT_H

#include <string>
#include <vector>
#include "network.h"

#define CONNECT_STATE_NONE			0x0
#define CONNECT_STATE_CONNECTING	0x1
#define CONNECT_STATE_CONNECTED		0x2
#define CONNECT_STATE_JOINED		0x4

#define CLIENT_CLOSE_REASON_NONE	0
#define CLIENT_CLOSE_REASON_STOP	1
#define CLIENT_CLOSE_REASON_EXIT	2

namespace ygo {

struct Deck;

class DuelClient {
public:
	static unsigned char selftype;
	static std::vector<HostPacket> hosts;
	static bool StartClient(unsigned int ip, unsigned short port, bool create_game = true, std::vector<std::wstring> bot_args = {});
	static void ConnectTimeout(EventSocket fd, short events, void* arg);
	static void StopClient(unsigned reason = CLIENT_CLOSE_REASON_STOP);
	static void ClientRead(bufferevent* bev, void* ctx);
	static void ClientEvent(bufferevent* bev, short events, void* ctx);
	static void ClientThread();
	static void HandleSTOCPacketLan(unsigned char* data, size_t len);
	static bool ClientAnalyze(unsigned char* msg, size_t len);
	static void SwapField();
	static void SetResponseI(int32_t respI);
	static void SetResponseB(void* respB, size_t len);
	static void SendResponse();
	static void SendUpdateDeck(const Deck& deck);
	static void SendPacketToServer(unsigned char proto);
	template<typename ST>
	static void SendPacketToServer(unsigned char proto, const ST& st) {
		static_assert(sizeof(ST) <= MAX_DATA_SIZE, "Packet size is too large.");
		SendBufferToServer(proto, &st, sizeof(ST));
	}
	static void SendBufferToServer(unsigned char proto, const void* buffer, size_t len);

	static void BeginRefreshHost();
	static int RefreshThread(event_base* broadev);
	static void BroadcastReply(EventSocket fd, short events, void* arg);

	static unsigned int ResolveHostName(const char* hostname, const char* port);
};

}

#endif //DUELCLIENT_H
