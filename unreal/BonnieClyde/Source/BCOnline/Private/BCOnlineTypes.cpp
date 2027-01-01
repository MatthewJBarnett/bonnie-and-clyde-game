#include "BCOnlineTypes.h"

#include "BCDates.h"
#include "BCOnlineSettings.h"
#include "CoreGlobals.h"
#include "GeneralProjectSettings.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

namespace
{
	const TCHAR* const Letters = TEXT("ABCDEFGHJKMNPQRSTUVWXYZ");
	constexpr int32 CodeLength = 5;

	FString Sha(const FString& Text)
	{
		const FTCHARToUTF8 Bytes(*Text);
		uint8 Digest[FSHA1::DigestSize];
		FSHA1::HashBuffer(Bytes.Get(), Bytes.Length(), Digest);
		return BytesToHex(Digest, FSHA1::DigestSize);
	}
}

bool UBCOnlineSettings::IsWholeMapOpen() const
{
	return (bWholeMap || FParse::Param(FCommandLine::Get(), TEXT("BCWholeMap"))) && FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/world_ready.txt")) && FPackageName::DoesPackageExist(WorldMap);
}

FString UBCOnlineSettings::GetHostMap() const
{
	return IsWholeMapOpen() ? WorldMap : Map;
}

bool UBCOnlineSettings::CanOpen(const FString& Wanted) const
{
	// The tests go to other places, and say so.
	return (Wanted == Map || GIsAutomationTesting || IsWholeMapOpen()) && FPackageName::DoesPackageExist(Wanted);
}

FString BCOnline::HashKey(const FString& Key)
{
	return Key.IsEmpty() ? FString() : Sha(TEXT("bc-player:") + Key).Left(20);
}

FString BCOnline::HashCode(const FString& Code)
{
	return Code.IsEmpty() ? FString() : Sha(TEXT("bc-code:") + Code.ToUpper()).Left(20);
}

bool BCOnline::IsHomeAddress(const FString& Address)
{
	if (Address.IsEmpty() || Address.StartsWith(TEXT("127.")) || Address.StartsWith(TEXT("::1")) || Address.StartsWith(TEXT("[::1]")) || Address == TEXT("localhost"))
	{
		return true;
	}
	TArray<FString> Parts;
	Address.ParseIntoArray(Parts, TEXT("."), false);
	if (Parts.Num() != 4 || !Parts[0].IsNumeric() || !Parts[1].IsNumeric())
	{
		return false;
	}
	const int32 First = FCString::Atoi(*Parts[0]);
	const int32 Second = FCString::Atoi(*Parts[1]);
	return First == 10 || (First == 192 && Second == 168) || (First == 172 && Second >= 16 && Second < 32) || (First == 169 && Second == 254) || (First == 100 && Second >= 64 && Second < 128);
}

FString BCOnline::HideAddress(const FString& Address)
{
	return Address.StartsWith(TEXT("EOS")) ? FString(TEXT("Epic's relay")) : IsHomeAddress(Address) ? Address : FString(TEXT("the internet"));
}

FString BCOnline::MakeKey()
{
	return FGuid::NewGuid().ToString(EGuidFormats::Digits) + FGuid::NewGuid().ToString(EGuidFormats::Digits);
}

FString BCOnline::MakeCode()
{
	const FGuid Guid = FGuid::NewGuid();
	const int32 Num = FCString::Strlen(Letters);
	// Hashed, because parts of a guid are the same on one computer.
	const FString Hash = Sha(Guid.ToString());
	FString Code;
	for (int32 Index = 0; Index < CodeLength; ++Index)
	{
		const uint32 Value = static_cast<uint32>(FParse::HexNumber(*Hash.Mid(Index * 6, 6)));
		Code.AppendChar(Letters[Value % Num]);
	}
	return Code;
}

FString BCOnline::CleanCode(const FString& Text)
{
	const FString Upper = Text.TrimStartAndEnd().ToUpper();
	if (Upper.Len() != CodeLength)
	{
		return FString();
	}
	for (const TCHAR Letter : Upper)
	{
		if (!FCString::Strchr(Letters, Letter))
		{
			return FString();
		}
	}
	return Upper;
}

FString BCOnline::CleanName(const FString& Text)
{
	FString Out;
	for (const TCHAR Letter : Text)
	{
		if (Letter >= 32 && Letter != 127 && Letter != TEXT('<') && Letter != TEXT('>') && Letter != TEXT('|') && !(Letter >= 0x2028 && Letter <= 0x202E) && Out.Len() < 16)
		{
			Out.AppendChar(Letter);
		}
	}
	Out.TrimStartAndEndInline();
	return Out;
}

FString BCOnline::EncodeName(const FString& Name)
{
	const FTCHARToUTF8 Bytes(*Name);
	return BytesToHex(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length());
}

