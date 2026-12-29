#include "server.hpp"
bool Server::Signal = false;

Server::Server(int port, std::string password):
	_running(false),
	_SocketFd(-1),
	_Port(port),
	_Password(password),
	_hostname("127.0.0.1"),
	_clients(),
	_channels()
	{
	_commands["PASS"] = new Pass();
	_commands["NICK"] = new Nick();
	_commands["USER"] = new User();
	_commands["PRIVMSG"] = new Privmsg();
	_commands["PART"] = new Part();
	_commands["JOIN"] = new Join();
	_commands["TOPIC"] = new Topic();
	_commands["QUIT"] = new Quit();
	_commands["KICK"] = new Kick();
	_commands["INVITE"] = new Invite();
	_commands["PING"] = new Ping();
	_commands["MODE"] = new Mode();
	_commands["WHO"] = new Who();

	time_t t = time(NULL);
	_date = ctime(&t);
	_date.erase(_date.size() - 1);
	}

Server::~Server()
{
	for (std::map<std::string, Channel *>::iterator it = _channels.begin(); it != _channels.end(); ++it)
		delete it->second;
	for (std::map<int, Client *>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		delete it->second;
	for (std::map<std::string, Command *>::iterator it = _commands.begin(); it != _commands.end(); ++it)
		delete it->second;
	_commands.clear();
	if (_SocketFd != -1)
		close(_SocketFd);
}

void Server::run()
{
	_running = true;
	ServerSocket();
	while (_running)
	{
		if (Server::Signal)
		{
			std::cout << "Signal received, shutting down server..." << std::endl;
			_running = false;
			break;
		}
		int res = poll(&_fds[0], _fds.size(), -1);

		if(res == -1)
		{
			if (errno == EINTR)
				continue;
			throw std::runtime_error("Error:poll failed");
		}
		size_t i = _fds.size() - 1;
		while(i >= 1)
		{
			int cli_fd = _fds[i].fd;
			short revents = _fds[i].revents;
			if (revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				RemoveData(i);
				i--;
				continue;
			}
			if (revents & POLLIN)
			{
				ReceiveNewData(i);
				if(i >= _fds.size() || _fds[i].fd != cli_fd)
				{
					--i;
					continue;
				}
			}
			if (revents & POLLOUT)
				SendData(i);
			--i;
		}
		for (size_t j = 0; j < _Quiting.size(); ++j)
		{
			for (size_t i = 1; i < _fds.size(); ++i)
			{
				if (_fds[i].fd == _Quiting[j])
				{
					RemoveData(static_cast<int>(i));
					break;
				}
			}
		}
		_Quiting.clear();
		if (_fds[0].revents & POLLIN)
			AcceptNewClient();
	}
}

void Server::ServerSocket()
{
	struct sockaddr_in add;
	struct pollfd NewPoll;
	add.sin_family = AF_INET;
	add.sin_port = htons(_Port);
	add.sin_addr.s_addr = INADDR_ANY;

	_SocketFd = socket(AF_INET, SOCK_STREAM, 0);
	if(_SocketFd == -1)
		throw(std::runtime_error("failed to create socket"));
	int en = 1;
	if(setsockopt(_SocketFd, SOL_SOCKET, SO_REUSEADDR, &en, sizeof(en)) == -1)
		throw(std::runtime_error("failed to set option (SO_REUSADRR) on socket"));
	if(fcntl(_SocketFd, F_SETFL, O_NONBLOCK) == -1)
		throw(std::runtime_error("failed to set option (O_NONBLOCK) on socket"));
	if(bind(_SocketFd, (struct sockaddr *)&add, sizeof(add)) == -1)
		throw(std::runtime_error("failed to bind socket"));
	if (listen(_SocketFd, SOMAXCONN) == -1)
		throw(std::runtime_error("listen() failed"));
	
	NewPoll.fd = _SocketFd;
	NewPoll.events = POLLIN;
	NewPoll.revents = 0;
	_fds.push_back(NewPoll);
	std::cout << "Server listening on port " << _Port << std::endl;
}

void Server::ReceiveNewData(int i)
{
	char buff[513];
	memset(buff, 0, sizeof(buff));
	int cli_fd = _fds[i].fd;
	Client *cli = _clients[cli_fd];
	IRCMessage message;

	ssize_t bytes = recv(_fds[i].fd, buff, sizeof(buff) - 1, 0);
	if (bytes <= 0)
	{
		RemoveData(i);
		return;
	}
	if (bytes > 512)
	{
		reply(*cli, "417", "Input line was too long");
		cli->clearInput();
		return ;
	}
	std::string data(buff, bytes);
	cli->addInput(data);
	if (cli->getInputSize() > 512 && cli->fullLine() == false)
	{
		reply(*cli, "417", "Input line was too long");
		cli->clearInput();
		return ;
	}
	while(cli->fullLine() && !cli->getIsQuit())
	{
		std::string line = cli->ft_getline();
		if (line.size() > 510)
		{
			reply(*cli, "417", "Input line was too long");
			continue;
		}
		if (!parsing::parseLine(line, message))
			reply(*cli, "400", "Unknown or malformed command");
		else
			run_cmd(message, cli);
	}
	for (size_t pollIndex = 1; pollIndex < _fds.size(); ++pollIndex) {
		std::map<int, Client *>::iterator clientIt = _clients.find(_fds[pollIndex].fd);
		if (clientIt != _clients.end() && clientIt->second->pendOutput())
			_fds[pollIndex].events |= POLLOUT;
	}
	if (cli->getIsQuit())
		RemoveData(i);
}

void Server::AcceptNewClient()
{
	while (_running)
	{
		sockaddr_in cli_adrr;
		socklen_t cli_len = sizeof(cli_adrr);

		int cli_fd = accept(_SocketFd, reinterpret_cast<sockaddr*>(&cli_adrr), &cli_len);
		if (cli_fd == -1)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			if (errno == EINTR)
				continue;
			throw std::runtime_error("could not accept");
		}
		if (fcntl(cli_fd, F_SETFL, O_NONBLOCK) == -1)
		{
			close(cli_fd);
			std::cerr << "Error: fcntl failed" << std::endl;
			return;
		}
		char ip_buffer[INET_ADDRSTRLEN];
		const char *ip = inet_ntop(AF_INET, &cli_adrr.sin_addr, ip_buffer, sizeof(ip_buffer));
		if(ip == NULL)
		{
			close (cli_fd);
			std::cerr << "Error: inet_ntop failed" << std::endl;
			return ;
		}
		int cli_Port = htons(cli_adrr.sin_port);
		Client* client = new Client(cli_fd);
		_clients[cli_fd] = client;
		pollfd cli_Poll;
		cli_Poll.fd = cli_fd;
		cli_Poll.events = POLLIN;
		cli_Poll.revents = 0;
		_fds.push_back(cli_Poll);
		std::cout << "Client " << cli_fd << " has connected. ip = " << ip << ", port = " << cli_Port << std::endl;
	}
}

