#include "bot.hpp"

static std::string toLower(std::string s)
{
	for (size_t i = 0; i < s.size(); i++)
		s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
	return s;
}

static std::string trim(const std::string &s)
{
	size_t b = 0, e = s.size();
	while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) b++;
	while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) e--;
	return s.substr(b, e - b);
}

static std::string nickFromPrefix(const std::string &prefix)
{
	size_t bang = prefix.find('!');
	return (bang == std::string::npos) ? prefix : prefix.substr(0, bang);
}

// cmd must already be lowercase. Returns "" if unknown.
static std::string helpFor(const std::string &cmd)
{
	if (cmd == "join")
		return "JOIN <#channel> [key]: Joins a channel, creating it if it doesn't exist. "
			   "It fails if the channel is full (+l), invite-only (+i) without an invite, or needs a key (+k) you didn't give.";
	if (cmd == "privmsg")
		return "PRIVMSG <target> :<text>: Sends a message to a user or a channel. "
			   "To message a channel you must be in it.";
	if (cmd == "part")
		return "PART <#channel> [reason]: Leaves a channel and tells its members, optionally with a reason.";
	if (cmd == "quit")
		return "QUIT [reason]: Disconnects you from the server. "
			   "If you give no reason, it defaults to \"Client Quit\".";
	if (cmd == "topic")
		return "TOPIC <#channel> [new topic]: Shows the channel topic, or sets it if you pass a new one. "
			   "With mode +t set, only channel operators can change it.";
	if (cmd == "kick")
		return "KICK <#channel> <nick> [reason]: Removes a user from a channel. Only channel operators can use it.";
	if (cmd == "invite")
		return "INVITE <nick> <#channel>: Invites a user to a channel, which lets them join even if it is invite-only (+i). "
			   "On invite-only channels only operators can invite.";
	if (cmd == "ping")
		return "PING <token>: Checks that the connection is alive. The server answers with a PONG carrying the same token.";
	if (cmd == "who")
		return "WHO [#channel|nick]: Lists the users matching the channel or nick (or everyone if empty), "
			   "showing their username, host and nickname, with @ marking operators in a channel.";
	if (cmd == "mode")
		return "MODE <#channel> [+/-modes] [params]: Shows or changes channel modes (only operators can change them). "
				"i: invite-only. t: only operators set the topic. k <key>: channel password. "
				"o <nick>: give/take operator. l <number>: user limit. "
				"-k and -l need no parameter. Example: MODE #general +kl secret 10";
	return "";
}

Bot::Bot(std::string hostname, int port, std::string pass) : _fd(-1), _hostname(hostname), _port(port), _pass(pass), _buffer("")
{
}

Bot::~Bot()
{
	if (_fd != -1)
		close(_fd);
}

bool Bot::connectToServer()
{
		_fd = socket(AF_INET, SOCK_STREAM, 0);
		if (_fd < 0) 
		{ 
			std::perror("socket"); 
			return false;
		}
 
		struct sockaddr_in addr;
		std::memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port = htons(_port);
		if (inet_pton(AF_INET, _hostname.c_str(), &addr.sin_addr) != 1)
		{
			std::cerr << "Invalid address: " << _hostname << std::endl;
			return false;
		}
		if (connect(_fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0)
		{
			std::perror("connect");
			return false;
		}
		return true;
}

bool Bot::sendLine(std::string msg)
{
	msg += "\r\n";
	if(send(_fd, msg.c_str(), msg.size(), MSG_NOSIGNAL) == -1)
		return (std::perror("send"), false);
	return true;
}

bool Bot::registerToServer()
{
	std::string passcmd = "PASS " + _pass;
	if (!sendLine(passcmd))
		return false;
	if (!sendLine("NICK El_Manuel"))
		return false;
	if (!sendLine("USER bot 0 * :bot"))
		return false;
	return true;
}

void Bot::run()
{
	if (!connectToServer())
		return;
	if (!registerToServer())
	{
		std::cerr << "Failed to register to server" << std::endl;
		return;
	}

	char buf[512];
	while (1)
	{
		ssize_t n_bytes = recv(_fd, buf, 512, 0);
		if (n_bytes <= 0)
		{
			std::cerr << "Disconnected from server" << std::endl;
			return;
		}
		_buffer.append(buf, static_cast<size_t>(n_bytes));
		
		size_t nl_pos;
		while ((nl_pos = _buffer.find('\n')) != std::string::npos)
		{
			std::string line = _buffer.substr(0, nl_pos + 1);
			_buffer.erase(0, nl_pos + 1);
			
			IRCMessage msg;
			if (parsing::parseLine(line, msg))
			{
				while (!line.empty() && (line[line.size() - 1] == '\n' || line[line.size() - 1] == '\r'))
					line.erase(line.size() - 1);
				std::cout << "<< " << line << std::endl;
				handle(msg);
			}
		}
	}
}

void Bot::handle(IRCMessage &msg)
{
	if (msg.command == "PING")
		sendLine("PONG :" + (msg.params.empty() ? std::string() : msg.params[0]));
	else if (msg.command == "004") 
		sendLine("JOIN #general");
	else if (msg.command == "PRIVMSG")
		onPrivmsg(msg);
	else if (msg.command == "INVITE")
	{
		if (msg.params.size() >= 2 && toLower(msg.params[0]) == "el_manuel")
		{
			std::cout << "Invited to " << msg.params[1] << std::endl;
			sendLine("JOIN " + msg.params[1]);
		}
	}
}

void Bot::onPrivmsg(IRCMessage &msg)
{
	if (msg.params.size() < 2 || msg.params[0].empty())
		return;

	std::string from = nickFromPrefix(msg.prefix);
	if (toLower(from) == "el_manuel")
		return;

	// Channel message -> answer in the channel. Private message -> answer the sender.
	const std::string &target = msg.params[0];
	std::string replyTo = (target[0] == '#' || target[0] == '&') ? target : from;

	std::string text = toLower(trim(msg.params[1]));

	if (text == "hi" || text == "hello")
	{
		say(replyTo, "Buenos dias, " + from);
		return;
	}

	std::istringstream iss(text);
	std::string word, arg;
	iss >> word >> arg;
	if (word == "help")
	{
		const std::string list = "JOIN, PRIVMSG, PART, QUIT, TOPIC, KICK, INVITE, PING, WHO, MODE";
		if (arg.empty())
			say(replyTo, "Usage: help <command>. Commands: " + list);
		else
		{
			std::string h = helpFor(arg);
			if (h.empty())
				say(replyTo, "I don't know that command. Commands: " + list);
			else
				say(replyTo, h);
		}
	}
}

void Bot::say(const std::string &target, const std::string &text)
{
	sendLine("PRIVMSG " + target + " :" + text);
}
