#pragma once

#include <iostream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/socket.h> 
#include <sys/types.h> 
#include <netinet/in.h> 
#include <fcntl.h> 
#include <unistd.h> 
#include <arpa/inet.h> 
#include <poll.h> 
#include <csignal> 
#include <cerrno>
#include <sstream>
#include <map>
#include "../commands/command.hpp"
#include "../parsing/parsing.hpp"

class Client;
class Command;
class Channel;

class Server
{
	private:
		bool _running;
		int	_SocketFd;
		int	_Port;
		std::string _Password;
		std::string _hostname;
		std::vector<struct pollfd> _fds;
		std::map<int, Client*> _clients;
		std::vector<int> _Quiting;
		std::map<std::string, Channel *> _channels;
		std::map<std::string, Command *> _commands;
		std::string _date;

		static bool Signal;

	public:
		Server(int port, std::string password);
		~Server();

		void ServerInit();
		void ServerSocket();
		void AcceptNewClient();
		void ReceiveNewData(int fd);
		void RemoveData(int i);
		void SendData(int i);
		// void RemoveChannel(Channel &channel);
		// void RemoveClientChannels(Client &client);
		// void shutdown();
		std::string GetHostname();
		Channel *create_channel(const std::string &name, Client &client);
		std::vector<Client *> getClients();

		static void SignalHandler(int signum);
		void CloseFds();
		void ClearClients(int fd);

		Client *get_client(int client_fd);
		Client *get_client(std::string nickname);
		Channel *get_channel(std::string name);
		std::string getPassword();

		int run_cmd(IRCMessage line, Client* client);
		void reply(Client &client, const std::string &code, const std::string &text, const std::string &arg = "");
		std::string getDate() const;
		void quitClient(Client &client, const std::string &reason);
};

