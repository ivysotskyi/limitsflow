#pragma once

#include <functional>
#include <memory>

class GatewayREST
{
public:
	GatewayREST();
	void start(int port);
	~GatewayREST();

private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
