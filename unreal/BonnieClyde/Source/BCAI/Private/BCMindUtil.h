#pragma once

#include "CoreMinimal.h"

/** Small sums shared by the two halves of BCMind::FCore. */
namespace BCMind
{
	inline int32 Fl(double X) { return static_cast<int32>(FMath::FloorToDouble(X)); }
	inline double Clamp(double X, double A, double B) { return FMath::Min(B, FMath::Max(A, X)); }

	namespace Word
	{
		inline const FName Bank(TEXT("bank"));
		inline const FName Me(TEXT("me"));
		inline const FName Paper(TEXT("paper"));
		inline const TCHAR* const Towns[] = {TEXT("dallas"), TEXT("west_dallas"), TEXT("joplin"), TEXT("gibsland"), TEXT("boise_city")};
	}
}