void Server::RemoveData(int i)
{
	if (i <= 0 || static_cast<size_t>(i) >= _fds.size())
		return;
	int fd = _fds[i].fd;
	std::map<int, Client *>::iterator it = _clients.find(fd);
	if (it != _clients.end())
	{
		Client *client = it->second;
		std::map<std::string, Channel *>::iterator channelIt = _channels.begin();
		while (channelIt != _channels.end())
		{
			Channel *channel = channelIt->second;
			channel->remInvClient(*client);
			if (channel->hasClient(*client))
			{
				channel->broadcast(":" + client->getFullname()
					+ " QUIT :Client disconnected\r\n");
				std::cout << "Client " << fd << " has disconnected." << std::endl;
				channel->remClient(*client, *client, "Client disconnected");
			}			
			if (channel->isEmpty())
			{
				delete channel;
				_channels.erase(channelIt++);
			}
			else
				++channelIt;
		}
		delete client;
		_clients.erase(it);
	}
	else
		close(fd);
	_fds.erase(_fds.begin() + i);
	for (size_t pollIndex = 1; pollIndex < _fds.size(); ++pollIndex)
	{
		std::map<int, Client *>::iterator recipient =
			_clients.find(_fds[pollIndex].fd);
		if (recipient != _clients.end() && recipient->second->pendOutput())
			_fds[pollIndex].events |= POLLOUT;
	}	
}

