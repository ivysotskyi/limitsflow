#pragma once

#include <functional>
#include <memory>

class JsonCmdServer
{
public:
	JsonCmdServer();
	void start();
	~JsonCmdServer();

private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
