#pragma once

#include <iostream>
#include <vector>
#include <algorithm>
#include <cctype>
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
#include <climits>
#include "../server/server.hpp"
#include "../client/client.hpp"
#include "../parsing/parsing.hpp"

class Client;
class Server;
class Channel;

class Command
{
	public:
		Command(std::string name, bool regRequired, size_t minParams);
		virtual ~Command();
		void run(Server &server, Client &client, const std::vector<std::string>& params);
		
	protected:
		std::string _name;
		virtual void execute(Server &server, Client &client, const std::vector<std::string>& params) = 0;
		void reply(Server &server, Client &client, const std::string &code, const std::string &text, const std::string &arg = "");
		std::string makeMsg(const Client &from, const std::string &params = "", const std::string &trailing = "", bool hasTrailing = false);
		void welcome_helper(Server &server, Client &client);
	private:
		bool   _reg_required;
		size_t _min_params;
};

class Join : public Command
{
	public:
		Join() : Command("JOIN", true, 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string> &params);
};

class Privmsg : public Command
{	
	public:
		Privmsg() : Command("PRIVMSG", true , 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Part : public Command
{
	public:
		Part() : Command("PART", true , 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string> &params);
};

class Quit : public Command
{
	public:
		Quit() : Command("QUIT", false , 0) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string> &params);
};

class Pass : public Command
{
	public:
		Pass() : Command("PASS", false, 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Nick : public Command
{	
	public:
		Nick() : Command("NICK", false , 0) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class User : public Command
{
	public:
		User() : Command("USER", false , 3) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Topic : public Command
{
	public:
		Topic() : Command("TOPIC", true, 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Kick : public Command
{
	public:
		Kick() : Command("KICK", true, 2) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Invite : public Command
{
	public:
		Invite() : Command("INVITE", true, 2) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
};

class Ping : public Command
{
	public:
		Ping() : Command("PING", false, 1) {}
	protected:
		void execute(Server &server, Client &client,
		const std::vector<std::string>& params);
};

class Who : public Command
{
public:
	Who() : Command("WHO", true, 0) {}
protected:
	void execute(Server &server, Client &client,
	const std::vector<std::string>& params);
};

class Mode : public Command
{
	public:
		Mode() : Command("MODE", true, 1) {}
	protected:
		void execute(Server &server, Client &client, const std::vector<std::string>& params);
	private:
		bool needsArg(char flag, bool add);
		bool setChanMode(Channel *chan, char mode, bool set);
		bool setChanKey(Channel *chan, Client &client, Server &server, bool set, std::string key = "");
		bool setChanLimit(Channel *chan, std::string lim, bool set);
		bool setChanOperator(Channel *chan, Client &client, Server &server, bool set, std::string target_nick);
		struct ModeChange 
		{
			bool set;
			char flag;
			std::string arg;
			ModeChange(bool set, char flag) : set(set), flag(flag), arg("") {};
		};
};
