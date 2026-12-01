#include "command.hpp"

Command::Command(){

}

Command::~Command(){

}

void Pass::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	if (!client.getIsRegistered() && !client.getPasswordSet())
	{
		if (params[0] == server.getPassword())
		{
			client.setPassword();
			std::cout << "Pass" <<std::endl;
		}
		else
			std::cout << "PASS failed" << std::endl;
	}
}

void Nick::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	(void)server;
	if(!client.getIsRegistered() && !client.getSetNick())
	{
		client.cmd_nick(params[0]);
		std::cout << "NICK = " << client.getNickname() << std::endl;
	}
	else
		std::cout << "Nickname already set" << std::endl;
}

void User::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	(void)server;
	if(!client.getIsRegistered() && !client.getIsWelcome())
	{
		client.cmd_user(params[0], params[1], params[3]);
		std::cout << "USER = " << client.getUsername() << std::endl;
	}
	else
		std::cout << "User already set" << std::endl;
}