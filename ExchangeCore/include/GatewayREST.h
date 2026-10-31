#pragma once

#include "ITickersStorage.h"

#include <memory>

class GatewayREST
{
public:
	GatewayREST(ITickersStorage& tickersStorage);
	~GatewayREST();

	GatewayREST(const GatewayREST&) = delete;
	GatewayREST& operator=(const GatewayREST&) = delete;

	void start(int port);
	void stop();
private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
