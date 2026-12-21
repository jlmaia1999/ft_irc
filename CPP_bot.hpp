#pragma once

#include "parsing/parsing.hpp"
#include "server/server.hpp"
#include "client/client.hpp"
#include "channel/channel.hpp"
#include "commands/command.hpp"
#include <cstdio>

class Server;
class Client;
class Command;
class Channel;

class Bot
{
	private:
		int _fd;
		std::string _hostname;
		int _port;
		std::string _pass;
		bool _hasOp;
	public:
		Bot(std::string hostname, int port, std::string pass);
		~Bot();
		bool connectToServer();
		bool sendLine(std::string msg);
		void registerToServer();
		void playback();
};