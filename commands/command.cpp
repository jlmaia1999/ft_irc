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

	const std::string oldFullname = client.getFullname();
	client.cmd_nick(nickname);
	if (client.getIsWelcome())
	{
		std::string message = ":" + oldFullname + " NICK :" + nickname + "\r\n";
		server.broadcastNick(client, oldFullname, nickname);
		return ;
	}

	if (client.getPasswordSet() && client.getSetNick() && client.getSetUser() && !client.getIsRegistered())
		client.setIsRegistered();
	if (client.getIsRegistered() && !client.getIsWelcome())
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
		client.cmd_user(params[0], params[1], params[2]);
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
	if (!channel)
		channel = server.create_channel(channelName, client);
	else {
		if (isInv)
			channel->remInvClient(client);
		channel->addClient(client, false);
	}
	std::string names = channel->getNames();
	std::string msg = ":" + client.getFullname() + " JOIN " + channelName + "\r\n";
	channel->broadcast(msg);
	reply(server, client, "353", names, "= " + channelName);
	reply(server, client, "366", "End of /NAMES list", channelName);
	if (channel->getTopic().size() != 0)
		reply(server, client, "332", channel->getTopic(), channel->getName());
	else 
		reply(server, client, "331", "No topic is set", channel->getName());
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
	server.remove_channel_empty(channelName);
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
	chan->remClient(client, *cli, params.size() > 1 ? params[1] : "");
	server.remove_channel_empty(params[0]);
}

void Invite::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	Channel *chan = server.get_channel(params[1]);
	if (chan == NULL)
		return;
	if (!chan->hasClient(client))
		return(reply(server, client, "442", "You're not on that channel", chan->getName()));
	if (chan->getMode('i') == true && !chan->isOperator(client))
		return(reply(server, client, "482", "You're not a channel operator", chan->getName()));
	Client *cli = server.get_client(params[0]);
	if (cli == NULL)
		return(reply(server, client, "401", "No such nick", params[0]));
	if(chan->hasClient(*cli))
		return(reply(server, client, "443", "User is already on channel", params[0] + " " + params[1]));
	chan->addInvClient(*cli);
	cli->addOutput(makeMsg(client, params[0] + " " + params[1]));
	reply(server, client, "341", params[0] + " " + params[1]);
}

void Ping::execute(Server &server, Client &client, const std::vector<std::string>& params)
{
	const std::string &token = params[0];
	client.addOutput(":" + server.GetHostname() + " PONG " + server.GetHostname() + " :" + token + "\r\n");
}

void Who::execute(Server &server, Client &client, const std::vector<std::string>& params)
{	
	std::string mask;
	if (!params.empty())
		mask = params[0];

	std::vector<Client *> users;

	if (!mask.empty() && (mask[0] == '#' || mask[0] == '&'))
	{
		Channel *channel = server.get_channel(mask);
		if (channel)
			users = channel->getClients();
	}
	else if (!mask.empty() && mask != "*")
	{
		Client *target = server.get_client(mask);
		if (target)
			users.push_back(target);
	}
	else
	{
		users = server.getClients();
	}

	for (size_t i = 0; i < users.size(); ++i)
	{
		Client *target = users[i];
		std::string channelName = "*";
		if (!mask.empty() && (mask[0] == '#' || mask[0] == '&'))
			channelName = mask;
		std::string status = "H";
		if (channelName != "*" )
		{
			Channel *channel = server.get_channel(channelName);
			if (channel && channel->isOperator(*target))
				status += "@";
		}
		client.addOutput(":" + server.GetHostname() + " 352 " + client.getNickname()
			+ " " + channelName
			+ " " + target->getUsername()
			+ " " + target->getHostname()
			+ " " + server.GetHostname()
			+ " " + target->getNickname()
			+ " " + status
			+ " :0 " + target->getRealname() + "\r\n");
	}
	client.addOutput(":" + server.GetHostname() + " 315 " + client.getNickname() + " " + (mask.empty() ? "*" : mask) + " :End of /WHO list\r\n");
}	

