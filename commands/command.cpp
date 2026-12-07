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

void Command::reply(Server &server, Client &client, const std::string &code, const std::string &text, const std::string &arg = "")
{
	std::string message = ":" + server.GetHostname() + " " + code + " " + client.getNickname() + " :";
	if (!arg.empty())
		message += " " + arg;
	message += " :" + text + "\r\n";
	client.addOutput(message);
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
			reply(server, client, "464", "password incorrect");
	}
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
	if (client.getIsRegistered())
	{
		client.setIsWelcome();
		reply(server, client, "001", "Welcome to the IRC server");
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
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
	if (client.getIsRegistered())
	{
		client.setIsWelcome();
		reply(server, client, "001", "Welcome to the IRC server");
	}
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
	if (client.getIsRegistered())
	{
		client.setIsWelcome();
		reply(server, client, "001", "Welcome to the IRC server");
	}
}

void Join::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	const std::string &channelName = params[0];
	if (channelName.empty() || (channelName[0] != '#' && channelName[0] != '&'))
		return ;
	Channel *channel = server.get_channel(channelName);
	if (channel && channel->requiresKey()) {
		if (params.size() < 2 || !channel->hasValidKey(params[1])) {
			client.addOutput(":" + server.GetHostname() + " 475 "
				+ client.getNickname() + " " + channelName
				+ " :Cannot join channel (+k)\r\n");
			return;
		}
	}
	if (channel && channel->hasClient(client))
		return ;
	if (!channel) {

		channel = server.create_channel(channelName, client);
		std::cout << "create channel" << std::endl;
	}
	else {
		channel->addClient(client, false);
		std::cout << "joined channel" << std::endl;
	}
	std::string msg = ":" + client.getFullname() + " JOIN " + channelName + "\r\n";
	channel->broadcast(msg);
}

void Privmsg::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	const std::string &target = params[0];
	const std::string &text = params[1];
	if (text.empty()) {
		client.addOutput(":" + server.GetHostname() + " 412 " + client.getNickname() + " :No text to send\r\n");
		return;
	}
	if (!target.empty() && (target[0] == '#' || target[0] == '&')) {
		Channel *channel = server.get_channel(target);
		if (!channel) {
			client.addOutput(":" + server.GetHostname() + " 401 " + client.getNickname() + " " + target
				+ " :No such nick/channel\r\n");
			return;
		}
		if (!channel->hasClient(client)) {
			client.addOutput(":" + server.GetHostname() + " 404 " + client.getNickname() + " " + target
				+ " :Cannot send to channel\r\n");
			return;
		}
		channel->sendData(client, "PRIVMSG", text);
		return;
	}
	Client *recipient = server.get_client(target);
	if (!recipient) {
		client.addOutput(":" + server.GetHostname() + " 401 " + client.getNickname() + " " + target
			+ " :No such nick/channel\r\n");
		return;
	}
	recipient->addOutput(":" + client.getFullname() + " PRIVMSG " + target + " :" + text + "\r\n");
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