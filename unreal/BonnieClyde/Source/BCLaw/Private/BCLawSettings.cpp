#include "BCLawSettings.h"

#include "BCModelAsset.h"

UBCLawSettings::UBCLawSettings()
{
	PhoneBoxModel = TSoftObjectPtr<UBCModelAsset>(UBCModelAsset::MakePath(TEXT("props"), TEXT("law_phone_box")));
	PhonePoleModel = TSoftObjectPtr<UBCModelAsset>(UBCModelAsset::MakePath(TEXT("props"), TEXT("telegraph_pole")));
	BarrierModel = TSoftObjectPtr<UBCModelAsset>(UBCModelAsset::MakePath(TEXT("props"), TEXT("law_barrier")));
	NailBoardModel = TSoftObjectPtr<UBCModelAsset>(UBCModelAsset::MakePath(TEXT("props"), TEXT("law_nail_board")));
}
