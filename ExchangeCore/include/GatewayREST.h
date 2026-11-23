#pragma once

#include <memory>

class TickersStorage;
class IDGenerator;
class ProducerSlotAllocator;

class GatewayREST
{
public:
	// orderIds and producerSlots are owned by the caller (main) and must outlive this gateway.
	GatewayREST(TickersStorage& tickersStorage, IDGenerator& orderIds, ProducerSlotAllocator& producerSlots);
	~GatewayREST();

	GatewayREST(const GatewayREST&) = delete;
	GatewayREST& operator=(const GatewayREST&) = delete;

	void start(int port);
	void stop();
private:
	struct Impl;
	std::unique_ptr<Impl> _pImpl;
};
