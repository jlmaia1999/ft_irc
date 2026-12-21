#include "bot.hpp"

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
	Manuel.run();
}