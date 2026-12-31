#include "BCLawTypes.h"

#include "BCDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY(LogBCLaw);

namespace BCLawTables
{
	static FBCAgencySpec MakeAgency(EBCLawAgency InAgency, const TCHAR* Id, const TCHAR* Name, float Health, float Skill, float Bravery, float Nerve, float Drive, int32 Men, const TCHAR* Car, const TCHAR* Look)
	{
		FBCAgencySpec Spec;
		Spec.Agency = InAgency;
		Spec.Id = FName(Id);
		Spec.Name = Name;
		Spec.Health = Health;
		Spec.Skill = Skill;
		Spec.Bravery = Bravery;
		Spec.Nerve = Nerve;
		Spec.Drive = Drive;
		Spec.Men = Men;
		Spec.Car = FName(Car);
		Spec.Look = FName(Look);
		return Spec;
	}

	static const TArray<FBCAgencySpec>& Agencies()
	{
		static const TArray<FBCAgencySpec> Table = []()
		{
			TArray<FBCAgencySpec> Out;
			//                                                                                       health  skill  brave  nerve  drive  men
			Out.Add(MakeAgency(EBCLawAgency::Marshal, TEXT("marshal"), TEXT("Town marshal"), 80.f, 0.25f, 0.45f, 0.35f, 0.80f, 2, TEXT("ford_model_a"), TEXT("deputy")));
			Out.Add(MakeAgency(EBCLawAgency::Deputy, TEXT("deputy"), TEXT("County deputy"), 95.f, 0.38f, 0.6f, 0.25f, 0.92f, 2, TEXT("ford_police"), TEXT("deputy")));
			Out.Add(MakeAgency(EBCLawAgency::State, TEXT("state"), TEXT("State policeman"), 110.f, 0.5f, 0.75f, 0.15f, 1.02f, 2, TEXT("hudson_police"), TEXT("deputy")));
			Out.Add(MakeAgency(EBCLawAgency::Ranger, TEXT("ranger"), TEXT("Ranger"), 140.f, 0.7f, 0.95f, 0.f, 1.04f, 2, TEXT("ford_v8_sedan"), TEXT("ranger")));
			Out.Add(MakeAgency(EBCLawAgency::Posse, TEXT("posse"), TEXT("Posse man"), 75.f, 0.22f, 0.4f, 0.45f, 0.95f, 4, TEXT("truck_flatbed"), TEXT("farmer")));
			Out.Add(MakeAgency(EBCLawAgency::Guard, TEXT("guard"), TEXT("National Guardsman"), 120.f, 0.58f, 0.85f, 0.05f, 0.90f, 3, TEXT("bank_car"), TEXT("guard")));
			Out.Add(MakeAgency(EBCLawAgency::Hunter, TEXT("hunter"), TEXT("Special officer"), 160.f, 0.8f, 1.f, 0.f, 1.04f, 3, TEXT("ford_v8_sedan"), TEXT("ranger")));
			Out[0].Weapons = { FName(TEXT("revolver")) };
			Out[1].Weapons = { FName(TEXT("revolver")), FName(TEXT("shotgun")) };
			Out[2].Weapons = { FName(TEXT("shotgun")), FName(TEXT("colt45")), FName(TEXT("rifle")) };
			Out[3].Weapons = { FName(TEXT("bar")), FName(TEXT("rifle")) };
			Out[4].Weapons = { FName(TEXT("shotgun")), FName(TEXT("lever_rifle")), FName(TEXT("shotgun")) };
			Out[5].Weapons = { FName(TEXT("rifle")), FName(TEXT("thompson")), FName(TEXT("rifle")) };
			Out[6].Weapons = { FName(TEXT("rifle")), FName(TEXT("bar")), FName(TEXT("shotgun")) };
			Out[0].bBribable = true;
			Out[1].bBribable = true;
			Out[3].bPlainCar = true;
			// Commissioned across state lines, as the real manhunt arranged.
			Out[3].bStopsAtLine = false;
			Out[4].bPlainCar = true;
			Out[5].bArmour = true;
			Out[6].bPlainCar = true;
			Out[6].bStopsAtLine = false;
			return Out;
		}();
		return Table;
	}

