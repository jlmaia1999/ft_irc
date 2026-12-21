#include "channel.hpp"

Channel::Channel(Server *server, Client &client, std::string name) : _name(name), _hostname(""), _topic(""), _key(""), _limit(0) {
	(void)server;
	_clients[&client] = true;
	_modes['i'] = false;
	_modes['t'] = false;
	_modes['k'] = false;
	_modes['l'] = false;
}

void Channel::addClient(Client &client, bool isOp) {
	remInvClient(client);
	if (!hasClient(client))
		_clients[&client] = isOp;
}

void Channel::remClient(Client &op_client, Client &client, std::string why) {
	(void)op_client;
	(void)why;
	std::map<Client *, bool>::iterator it = _clients.find(&client);
	if (it != _clients.end())
		_clients.erase(it);
}

void Channel::addInvClient(Client &client)
{
	_invited_clients.push_back(&client);
}

void Channel::remInvClient(Client &client)
{
	std::vector<Client *>::iterator it = std::find(_invited_clients.begin(), _invited_clients.end(), &client);
	if (it != _invited_clients.end())
		_invited_clients.erase(it);
}

Client *Channel::getClient(const std::string &name) {
	for (std::map<Client *, bool>::iterator it = _clients.begin(); it != _clients.end(); it++)
		if (it->first->getNickname() == name)
			return it->first;
	return NULL;
}

void Channel::sendData(Client &client, std::string cmd, std::string msg) {
	if (!hasClient(client))
		return ;
	std::string data = ":" + client.getFullname() + " " + cmd + " " + _name + " :" + msg + "\r\n";
	for (std::map<Client *, bool>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		if (it->first != &client)
			it->first->addOutput(data);
}

const std::string &Channel::getTopic() const {
	return _topic;
}

void Channel::setTopic(std::string topic) {
	_topic = topic;
}

bool Channel::hasClient(Client &client) const {
	return _clients.find(&client) != _clients.end();
}

bool Channel::isOperator(Client &client) const {
	std::map<Client *, bool>::const_iterator it = _clients.find(&client);
	if (it == _clients.end())
		return false;
	return it->second;
}

bool Channel::isInvited(Client &client) const {
	return std::find(_invited_clients.begin(), _invited_clients.end(), &client) != _invited_clients.end();
}

bool Channel::isEmpty() const {
	return _clients.empty();
}

void Channel::broadcast(const std::string &message)
{
	for (std::map<Client *, bool>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		it->first->addOutput(message);
}

bool Channel::requiresKey() const
{
	return _modes.find('k')->second;
}

bool Channel::hasValidKey(const std::string &key) const
{
	return _key == key;
}

bool Channel::isFull() const
{
	return getMode('l') && _limit > 0 && _clients.size() >= static_cast<unsigned int>(_limit);
}

std::string::size_type Channel::getClientCount() const
{
	return _clients.size();
}

std::string Channel::getName() const
{
	return _name;
}

bool Channel::getMode(char mode) const
{
	return _modes.find(mode)->second;
}

std::string Channel::getNames() const
{
	std::string names;
	for (std::map<Client *, bool>::const_iterator it = _clients.begin();
			it != _clients.end(); ++it)
	{
		if (!names.empty())
			names += " ";
		if (it->second)
			names += "@";
		names += it->first->getNickname();
	}
	return names;
}

std::string Channel::getKey() const
{
	return _key;
}

int Channel::getLimit() const
{
	return _limit;
}

void Channel::setMode(char mode, bool set)
{
	_modes.find(mode)->second = set;
}

void Channel::setKey(std::string key)
{
	_key = key;
}
void Channel::setLimit(int limit)
{
	_limit = limit;
}
void Channel::setOperator(bool set, Client &client)
{
	std::map<Client *, bool>::iterator it = _clients.find(&client);
	if (it != _clients.end())
		it->second = set;
}

std::vector<Client *> Channel::getClients() const
{
    std::vector<Client *> result;

    for (std::map<Client *, bool>::const_iterator it = _clients.begin();
        it != _clients.end(); ++it)
    {
        result.push_back(it->first);
    }
    return result;
}