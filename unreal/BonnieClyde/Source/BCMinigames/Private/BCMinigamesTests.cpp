#include "BCCards.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCCardsRateTest, "BC.Minigames.Cards.Rate", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBCCardsRateTest::RunTest(const FString& Parameters)
{
	// Every hand there is: the counts are known.
	int32 Counts[9] = { 0 };
	uint8 Hand[5];
	for (int32 A = 0; A < 52; ++A)
	{
		for (int32 B = A + 1; B < 52; ++B)
		{
			for (int32 C = B + 1; C < 52; ++C)
			{
				for (int32 D = C + 1; D < 52; ++D)
				{
					for (int32 E = D + 1; E < 52; ++E)
					{
						Hand[0] = static_cast<uint8>(A);
						Hand[1] = static_cast<uint8>(B);
						Hand[2] = static_cast<uint8>(C);
						Hand[3] = static_cast<uint8>(D);
						Hand[4] = static_cast<uint8>(E);
						++Counts[static_cast<int32>(BCCards::KindOf(BCCards::Rate(Hand)))];
					}
				}
			}
		}
	}
	const int32 Expected[9] = { 1302540, 1098240, 123552, 54912, 10200, 5108, 3744, 624, 40 };
	for (int32 Kind = 0; Kind < 9; ++Kind)
	{
		TestEqual(FString::Printf(TEXT("Hands of kind %d"), Kind), Counts[Kind], Expected[Kind]);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBCCardsShareTest, "BC.Minigames.Cards.Share", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBCCardsShareTest::RunTest(const FString& Parameters)
{
	// Seat 1 is all in for 50 with the best hand, seat 3 folded after paying 200.
	const TArray<int64> Won = BCCards::Share({ 100, 50, 200, 200 }, { 5, 9, 3, -1 });
	TestEqual(TEXT("Second best takes the first side pot"), Won[0], static_cast<int64>(150));
	TestEqual(TEXT("Best takes the main pot"), Won[1], static_cast<int64>(200));
	TestEqual(TEXT("The rest goes to the only one left in it"), Won[2], static_cast<int64>(200));
	TestEqual(TEXT("Folded gets nothing"), Won[3], static_cast<int64>(0));
	return true;
}

#endif
