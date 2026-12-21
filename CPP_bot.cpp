#include "CPP_bot.hpp"

Bot::Bot(std::string hostname, int port, std::string pass) : _fd(-1), _hostname(hostname), _port(port), _pass(pass), _hasOp(false)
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
		if (_hasOp)
			return false;
		if (_fd < 0) 
		{ 
			std::perror("socket"); 
			return false; 
		}
 
		struct sockaddr_in addr;
		addr.sin_family = AF_INET;
		addr.sin_port   = htons(_port);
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
	if (!sendLine("PASS pass"))
		exit(EXIT_FAILURE);
	if (!sendLine("NICK El_Manuel"))
		exit(EXIT_FAILURE);
	if (!sendLine("USER bot 0 *"))
		exit(EXIT_FAILURE);
}

void Bot::playback()
{
	char buf[10000];
	while (recv(_fd, buf, 10000, 0) > 0)
	{
		std::cout << buf << std::endl;
	}
	exit(EXIT_SUCCESS);
}

int main(int argc, char **argv)
{
	if (argc != 4)
	{
		std::cerr << "Usage: ./bot <hostname> <port> <pass>";
		return 1;
	}
	Bot Manuel(argv[1], atoi(argv[2]), argv[3]);
	Manuel.connectToServer();
	Manuel.registerToServer();
	Manuel.playback();
}