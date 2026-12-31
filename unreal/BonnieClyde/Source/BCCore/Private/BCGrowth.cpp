#include "BCGrowth.h"

#include "UObject/Object.h"
#include "UObject/WeakObjectPtrTemplates.h"

namespace
{
	struct FBCGrowthCounter
	{
		TWeakObjectPtr<const UObject> Owner;
		TFunction<double()> Count;
		int32 Limit = 0;
	};

	TMap<FString, FBCGrowthCounter>& BCGrowthCounters()
	{
		// Never taken down: at the end of the program the modules that the functions belong to may have gone already.
		static TMap<FString, FBCGrowthCounter>& Counters = *new TMap<FString, FBCGrowthCounter>();
		return Counters;
	}
}

void BCGrowth::Watch(const TCHAR* Name, const UObject* Owner, int32 Limit, TFunction<double()> Count)
{
	FBCGrowthCounter& Counter = BCGrowthCounters().FindOrAdd(FString(Name));
	Counter.Owner = Owner;
	Counter.Count = MoveTemp(Count);
	Counter.Limit = Limit;
}

void BCGrowth::Read(TArray<FBCGrowth>& Out)
{
	Out.Reset();
	for (const TPair<FString, FBCGrowthCounter>& Pair : BCGrowthCounters())
	{
		if (Pair.Value.Owner.IsValid() && Pair.Value.Count)
		{
			FBCGrowth& One = Out.AddDefaulted_GetRef();
			One.Name = Pair.Key;
			One.Value = Pair.Value.Count();
			One.Limit = Pair.Value.Limit;
		}
	}
	Out.Sort([](const FBCGrowth& A, const FBCGrowth& B) { return A.Name < B.Name; });
}
