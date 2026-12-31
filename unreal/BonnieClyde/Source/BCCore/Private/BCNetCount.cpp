#include "BCNetCount.h"

int32& BCNetCount::Corrections()
{
	static int32 Times = 0;
	return Times;
}
