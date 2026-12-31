#include "BCWeaponTypes.h"

namespace
{
	FBCWeaponDef Melee(const TCHAR* Id, const TCHAR* Name, float Damage, float Reach, float Arc, float Rate, float WindUp, float Push, float Stagger, bool bNonLethal)
	{
		FBCWeaponDef W;
		W.Id = FName(Id);
		W.Name = Name;
		W.Kind = EBCWeaponKind::Melee;
		W.Damage = Damage;
		W.Reach = Reach;
		W.ArcDegrees = Arc;
		W.Rate = Rate;
		W.WindUp = WindUp;
		W.Push = Push;
		W.Stagger = Stagger;
		W.bNonLethal = bNonLethal;
		W.Casing = 0;
		W.Noise = 8.f;
		W.AiRange = Reach;
		return W;
	}

	FBCWeaponDef Gun(const TCHAR* Id, const TCHAR* Name, EBCAmmo Ammo, EBCReloadStyle Style, float Damage, float Rate, int32 Clip, float Reload)
	{
		FBCWeaponDef W;
		W.Id = FName(Id);
		W.Name = Name;
		W.Ammo = Ammo;
		W.ReloadStyle = Style;
		W.Damage = Damage;
		W.Rate = Rate;
		W.Clip = Clip;
		W.Reload = Reload;
		return W;
	}

	FBCWeaponDef Thrown(const TCHAR* Id, const TCHAR* Name, float Fuse, float Radius, float Damage, float Burn, float Speed, float Bounce, int32 Max)
	{
		FBCWeaponDef W;
		W.Id = FName(Id);
		W.Name = Name;
		W.Kind = EBCWeaponKind::Thrown;
		W.Fuse = Fuse;
		W.Radius = Radius;
		W.Damage = Damage;
		W.BurnTime = Burn;
		W.ThrowSpeed = Speed;
		W.Bounce = Bounce;
		W.Clip = Max;
		W.Rate = 0.75f;
		W.Hands = 1;
		W.bCarHands = true;
		W.Casing = 0;
		W.AiRange = 2200.f;
		return W;
	}

