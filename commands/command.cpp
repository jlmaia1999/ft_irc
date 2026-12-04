#include "command.hpp"

Command::Command(std::string name, bool regRequired, size_t minParams) 
: _name(name), _reg_required(regRequired), _min_params(minParams){

}

Command::~Command(){

}

void Command::run(Server &server, Client &client, const std::vector<std::string>& params){
    if (_reg_required && !client.getIsRegistered())
        return ;//reply(server, client, "451", _name, "You have not registered");
    if (params.size() < _min_params)
        return ;//reply(server, client, "461", _name, "Not enough parameters");
    execute(server, client, params);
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
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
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
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
}

void User::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	(void)server;
	if(!client.getIsRegistered() && !client.getIsWelcome())
	{
		client.cmd_user(params[0], params[1], params[2]);
		std::cout << "USER = " << client.getUsername() << std::endl;
	}
	else
		std::cout << "User already set" << std::endl;
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
}

void Topic::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *CurrChannel = server.get_channel(params[0]);
	if (!CurrChannel->hasClient(client))
	{
		std::cout << client.getNickname() << " is not in the channel!" << std::endl;
	}
	if (params.size() == 1)
		std::cout << CurrChannel->getTopic() << std::endl;
}