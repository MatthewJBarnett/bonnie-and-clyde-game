#include "BCLawSettings.h"

#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Sound/SoundBase.h"

UBCLawSettings::UBCLawSettings()
{
	const TCHAR* Names[] = { TEXT("Marshal"), TEXT("Deputy"), TEXT("State"), TEXT("Ranger"), TEXT("Posse"), TEXT("Guard"), TEXT("Hunter") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
	{
		const EBCLawAgency Agency = static_cast<EBCLawAgency>(Index);
		OfficerClasses.Add(Agency, TSoftClassPtr<APawn>(FSoftObjectPath(FString::Printf(TEXT("/Game/Generated/Law/BP_Law_%s.BP_Law_%s_C"), Names[Index], Names[Index]))));
		CarClasses.Add(Agency, TSoftClassPtr<AActor>(FSoftObjectPath(FString::Printf(TEXT("/Game/Generated/Law/BP_LawCar_%s.BP_LawCar_%s_C"), Names[Index], Names[Index]))));
	}
	HamerClass = TSoftClassPtr<AActor>(FSoftObjectPath(TEXT("/Game/Generated/Law/BP_Law_Hamer.BP_Law_Hamer_C")));
	PhoneBoxMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Law/SM_PhoneBox.SM_PhoneBox")));
	PhonePoleMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Law/SM_PhonePole.SM_PhonePole")));
	BarrierMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Law/SM_Barrier.SM_Barrier")));
	NailBoardMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Law/SM_NailBoard.SM_NailBoard")));
	LanternMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Generated/Law/SM_Lantern.SM_Lantern")));
}
