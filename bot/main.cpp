#include "bot.hpp"

int main(int argc, char **argv)
{
	if (argc != 4)
	{
		std::cerr << "Usage: ./ircbot <hostname> <port> <pass>";
		return 1;
	}
	Bot Manuel(argv[1], atoi(argv[2]), argv[3]);
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	Manuel.run();
}