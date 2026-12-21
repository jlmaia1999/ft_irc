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
#include <sstream>
#include <map>

#include "../client/client.hpp"
#include "../server/server.hpp"
#include "../commands/command.hpp"
#define MAX_KEY_SIZE 23

class Client;
class Server;

class Channel
{
	private:
		std::string _name;
		std::string _hostname;
		std::string _topic;
		std::string _key;
		std::map<Client *, bool> _clients;
		std::vector<Client *> _invited_clients;
		std::map<char, bool> _modes;
		int _limit;
	public:
		Channel(Server *server, Client &client, std::string name);
		void addClient(Client &client, bool isOp);
		void remClient(Client &op_client, Client &client, std::string why);
		void addInvClient(Client &client);
		void remInvClient(Client &client);
		Client *getClient(const std::string &name);
		void sendData(Client &client, std::string cmd, std::string msg);
		const std::string &getTopic() const;
		void setTopic(std::string topic);
		bool hasClient(Client &client) const;
		bool isOperator(Client &client) const;
		bool isInvited(Client &client) const;
		bool isEmpty() const;
		void broadcast(const std::string &message);
		bool requiresKey() const;
		bool hasValidKey(const std::string &key) const;
		bool isFull() const;
		std::string::size_type getClientCount() const;
		std::string getName() const;
		bool getMode(char mode) const;
		std::string getNames() const;
		std::string getKey() const;
		int getLimit() const;
		void setMode(char mode, bool set);
		void setKey(std::string key);
		void setLimit(int limit);
		void setOperator(bool set, Client &client);
		std::vector<Client *> getClients() const;
};