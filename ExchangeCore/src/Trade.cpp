#pragma once

#include "Trade.h"

bool Trade::operator == (const Trade& other) const
{
	return
		makerId == other.makerId &&
		takerId == other.takerId &&
		traded == other.traded &&
		price == other.price;
}