	const FBCAgencySpec& GetAgency(EBCLawAgency InAgency)
	{
		const int32 Index = static_cast<int32>(InAgency);
		return Agencies()[Agencies().IsValidIndex(Index) ? Index : 0];
	}

	bool FindAgency(FName Id, EBCLawAgency& Out)
	{
		for (const FBCAgencySpec& Spec : Agencies())
		{
			if (Spec.Id == Id)
			{
				Out = Spec.Agency;
				return true;
			}
		}
		return false;
	}

	struct FCrimeRow
	{
		const TCHAR* Id;
		const TCHAR* Title;
		const TCHAR* Did;
		float Cap;
		float Add;
		float Floor;
		float Radius;
		bool bLoud;
		float Alarm;
		int32 Bounty;
		float Federal;
		bool bViolent;
		float Sympathy;
	};

	const FBCCrimeSpec& GetCrime(FName Id)
	{
		static const FCrimeRow Rows[] = {
			{ TEXT("suspicion"), TEXT("Suspicious persons"), TEXT("act suspiciously"), 1.5f, 0.4f, 0.f, 20.f, false, 0.f, 0, 0.f, false, 0.f },
			{ TEXT("trespass"), TEXT("Trespass"), TEXT("go where nobody is allowed"), 1.5f, 0.3f, 0.f, 20.f, false, 0.f, 0, 0.f, false, 0.f },
			{ TEXT("speeding"), TEXT("Reckless driving"), TEXT("drive dangerously"), 1.5f, 0.2f, 0.f, 35.f, false, 0.f, 0, 0.f, false, 0.f },
			{ TEXT("vandalism"), TEXT("Destruction of property"), TEXT("break something"), 2.f, 0.4f, 0.f, 35.f, false, 0.f, 0, 0.f, false, -0.1f },
			{ TEXT("brandish"), TEXT("Brandishing a weapon"), TEXT("with a gun in your hand"), 1.8f, 0.5f, 0.f, 26.f, false, 0.f, 0, 0.f, false, -0.05f },
			{ TEXT("sabotage"), TEXT("Cutting telephone lines"), TEXT("cut a telephone line"), 2.f, 0.6f, 0.f, 24.f, false, 0.f, 0, 0.f, false, 0.f },
			{ TEXT("moonshine"), TEXT("Violation of the Volstead Act"), TEXT("with illegal whiskey"), 2.f, 0.6f, 0.f, 20.f, false, 0.f, 0, 1.f, false, 0.1f },
			{ TEXT("theft"), TEXT("Petty theft"), TEXT("steal something"), 1.6f, 0.5f, 0.f, 24.f, false, 0.f, 0, 0.f, false, -0.1f },
			{ TEXT("mugging"), TEXT("Robbery on the street"), TEXT("rob a person"), 2.2f, 0.8f, 0.f, 28.f, false, 0.f, 15, 0.f, false, -0.3f },
			{ TEXT("burglary"), TEXT("Burglary"), TEXT("break into a building"), 2.5f, 0.9f, 0.f, 30.f, false, 0.f, 10, 0.f, false, -0.1f },
			{ TEXT("bribery"), TEXT("Offering a bribe"), TEXT("offer a bribe"), 1.8f, 0.5f, 0.f, 8.f, false, 0.f, 0, 0.f, false, 0.f },
			{ TEXT("assault"), TEXT("Assault"), TEXT("hurt a person"), 2.4f, 0.8f, 0.f, 32.f, false, 0.f, 0, 0.f, false, -0.25f },
			{ TEXT("gunfire"), TEXT("Shots fired"), TEXT("fire a gun"), 2.6f, 0.6f, 0.f, 95.f, true, 0.f, 0, 0.f, false, -0.05f },
			{ TEXT("car_theft"), TEXT("Automobile theft"), TEXT("steal a car"), 2.4f, 0.8f, 0.f, 34.f, false, 0.f, 10, 0.f, false, -0.1f },
			{ TEXT("carjack"), TEXT("Automobile taken by force"), TEXT("take a car from its driver"), 2.8f, 1.1f, 0.f, 38.f, false, 0.f, 20, 0.f, false, -0.2f },
			{ TEXT("hit_and_run"), TEXT("Hit and run"), TEXT("run over a person"), 2.8f, 1.f, 0.f, 42.f, false, 0.f, 0, 0.f, false, -0.35f },
			{ TEXT("arson"), TEXT("Arson"), TEXT("start a fire"), 3.f, 1.2f, 0.f, 90.f, true, 0.f, 40, 0.f, true, -0.3f },
			{ TEXT("explosion"), TEXT("Dynamiting"), TEXT("set off an explosion"), 4.2f, 1.6f, 0.f, 220.f, true, 0.f, 60, 0.f, true, -0.15f },
			{ TEXT("robbery"), TEXT("Armed robbery"), TEXT("rob a store"), 3.4f, 1.6f, 1.6f, 34.f, false, 14.f, 75, 0.f, false, -0.2f },
			{ TEXT("bank_robbery"), TEXT("Bank robbery"), TEXT("rob the bank"), 4.4f, 2.2f, 3.f, 45.f, false, 8.f, 300, 9.f, false, 0.15f },
			{ TEXT("train_robbery"), TEXT("Train robbery"), TEXT("rob a train"), 4.6f, 2.4f, 3.f, 60.f, false, 30.f, 350, 14.f, false, 0.05f },
			{ TEXT("armory"), TEXT("Raid on an armory"), TEXT("rob an armory"), 4.6f, 2.4f, 3.f, 60.f, false, 10.f, 400, 12.f, false, 0.f },
			{ TEXT("kidnap"), TEXT("Kidnapping"), TEXT("kidnap a person"), 4.f, 1.6f, 2.f, 40.f, false, 0.f, 200, 15.f, true, -0.5f },
			{ TEXT("resisting"), TEXT("Resisting arrest"), TEXT("run away from an arrest"), 2.6f, 0.6f, 1.5f, 30.f, false, 0.f, 10, 0.f, false, 0.05f },
			{ TEXT("murder"), TEXT("Murder"), TEXT("kill a person"), 4.f, 1.6f, 2.f, 45.f, false, 0.f, 250, 2.f, true, -0.8f },
			{ TEXT("murder_cop"), TEXT("Killing of an officer"), TEXT("kill a policeman"), 5.f, 1.2f, 3.f, 70.f, false, 0.f, 500, 7.f, true, -0.6f },
			{ TEXT("assault_cop"), TEXT("Assault on an officer"), TEXT("attack a policeman"), 3.2f, 0.9f, 2.f, 40.f, false, 0.f, 60, 0.f, true, -0.1f },
			{ TEXT("jailbreak"), TEXT("Prison break"), TEXT("break out of jail"), 4.5f, 2.5f, 3.f, 90.f, false, 6.f, 400, 6.f, false, 0.2f }
		};
		static const TMap<FName, FBCCrimeSpec> Table = []()
		{
			TMap<FName, FBCCrimeSpec> Out;
			for (const FCrimeRow& Row : Rows)
			{
				FBCCrimeSpec Spec;
				Spec.Id = FName(Row.Id);
				Spec.Title = Row.Title;
				Spec.Did = Row.Did;
				Spec.Cap = Row.Cap;
				Spec.Add = Row.Add;
				Spec.Floor = Row.Floor;
				Spec.Radius = Row.Radius;
				Spec.bLoud = Row.bLoud;
				Spec.Alarm = Row.Alarm;
				Spec.Bounty = Row.Bounty;
				Spec.Federal = Row.Federal;
				Spec.bViolent = Row.bViolent;
				Spec.Sympathy = Row.Sympathy;
				Out.Add(Spec.Id, Spec);
			}
			return Out;
		}();
		static const TMap<FName, FName> Synonyms = {
			{ "homicide", "murder" }, { "kill", "murder" }, { "cop_murder", "murder_cop" }, { "officer_killed", "murder_cop" },
			{ "store_robbery", "robbery" }, { "rob_store", "robbery" }, { "holdup", "robbery" }, { "hold_up", "robbery" }, { "bank", "bank_robbery" },
			{ "train", "train_robbery" }, { "shooting", "gunfire" }, { "shots", "gunfire" }, { "shots_fired", "gunfire" }, { "weapon", "brandish" },
			{ "threat", "brandish" }, { "steal_car", "car_theft" }, { "vehicle_theft", "car_theft" }, { "hitrun", "hit_and_run" }, { "fire", "arson" },
			{ "dynamite", "explosion" }, { "armory_robbery", "armory" }, { "armoury", "armory" }, { "kidnapping", "kidnap" }, { "break_in", "burglary" },
			{ "safecrack", "burglary" }, { "pickpocket", "theft" }, { "shoplifting", "theft" }, { "property_damage", "vandalism" }, { "cut_phone", "sabotage" },
			{ "bootlegging", "moonshine" }, { "hostage", "kidnap" }, { "recognised", "suspicion" }, { "armed_man", "brandish" }, { "armed_robbery", "robbery" }, { "report", "suspicion" },
			{ "carjacking", "carjack" }, { "run_over", "hit_and_run" }, { "escape", "jailbreak" }, { "reckless", "speeding" }
		};
		const FName* Real = Synonyms.Find(Id);
		if (const FBCCrimeSpec* Found = Table.Find(Real ? *Real : Id))
		{
			return *Found;
		}
		return Table.FindChecked(FName(TEXT("vandalism")));
	}