bool Mode::needsArg(char flag, bool add)
{
	if (flag == 'o')
		return true;
	if (flag == 'k' || flag == 'l')
		return add;
	return false;
}

bool Mode::setChanMode(Channel *chan, char mode, bool set)
{
	if (chan->getMode(mode) != set)
	{
		chan->setMode(mode, set);
		return true;
	}
	return false;
}
bool Mode::setChanKey(Channel *chan, Client &client, Server &server, bool set, std::string key)
{
	//broadcast change on every currently empty return with a space
	bool mode = chan->getMode('k');
	if (set == true)
	{
		if (mode == true)
			return(reply(server, client, "467", "Channel key already set", _name), false);
		if (key.empty() || key.size() > MAX_KEY_SIZE)
			return(reply(server, client, "525", "Key is not well-formed", _name), false);
		chan->setKey(key);
		chan->setMode('k', true);
		return true;
	}
	if (mode == false)
		return false; //No change applied, no broadcast
	chan->setKey("");
	chan->setMode('k', false);
	return true;
}
bool Mode::setChanLimit(Channel *chan, std::string lim, bool set)
{
	//broadcast change on every currently empty return with a space
	if (set == true)
	{
		char *end;
		long convert = std::strtol(lim.c_str(), &end, 10);
		if (*end != '\0' || convert <= 0 || convert > INT_MAX)
			return false;
		int limit = static_cast<int>(convert);
		chan->setLimit(limit);
		chan->setMode('l', true);
		return true;
	}
	if (chan->getMode('l') == false)
		return false;
	chan->setLimit(0);
	chan->setMode('l', false);
	return true;
}
bool Mode::setChanOperator(Channel *chan, Client &client, Server &server, bool set, std::string target_nick)
{
	Client *target = server.get_client(target_nick);
	if (target == NULL)
		return(reply(server, client, "401", "No such nick", target_nick), false);
	if (!chan->hasClient(*target))
		return(reply(server, client, "441", "Target is not in channel", target_nick + " " + chan->getName()), false);
	if (chan->isOperator(*target) == set)
		return false;
	chan->setOperator(set, *target);
	return true;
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
	if (!chan->isOperator(client))
		return(reply(server, client, "482", "You're not a channel operator", chan->getName()));
	std::vector<ModeChange> changes;
	size_t paramIt = 2;
	bool set = true;

	for (size_t i = 0; i < params[1].size(); i++)
	{
		char c = params[1][i];
		if (c == '+' || c == '-')
		{
			set = (c == '+');
			continue;
		}
		if (std::string("itkol").find(c) == std::string::npos)
		{
			reply(server, client, "472", "is unknown mode char to me", std::string(1, c));
			continue;
		}
		ModeChange mc(set, c);
		if (needsArg(c, set))
		{
			if (paramIt >= params.size())
			{
				reply(server, client, "461", "Not enough parameters", _name);
				continue;
			}
			mc.arg = params[paramIt++];
		}
		changes.push_back(mc);
	}

	std::string modesapplied = "";
	std::string appliedArgs = "";
	int prev_set = -1;

	for (size_t i = 0; i < changes.size(); i++)
	{
		const ModeChange &m = changes[i];
		bool applied = false;
		switch (m.flag)
		{
			case 'i':
			case 't':
				applied = setChanMode(chan, m.flag, m.set);
				break;
			case 'k':
				applied = setChanKey(chan, client, server, m.set, m.arg);
				break;
			case 'l':
				applied = setChanLimit(chan, m.arg, m.set);
				break;
			case 'o':
				applied = setChanOperator(chan, client, server, m.set, m.arg);
				break;
		}
		if (applied)
		{
			if (prev_set == -1 || prev_set != m.set)
				modesapplied += m.set ? '+' : '-';
			modesapplied += m.flag;
			prev_set = m.set;
			if (needsArg(m.flag, m.set))
			{
				if (appliedArgs.empty())
					appliedArgs = m.arg;
				else
					appliedArgs += (" " + m.arg);
			}
		}
	}
	if (modesapplied.empty())
		return;
	std::string out = makeMsg(client, chan->getName() + " " + modesapplied + " " + appliedArgs);
	chan->broadcast(out);
}