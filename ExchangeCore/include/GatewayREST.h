#pragma once

#include <memory>

class TickersStorage;

class GatewayREST
{
public:
	GatewayREST(TickersStorage& tickersStorage);
	~GatewayREST();

	GatewayREST(const GatewayREST&) = delete;
	GatewayREST& operator=(const GatewayREST&) = delete;

	void start(int port);
	void stop();
private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
