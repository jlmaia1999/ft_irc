#include "bot.hpp"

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
		if (inet_pton(AF_INET, _hostname.c_str(), &addr.sin_addr) != 1) {
			std::cerr << "Invalid address: " << _hostname << std::endl;
			return false;
		}
		if (connect(_fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0) {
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

void Bot::registerToServer()
{
	std::string passcmd = "PASS " + _pass;
	if (!sendLine(passcmd))
		std::exit(EXIT_FAILURE);
	if (!sendLine("NICK El_Manuel"))
		std::exit(EXIT_FAILURE);
	if (!sendLine("USER bot 0 *"))
		std::exit(EXIT_FAILURE);
}

void Bot::run()
{
	char buf[512];
	while (1)
	{
		ssize_t n_bytes = recv(_fd, buf, 512, 0);
		if (n_bytes <= 0)
		{
			std::cerr << "Disconnected from server" << std::endl;
			std::exit(EXIT_FAILURE);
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
				std::cout << "<< " << line << std::endl;
				// std::cout << "prefix: " << msg.prefix << std::endl;
				// std::cout << "cmd: " << msg.command << std::endl;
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
}

void Bot::onPrivmsg(IRCMessage &msg)
{
	(void)msg;
	say("Que pasa?");
}

void Bot::say(const std::string &text)
{
	sendLine("PRIVMSG #general :" + text);
}
