#include "command.hpp"

Command::Command(std::string name, bool regRequired, size_t minParams) 
: _name(name), _reg_required(regRequired), _min_params(minParams){

}

Command::~Command(){

}

void Command::run(Server &server, Client &client, const std::vector<std::string>& params){
	if (_reg_required && !client.getIsRegistered()) {
		reply(server, client, "451", "You have not registered", _name);
		return ;
	}
	if (params.size() < _min_params) {
		reply(server, client, "461", "Not enough parameters", _name);
		return ;
	}
	execute(server, client, params);
}

void Command::reply(Server &server, Client &client, const std::string &code, const std::string &text, const std::string &arg)
{
	server.reply(client, code, text, arg);
}

std::string Command::makeMsg(const Client &from, const std::string &params, const std::string &trailing, bool hasTrailing)
{
	std::string s = ":" + from.getFullname() + " " + _name;
	if (!params.empty())
		s += " " + params;
	if (hasTrailing)
		s += " :" + trailing;
	return s + "\r\n";
}

void Command::welcome_helper(Server &server, Client &client)
{
	const std::string hostname = server.GetHostname();
	reply(server, client, "001", "Welcome to " + hostname);
	reply(server, client, "002", "Your host is " + hostname + ", running version ft_irc");
	reply(server, client, "003", "This server was created " + server.getDate());
	client.addOutput(":" + hostname + " 004 " + client.getNickname() + " " + hostname + " ft_irc * itkol\r\n");
}

void Pass::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	if (client.getIsRegistered())
		return(reply(server, client, "462", "Client already registered"));
	if (!client.getIsRegistered() && !client.getPasswordSet())
	{
		if (params[0] == server.getPassword())
			client.setPassword();
		else
			reply(server, client, "464", "password incorrect");
	}
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
	if (client.getIsRegistered())
	{
		client.setIsWelcome();
		welcome_helper(server, client);
	}
}

void Nick::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	if (client.getIsRegistered())
		return(reply(server, client, "462", "Client already registered"));
	if (params.empty())
		return(reply(server, client, "431", "No nickname given"));
	const std::string &nickname = params[0];
	if (nickname.empty())
		return(reply(server, client, "431", "No nickname given"));
	bool valid = !nickname.empty() &&
		(std::isalpha(static_cast<unsigned char>(nickname[0])) ||
		 std::strchr("[]\\`_^{}|", nickname[0]) != NULL);
	for (size_t i = 1; valid && i < nickname.size(); ++i)
		valid = std::isalnum(static_cast<unsigned char>(nickname[i])) ||
			std::strchr("-[]\\`_^{}|", nickname[i]) != NULL;
	if (!valid)
		return(reply(server, client, "432", "Erroneous nickname", nickname));
	if (server.get_client(nickname) != NULL)
		return(reply(server, client, "433", "Nickname is already in use", nickname));
	if(!client.getIsRegistered())
	{
		client.cmd_nick(nickname);
	}
	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
	if (client.getIsRegistered())
	{
		client.setIsWelcome();
		welcome_helper(server, client);
	}
}

void User::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	(void)server;
	if (client.getIsRegistered())
		return(reply(server, client, "462", "Client already registered"));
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
		welcome_helper(server, client);
	}
}

void Join::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	const std::string &channelName = params[0];
	if (channelName.empty() || (channelName[0] != '#' && channelName[0] != '&')) {
		reply(server, client, "403", "No such channel", channelName);
		return ;
	}
	Channel *channel = server.get_channel(channelName);
	if (channel && channel->isFull()) {
		reply(server, client, "471", "Cannot join channel (+l)", channelName);
		return;
	}
	if (channel && channel->requiresKey()) {
		if (params.size() < 2 || !channel->hasValidKey(params[1])) {
			reply(server, client, "475", "Cannot join channel (+k)", channelName);
			return;
		}
	}

	bool isInv = channel && channel->isInvited(client);
	if (channel && channel->getMode('i') && !isInv)
		return(reply(server, client, "473", "Cannot join channel (+i)", channelName));
	if (channel && channel->hasClient(client))
		return ;
	if (!channel) {
		channel = server.create_channel(channelName, client);
		std::cout << "create channel" << std::endl;
	}
	else {
		if (isInv)
			channel->remInvClient(client);
		channel->addClient(client, false);
		std::cout << "joined channel" << std::endl;
	}
	std::string names = channel->getNames();
	std::string msg = ":" + client.getFullname() + " JOIN " + channelName + "\r\n";
	channel->broadcast(msg);
	reply(server, client, "353", names, "= " + channelName);
	reply(server, client, "366", "End of /NAMES list", channelName);
}

void Privmsg::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	const std::string &target = params[0];
	if (params.size() < 2) {
		reply(server, client, "412", "No text to send");
		return;
	}
	const std::string &text = params[1];
	if (text.empty()) {
		reply(server, client, "412", "No text to send");
		return;
	}
	if (!target.empty() && (target[0] == '#' || target[0] == '&')) {
		Channel *channel = server.get_channel(target);
		if (!channel) {
			reply(server, client, "401", "No such nick/channel", target);
			return;
		}
		if (!channel->hasClient(client)) {
			reply(server, client, "404", "Cannot send to channel", target);
			return;
		}
		channel->sendData(client, "PRIVMSG", text);
		return;
	}
	Client *recipient = server.get_client(target);
	if (!recipient) {
		reply(server, client, "401", "No such nick/channel", target);
		return;
	}
	recipient->addOutput(":" + client.getFullname() + " PRIVMSG " + target + " :" + text + "\r\n");
}