	TArray<FBCWeaponDef> Build()
	{
		TArray<FBCWeaponDef> T;
		// The order is part of the network protocol: add new weapons at the end.
		T.Add(Melee(TEXT("fists"), TEXT("Fists"), 11.f, 125.f, 43.f, 0.46f, 0.16f, 1.5f, 0.35f, true));
		T.Add(Melee(TEXT("knife"), TEXT("Bowie knife"), 34.f, 135.f, 34.f, 0.52f, 0.15f, 0.6f, 0.45f, false));
		T.Add(Melee(TEXT("bat"), TEXT("Ash bat"), 30.f, 170.f, 60.f, 0.78f, 0.27f, 3.6f, 0.85f, true));
		T.Last().bLong = true;
		{
			FBCWeaponDef W = Gun(TEXT("revolver"), TEXT(".38 revolver"), EBCAmmo::Cal38, EBCReloadStyle::Rounds, 40.f, 0.36f, 6, 2.9f);
			W.ReloadEach = 0.36f; W.Spread = 0.5f; W.Bloom = 0.7f; W.FalloffStart = 2200.f; W.FalloffHalf = 7500.f; W.Range = 14000.f;
			W.KickUp = 1.7f; W.KickSide = 0.45f; W.Hands = 1; W.bCarHands = true; W.Casing = 0; W.MaxReserve = 120;
			W.BurstMin = 1; W.BurstMax = 3; W.PauseMin = 0.7f; W.PauseMax = 1.5f; W.MuzzleSpeed = 260.f;
			W.Muzzle = FVector(20.7f, 0.f, 5.2f); W.Eject = FVector(3.6f, 0.f, 4.f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("colt45"), TEXT("Colt .45 automatic"), EBCAmmo::Cal45, EBCReloadStyle::Magazine, 42.f, 0.19f, 7, 1.65f);
			W.Spread = 0.6f; W.Bloom = 0.7f; W.BloomMax = 2.4f; W.FalloffStart = 2000.f; W.FalloffHalf = 7000.f; W.Range = 13000.f; W.Penetration = 7.f;
			W.KickUp = 2.f; W.KickSide = 0.7f; W.Hands = 1; W.bCarHands = true; W.MaxReserve = 400;
			W.BurstMin = 2; W.BurstMax = 4; W.PauseMin = 0.7f; W.PauseMax = 1.5f; W.MuzzleSpeed = 253.f;
			W.Muzzle = FVector(16.6f, 0.f, 6.4f); W.Eject = FVector(4.5f, 1.2f, 7.f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("sawed_off"), TEXT("Sawed-off shotgun"), EBCAmmo::Shell12, EBCReloadStyle::Break, 13.f, 0.32f, 2, 1.9f);
			W.Pellets = 11; W.Spread = 4.6f; W.Bloom = 1.f; W.FalloffStart = 600.f; W.FalloffHalf = 1700.f; W.Range = 4500.f; W.Penetration = 3.f;
			W.KickUp = 4.3f; W.KickSide = 1.2f; W.Hands = 1; W.bCarHands = true; W.Push = 3.2f; W.Noise = 260.f; W.MaxReserve = 60; W.Casing = 0;
			W.PauseMin = 1.f; W.PauseMax = 1.8f; W.AiRange = 1400.f; W.MuzzleSpeed = 360.f;
			W.Muzzle = FVector(43.5f, 0.f, 3.4f); W.Eject = FVector(11.2f, 0.f, 3.4f); W.LeftHand = FVector(23.2f, 0.f, 0.4f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("shotgun"), TEXT("Pump shotgun"), EBCAmmo::Shell12, EBCReloadStyle::Rounds, 14.f, 0.82f, 5, 3.1f);
			W.ReloadEach = 0.54f; W.bCycled = true; W.Pellets = 9; W.Spread = 2.5f; W.Bloom = 0.8f; W.FalloffStart = 1200.f; W.FalloffHalf = 3400.f;
			W.Range = 7000.f; W.Penetration = 4.f; W.KickUp = 3.6f; W.KickSide = 0.8f; W.Push = 2.8f; W.Noise = 280.f; W.MaxReserve = 60; W.bLong = true;
			W.Casing = 3; W.PauseMin = 1.f; W.PauseMax = 1.7f; W.AiRange = 2600.f; W.MuzzleSpeed = 380.f;
			W.Muzzle = FVector(88.3f, 0.f, 4.2f); W.Eject = FVector(15.7f, 1.6f, 4.5f); W.LeftHand = FVector(43.2f, 0.f, -0.2f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("rifle"), TEXT("Springfield rifle"), EBCAmmo::Cal3006, EBCReloadStyle::Clip, 100.f, 1.15f, 5, 2.3f);
			W.bCycled = true; W.Spread = 0.1f; W.Bloom = 1.6f; W.BloomMax = 2.2f; W.FalloffStart = 14000.f; W.FalloffHalf = 42000.f; W.Range = 50000.f;
			W.Penetration = 62.f; W.KickUp = 3.1f; W.KickSide = 0.7f; W.AimZoom = 1.25f; W.Push = 2.f; W.Noise = 420.f; W.MaxReserve = 240; W.bLong = true;
			W.Casing = 2; W.BurstMin = 1; W.BurstMax = 1; W.PauseMin = 1.3f; W.PauseMax = 2.4f; W.AiRange = 12000.f; W.MuzzleSpeed = 820.f;
			W.Muzzle = FVector(79.6f, 0.f, 3.6f); W.Eject = FVector(11.5f, 1.4f, 4.4f); W.LeftHand = FVector(29.5f, 0.f, 0.f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("bar"), TEXT("Browning automatic rifle"), EBCAmmo::Cal3006, EBCReloadStyle::Magazine, 46.f, 0.115f, 20, 2.4f);
			W.bAutomatic = true; W.Spread = 0.42f; W.Bloom = 0.16f; W.BloomMax = 1.4f; W.FalloffStart = 9000.f; W.FalloffHalf = 30000.f; W.Range = 45000.f;
			W.Penetration = 52.f; W.KickUp = 1.2f; W.KickSide = 0.55f; W.Push = 1.3f; W.Noise = 420.f; W.MaxReserve = 240; W.bLong = true;
			W.Casing = 2; W.BurstMin = 3; W.BurstMax = 6; W.PauseMin = 0.9f; W.PauseMax = 1.8f; W.AiRange = 9000.f; W.MuzzleSpeed = 805.f;
			W.Muzzle = FVector(82.5f, 0.f, 6.2f); W.Eject = FVector(13.8f, 1.7f, 6.6f); W.LeftHand = FVector(32.6f, 0.f, 1.6f);
			T.Add(W);
		}
		{
			FBCWeaponDef W = Gun(TEXT("thompson"), TEXT("Thompson sub-machine gun"), EBCAmmo::Cal45, EBCReloadStyle::Magazine, 24.f, 0.08f, 50, 2.9f);
			W.bAutomatic = true; W.Spread = 0.8f; W.Bloom = 0.1f; W.BloomMax = 1.3f; W.FalloffStart = 2200.f; W.FalloffHalf = 7500.f;
			W.KickUp = 0.6f; W.KickSide = 0.45f; W.Noise = 260.f; W.MaxReserve = 400; W.bLong = true; W.bCarHands = true;
			W.BurstMin = 4; W.BurstMax = 9; W.PauseMin = 0.8f; W.PauseMax = 1.6f; W.AiRange = 4800.f; W.MuzzleSpeed = 285.f;
			W.Muzzle = FVector(45.3f, 0.f, 7.2f); W.Eject = FVector(12.8f, 1.8f, 8.f); W.LeftHand = FVector(26.8f, 0.f, 1.f);
			T.Add(W);
		}
		T.Add(Thrown(TEXT("dynamite"), TEXT("Stick of dynamite"), 4.2f, 850.f, 260.f, 0.f, 1500.f, 0.26f, 12));
		T.Last().Noise = 420.f;
		T.Add(Thrown(TEXT("molotov"), TEXT("Bottle of gasoline"), 9.f, 340.f, 16.f, 15.f, 1600.f, 0.f, 12));
		T.Last().bImpact = true;
		T.Add(Thrown(TEXT("tear_gas"), TEXT("Tear-gas bomb"), 1.7f, 650.f, 0.f, 17.f, 1600.f, 0.34f, 8));
		{
			// Every farmhouse has one. Fed through the gate in its side, one round at a time.
			FBCWeaponDef W = Gun(TEXT("lever_rifle"), TEXT("Lever-action carbine"), EBCAmmo::Cal3030, EBCReloadStyle::Rounds, 64.f, 0.95f, 6, 3.7f);
			W.ReloadEach = 0.52f; W.bCycled = true; W.Spread = 0.2f; W.Bloom = 1.3f; W.BloomMax = 2.4f; W.FalloffStart = 8000.f; W.FalloffHalf = 24000.f;
			W.Range = 35000.f; W.Penetration = 36.f; W.KickUp = 2.5f; W.KickSide = 0.6f; W.AimZoom = 1.15f; W.Push = 1.7f; W.Noise = 380.f; W.MaxReserve = 160;
			W.bLong = true; W.Casing = 2; W.BurstMin = 1; W.BurstMax = 1; W.PauseMin = 1.1f; W.PauseMax = 2.f; W.AiRange = 8500.f; W.MuzzleSpeed = 620.f;
			W.Muzzle = FVector(69.9f, 0.f, 4.6f); W.Eject = FVector(13.2f, 0.f, 6.f); W.LeftHand = FVector(30.f, 0.f, 1.f);
			T.Add(W);
		}
		return T;
	}
}