	const TArray<EBCLawAgency>& GetResponse(int32 Stars)
	{
		static const TArray<TArray<EBCLawAgency>> Table = {
			{},
			{ EBCLawAgency::Marshal },
			{ EBCLawAgency::Deputy, EBCLawAgency::Marshal },
			{ EBCLawAgency::State, EBCLawAgency::Deputy, EBCLawAgency::State },
			{ EBCLawAgency::Ranger, EBCLawAgency::State, EBCLawAgency::State, EBCLawAgency::Deputy },
			{ EBCLawAgency::Ranger, EBCLawAgency::Posse, EBCLawAgency::Guard, EBCLawAgency::State, EBCLawAgency::Ranger }
		};
		return Table[FMath::Clamp(Stars, 0, 5)];
	}

	float CastMod(const UObject* WorldContext, FName CastId, const TCHAR* Key)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
		if (Data && !CastId.IsNone())
		{
			for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("cast")))
			{
				const TSharedPtr<FJsonObject> Entry = Value.IsValid() ? Value->AsObject() : nullptr;
				FString Id;
				if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("id"), Id) || FName(*Id) != CastId)
				{
					continue;
				}
				const TSharedPtr<FJsonObject>* Mods = nullptr;
				double Number = 1.0;
				if (Entry->TryGetObjectField(TEXT("mods"), Mods) && Mods && (*Mods)->TryGetNumberField(Key, Number))
				{
					return static_cast<float>(Number);
				}
				return 1.f;
			}
		}
		return 1.f;
	}

	FName GetRegion(const FVector& Location)
	{
		// The same borders as src/data/locations.js, tested in the same order. +x east, +z south.
		const double East = Location.Y / 100.0;
		const double South = -Location.X / 100.0;
		static const FName Louisiana(TEXT("louisiana"));
		static const FName Arkansas(TEXT("arkansas"));
		static const FName Texas(TEXT("texas"));
		static const FName Missouri(TEXT("missouri"));
		static const FName Oklahoma(TEXT("oklahoma"));
		if (East >= 1130.0 && South >= 480.0)
		{
			return Louisiana;
		}
		if (East >= 960.0 && South < 480.0 && South >= -480.0)
		{
			return Arkansas;
		}
		if (South >= -205.0)
		{
			return Texas;
		}
		return East >= 345.0 ? Missouri : Oklahoma;
	}

	FString GetRegionName(FName InRegion)
	{
		FString Name = InRegion.ToString();
		if (!Name.IsEmpty())
		{
			Name[0] = FChar::ToUpper(Name[0]);
		}
		return Name;
	}
}