void Server::SendData(int i)
{
	if (i <= 0 || static_cast<size_t>(i) >= _fds.size())
		return ;
	int fd = _fds[i].fd;
	std::map<int, Client*>::iterator it = _clients.find(fd);
	if (it == _clients.end())
	{
		RemoveData(i);
		return ;
	}
	Client *client = it->second;
	const std::string &output = client->getOutput();
	if (output.empty())
	{
		_fds[i].events &= ~POLLOUT;
		return ;
	}
	ssize_t bytes = send(fd, output.c_str(), output.size(), MSG_NOSIGNAL);
	if (bytes > 0)
	{
		client->RemoveOutput(static_cast<std::string::size_type>(bytes));
		if (!client->pendOutput())
			_fds[i].events &= ~POLLOUT;
		return;
	}
	if (bytes == 0)
	{
		RemoveData(i);
		return;
	}
	if (bytes == -1)
	{
		int socketError = 0;
		socklen_t errorSize = sizeof(socketError);
		if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &socketError, &errorSize) == -1 || socketError != 0)
		{
			RemoveData(i);
			return;
		}
		return;
	}
}

void Server::SignalHandler(int signum)
{
	(void)signum;
	Server::Signal = true;
}

std::string Server::GetHostname()
{
	return _hostname;
}

int Server::run_cmd(IRCMessage line, Client* client)
{
	std::map<std::string, Command *>::iterator it = _commands.find(line.command);
	if(it == _commands.end())
	{
		reply(*client, "421", "Unknown command", line.command);
		return 1;
	}
	it->second->run(*this, *client, line.params);
	return 0;
}

void Server::reply(Client &client, const std::string &code, const std::string &text, const std::string &arg)
{
	std::string message = ":" + _hostname + " " + code + " " + client.getNickname();
	if (!arg.empty())
		message += " " + arg;
	if (!text.empty())
		message += " :" + text;
	message += "\r\n";
	client.addOutput(message);
}

std::string Server::getPassword()
{
	return _Password;
}

Channel *Server::get_channel(std::string name)
{
	std::map<std::string, Channel *>::iterator it = _channels.find(name);
	if (it == _channels.end())
		return NULL;
	return (it->second);
}

Channel *Server::create_channel(const std::string &name, Client &client) {
	Channel *channel = new Channel(this, client, name);
	_channels[name] = channel;
	return channel;
}

Client *Server::get_client(std::string nickname) {
	for (std::map<int, Client *>::iterator it = _clients.begin(); it != _clients.end(); it++)
		if (it->second && it->second->getNickname() == nickname)
			return it->second;
	return NULL;
}

std::string Server::getDate() const
{
	return _date;
}

void Server::quitClient(Client &client, const std::string &reason) {
	std::string msg = ":" + client.getFullname() + " QUIT :" + reason + "\r\n";
	std::map<std::string, Channel *>::iterator it = _channels.begin();
	while (it != _channels.end()) {
		Channel *channel = it->second;
		if (channel->hasClient(client)) {
			channel->broadcast(msg);
			channel->remClient(client, client, reason);
		}
		if (channel->isEmpty()) {
			delete channel;
			_channels.erase(it++);
		}
		else
			it++;
	}
	client.setIsQuit();
}

std::vector<Client *> Server::getClients()
{
	std::vector<Client *> result;

	for (std::map<int, Client *>::iterator it = _clients.begin();
		it != _clients.end(); ++it)
	{
		if (it->second)
			result.push_back(it->second);
	}
	return result;
}

void Server::remove_channel_empty(const std::string &name) {
	std::map<std::string, Channel *>::iterator it = _channels.find(name);
	if (it != _channels.end() && it->second->isEmpty()) {
		delete it->second;
		_channels.erase(it);
	}
}

void Server::broadcastNick(Client &changingClient, const std::string &oldFullname, const std::string &newNickname)
{
	const std::string message = ":" + oldFullname + " NICK :" + newNickname + "\r\n";

	changingClient.addOutput(message);

	std::vector<Client *> clients = getClients();

	for (size_t i = 0; i < clients.size(); ++i)
	{
		Client *other = clients[i];
		if (other == &changingClient)
			continue;

		for (std::map<std::string, Channel *>::iterator it = _channels.begin(); it != _channels.end(); ++it)
		{
			Channel *channel = it->second;

			if (channel->hasClient(changingClient) && channel->hasClient(*other))
			{
				other->addOutput(message);
				break;
			}
		}
	}
}