const TArray<FBCWeaponDef>& FBCWeapons::All()
{
	static const TArray<FBCWeaponDef> Table = Build();
	return Table;
}

const FBCWeaponDef& FBCWeapons::Get(uint8 Index)
{
	const TArray<FBCWeaponDef>& Table = All();
	return Table.IsValidIndex(Index) ? Table[Index] : Table[Fists];
}

int32 FBCWeapons::Find(FName Id)
{
	static const TMap<FName, FName> Synonyms = {
		{ TEXT("gun"), TEXT("revolver") }, { TEXT("pistol"), TEXT("revolver") }, { TEXT("colt"), TEXT("colt45") }, { TEXT("45"), TEXT("colt45") },
		{ TEXT("sawedoff"), TEXT("sawed_off") }, { TEXT("winchester"), TEXT("lever_rifle") }, { TEXT("springfield"), TEXT("rifle") },
		{ TEXT("tommy"), TEXT("thompson") }, { TEXT("tommygun"), TEXT("thompson") }, { TEXT("smg"), TEXT("thompson") },
		{ TEXT("gas"), TEXT("tear_gas") }, { TEXT("teargas"), TEXT("tear_gas") }, { TEXT("grenade"), TEXT("dynamite") },
		{ TEXT("none"), TEXT("fists") }, { TEXT("unarmed"), TEXT("fists") }
	};
	if (Id.IsNone())
	{
		return Fists;
	}
	const FName* Real = Synonyms.Find(Id);
	const FName Wanted = Real ? *Real : Id;
	return All().IndexOfByPredicate([Wanted](const FBCWeaponDef& W) { return W.Id == Wanted; });
}

FBCWeaponDef FBCWeapons::Tuned(uint8 Index, uint8 Mods, float MagazineScale)
{
	FBCWeaponDef W = Get(Index);
	if (!W.IsGun())
	{
		return W;
	}
	static const FName Bar(TEXT("bar"));
	static const FName Thompson(TEXT("thompson"));
	static const FName Rifle(TEXT("rifle"));
	static const FName Shotgun(TEXT("shotgun"));
	if ((Mods & BCWeaponMod::CutDownBar) && W.Id == Bar)
	{
		W.Clip = 56;
		W.Spread = 0.62f;
		W.Reload = 2.9f;
		W.KickUp = 1.7f;
		W.KickSide = 1.f;
		W.bCarHands = true;
		W.Muzzle.X = 58.f;
	}
	if ((Mods & BCWeaponMod::StickMagazine) && W.Id == Thompson)
	{
		W.Clip = 20;
		W.Reload = 1.5f;
		W.Spread = 0.7f;
	}
	if ((Mods & BCWeaponMod::Telescope) && W.Id == Rifle)
	{
		W.AimZoom = 2.f;
		W.Spread = 0.05f;
	}
	if ((Mods & BCWeaponMod::FullChoke) && W.Id == Shotgun)
	{
		W.Spread = 1.6f;
		W.FalloffStart = 1600.f;
		W.FalloffHalf = 4400.f;
	}
	// A bigger drum means a detachable magazine; a cylinder or two barrels stay as they are.
	if (W.ReloadStyle == EBCReloadStyle::Magazine && MagazineScale > 1.f)
	{
		W.Clip = FMath::RoundToInt(W.Clip * MagazineScale);
	}
	return W;
}
