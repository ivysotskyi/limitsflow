#pragma once

#include <functional>
#include <memory>

class JsonCmdServer
{
public:
	JsonCmdServer();
	void start();
	~JsonCmdServer();

	void setPriceGetter(std::function<double()> priceGetter);
private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};

class JsonCmdHandlerBase
{
public:
	virtual ~JsonCmdHandlerBase() = default;
};