FString BCOnline::DecodeName(const FString& Text)
{
	if (Text.IsEmpty() || Text.Len() > 128 || Text.Len() % 2 != 0)
	{
		return FString();
	}
	for (const TCHAR Letter : Text)
	{
		if (!FChar::IsHexDigit(Letter))
		{
			return FString();
		}
	}
	TArray<uint8> Bytes;
	Bytes.SetNumZeroed(Text.Len() / 2);
	HexToBytes(Text, Bytes.GetData());
	const FUTF8ToTCHAR Converted(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
	FString Out;
	Out.AppendChars(Converted.Get(), Converted.Length());
	return CleanName(Out);
}

namespace
{
	/** Time of the commit in seconds since 1970, and its first six letters. */
	const TPair<int64, FString>& GetBuild()
	{
		static const TPair<int64, FString> Build = []
		{
			FString Text;
			FString Time;
			FString Name;
			if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/build.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent) && Text.TrimStartAndEnd().Split(TEXT(" "), &Time, &Name) && Time.IsNumeric())
			{
				return TPair<int64, FString>(FCString::Atoi64(*Time), Name.Left(6).ToUpper());
			}
			return TPair<int64, FString>(static_cast<int64>(0), FString(TEXT("none")));
		}();
		return Build;
	}
}

const FString& BCOnline::GetVersion()
{
	static const FString Version = []
	{
#if !UE_BUILD_SHIPPING
		FString Pretended;
		if (FParse::Value(FCommandLine::Get(), TEXT("-BCVersion="), Pretended))
		{
			// For Scripts/net_soak.py: what somebody with an old copy is told.
			return Pretended;
		}
#endif
		// Missions, places and buildings are read from these files on every machine instead of being sent, so they must be the same.
		uint32 Crc = 0;
		TArray<FString> Files;
		const FString Folder = FPaths::ProjectContentDir() / TEXT("Data");
		IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.json")), true, false);
		Files.Sort();
		for (const FString& File : Files)
		{
			TArray<uint8> Bytes;
			if (FFileHelper::LoadFileToArray(Bytes, *(Folder / File)))
			{
				// Git may have changed line ends on one of the machines.
				Bytes.RemoveAll([](uint8 Byte) { return Byte == '\r'; });
				Crc = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num(), Crc);
			}
		}
		// Unreal 5.8 and 5.9 do not understand each other either: the engine itself refuses, with a number nobody understands. Here it is said before anybody tries.
		return FString::Printf(TEXT("%s-%d-%s-%08X-%lld-%s"), *GetDefault<UGeneralProjectSettings>()->ProjectVersion, UBCOnlineSettings::Get().Protocol, *FEngineVersion::Current().ToString(EVersionComponent::Minor), Crc,
			GetBuild().Key, *GetBuild().Value);
	}();
	return Version;
}

FString BCOnline::GetVersionText()
{
	const TPair<int64, FString>& Build = GetBuild();
	if (Build.Key <= 0)
	{
		return FString();
	}
	const FDateTime Time = FDateTime::FromUnixTimestamp(Build.Key);
	return FString::Printf(TEXT("%s, %s (%s)"), *BCDates::Text(Time), *BCDates::TimeText(Time.GetHour(), Time.GetMinute()), *Build.Value);
}

FString BCOnline::ExplainVersions(const FString& Guest, const FString& Host)
{
	TArray<FString> Mine;
	TArray<FString> Theirs;
	Guest.ParseIntoArray(Mine, TEXT("-"), false);
	Host.ParseIntoArray(Theirs, TEXT("-"), false);
	const auto Part = [](const TArray<FString>& Of, int32 Index) { return Of.IsValidIndex(Index) ? Of[Index] : FString(); };
#if WITH_EDITOR
	const FString Cure = TEXT("Both of you: close the game and double-click Update and Play.");
#else
	const FString Cure = TEXT("Copy the app from the computer with the newer one to the other, so that both have the same.");
#endif
	if (Part(Mine, 2) != Part(Theirs, 2))
	{
		return FString::Printf(TEXT("Your game was made with Unreal %s and your friend's with %s, and those can't play together. Both computers need the same one, or the same app."), *Part(Mine, 2).Left(8), *Part(Theirs, 2).Left(8));
	}
	// The time of the commit; for copies from before it was in there, the protocol.
	int64 Me = FCString::Atoi64(*Part(Mine, 4));
	int64 Friend = FCString::Atoi64(*Part(Theirs, 4));
	if (Me == Friend)
	{
		Me = FCString::Atoi64(*Part(Mine, 1));
		Friend = FCString::Atoi64(*Part(Theirs, 1));
	}
	return (Me < Friend ? TEXT("Your friend has a newer version of the game. ") : Me > Friend ? TEXT("Your friend has an older version of the game. ") : TEXT("Your friend's game isn't quite the same as yours. ")) + Cure;
}

FString BCOnline::ExplainBlocked()
{
#if PLATFORM_MAC
	return TEXT("This Mac isn't letting the game reach other computers. Check that Wi-Fi is on. Then open System Settings, Privacy & Security, Local Network, and switch this game on.");
#else
	return TEXT("This computer can't reach the home network. Check the cable or the Wi-Fi, and that the firewall lets the game through.");
#endif
}

FString BCOnline::Prove(const FString& Secret, const FString& Nonce)
{
	return Sha(TEXT("bc-host:") + Secret + TEXT(":") + Nonce);
}
