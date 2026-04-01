#pragma once

#include <functional>
#include <memory>

class JsonCmdServer
{
public:
	JsonCmdServer();
	void start(int port);
	~JsonCmdServer();

private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