void Part::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	const std::string &channelName = params[0];
	Channel *channel = server.get_channel(channelName);
	if (!channel) {
		reply(server, client, "403", "No such channel", channelName);
		return ;
	}
	if (!channel->hasClient(client)) {
		reply(server, client, "442", "You're not on that channel", channelName);
		return;
	}
	std::string message = ":" + client.getFullname() + " PART " + channelName;
	if (params.size() > 1)
		message += " :" + params[1];
	message += "\r\n";
	channel->broadcast(message);
	channel->remClient(client, client, params.size() > 1 ? params[1] : "");
}

void Quit::execute(Server &server, Client &client, const std::vector<std::string> &params) {
	std::string reason = "Client Quit";
	if (!params.empty() && ! params[0].empty())
		reason = params[0];
	server.quitClient(client, reason);
}

void Topic::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *chan = server.get_channel(params[0]);
	if (chan == NULL)
	{
		reply(server, client, "403", "No such channel", params[0]);
		return; 
	}
	if (params.size() == 1)
	{
		std::string topic = chan->getTopic();
		if (topic.empty())
			reply(server, client, "331", "No topic is set", chan->getName());
		else
			reply(server, client, "332", chan->getTopic(), chan->getName());
	}
	if (params.size() > 1)
	{
		if (!chan->hasClient(client))
			reply(server, client, "442", "You're not on that channel", chan->getName());
		else if (chan->getMode('t') && !chan->isOperator(client))
			reply(server, client, "482", "You're not a channel operator", chan->getName());
		else
		{
			chan->setTopic(params[1]);
			chan->broadcast(makeMsg(client, params[0], params[1], true));
		}
	}
}

void Kick::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *chan = server.get_channel(params[0]);
	if (chan == NULL)
		return(reply(server, client, "403", "No such channel", params[0])); 
	if (!chan->hasClient(client))
		return(reply(server, client, "442", "You're not on that channel", chan->getName()));
	if (!chan->isOperator(client))
		return(reply(server, client, "482", "You're not a channel operator", chan->getName()));
	Client *cli = server.get_client(params[1]);
	if (cli == NULL)
		return(reply(server, client, "401", "No such nick", params[1]));
	if (!chan->hasClient(*cli))
		return(reply(server, client, "441", "Target is not in channel", cli->getNickname() + " " + chan->getName()));
	if (params.size() == 2)
		chan->broadcast(makeMsg(client, params[0] + " " + params[1], client.getNickname(), true));
	else
		chan->broadcast(makeMsg(client, params[0] + " " + params[1], params[2], true));
	//cli.part();
}

void Invite::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *chan = server.get_channel(params[0]);
	if (chan == NULL)
		return;
	if (!chan->hasClient(client))
		return(reply(server, client, "442", "You're not on that channel", chan->getName()));
	if (chan->getMode('i') == true && !chan->isOperator(client))
		return(reply(server, client, "482", "You're not a channel operator", chan->getName()));
	Client *cli = server.get_client(params[1]);
	if (cli == NULL)
		return(reply(server, client, "401", "No such nick", params[1]));
	if(chan->hasClient(*cli))
		return(reply(server, client, "443", "User is already on channel", params[1] + " " + params[0]));
	chan->addInvClient(*cli);
	cli->addOutput(makeMsg(client, params[0] + " " + params[1]));
	reply(server, client, "341", params[0] + " " + params[1]);
}

void Mode::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *chan = server.get_channel(params[0]);
	if (chan == NULL)
		return(reply(server, client, "403", "No such channel", params[0]));
	if (!chan->hasClient(client))
		return(reply(server, client, "442", "You're not on that channel", chan->getName()));
	if (params.size() > 1 && !chan->isOperator(client))
		return(reply(server, client, "482", "You're not a channel operator", chan->getName()));
	if (params.size() == 1)
	{
		std::string modes = "+";
		std::string args = "";
		if (chan->getMode('i')) 
			modes += "i";
		if (chan->getMode('t')) 
			modes += "t";
		if (chan->getMode('k')) 
		{ 
			modes += "k"; 
			args += " " + chan->getKey(); 
		}
		if (chan->getMode('l')) 
		{ 
			modes += "l"; 
			args += " ";
			std::stringstream ss;
			ss << chan->getLimit(); 
			args += ss.str();
		}
		return(reply(server, client, "324", "", params[0] + " " + modes + args));
	}

	const std::string &modes = params[1];
	size_t argument = 2;
	bool enabled = true;
	for (size_t i = 0; i < modes.size(); ++i) {
		if (modes[i] == '+') {
			enabled = true;
			continue;
		}
		if (modes[i] == '-') {
			enabled = false;
			continue;
		}
		if (modes[i] == 'k') {
			if (enabled) {
				if (argument >= params.size()) {
					reply(server, client, "525", "Key is not well-formed", chan->getName());
					continue;
				}
				const std::string &key = params[argument++];
				if (key.empty() || key.find(',') != std::string::npos ||
					key.find(' ') != std::string::npos || key.find('\0') != std::string::npos) {
					reply(server, client, "525", "Key is not well-formed", chan->getName());
					continue;
				}
				chan->setKey(key);
				chan->setMode('k', true);
			}
			else {
				chan->setKey("");
				chan->setMode('k', false);
			}
		}
		else if (modes[i] == 'l') {
			if (enabled) {
				if (argument >= params.size()) {
					reply(server, client, "461", "Not enough parameters", "MODE");
					continue;
				}
				std::istringstream input(params[argument++]);
				unsigned int limit = 0;
				if (!(input >> limit) || limit == 0)
					continue;
				chan->setLimit(limit);
				chan->setMode('l', true);
			}
			else
				chan->setMode('l', false);
		}
		else if (modes[i] == 'i' || modes[i] == 't')
			chan->setMode(modes[i], enabled);
	}
}