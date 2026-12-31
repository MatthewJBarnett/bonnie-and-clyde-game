#include "BCOnlineTypes.h"

#include "BCOnlineSettings.h"
#include "GeneralProjectSettings.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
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

FString UBCOnlineSettings::GetHostMap() const
{
	const bool bReady = FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Data/world_ready.txt"));
	return bReady && FPackageName::DoesPackageExist(WorldMap) ? WorldMap : Map;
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
		// Unreal 5.8 and 5.9 do not understand each other either. Here it is said before anybody tries.
		return FString::Printf(TEXT("%s-%d-%s-%08X"), *GetDefault<UGeneralProjectSettings>()->ProjectVersion, UBCOnlineSettings::Get().Protocol, *FEngineVersion::Current().ToString(EVersionComponent::Minor), Crc);
	}();
	return Version;
}

FString BCOnline::ExplainVersions(const FString& Guest, const FString& Host)
{
	const auto Protocol = [](const FString& Version)
	{
		TArray<FString> Parts;
		Version.ParseIntoArray(Parts, TEXT("-"), false);
		return Parts.Num() > 1 ? FCString::Atoi(*Parts[1]) : 0;
	};
	if (Protocol(Guest) < Protocol(Host))
	{
		return TEXT("Your copy of the game is older than the host's, so you cannot play together yet. Copy the game from the host's computer to this one and start it again.");
	}
	if (Protocol(Guest) > Protocol(Host))
	{
		return TEXT("The host's copy of the game is older than yours, so you cannot play together yet. Copy the game from this computer to the host's and start it again there.");
	}
	return TEXT("Your copy of the game is not the same as the host's, so you cannot play together yet. Copy the game from one computer to the other, so that both have the same one.");
}

FString BCOnline::ExplainBlocked()
{
#if PLATFORM_MAC
	return TEXT("This Mac does not let the game reach other computers. Check that Wi-Fi is on. Then open System Settings, Privacy & Security, Local Network, and switch this game on.");
#else
	return TEXT("This computer cannot reach the home network. Check the cable or the Wi-Fi, and that the firewall lets the game through.");
#endif
}

FString BCOnline::Prove(const FString& Secret, const FString& Nonce)
{
	return Sha(TEXT("bc-host:") + Secret + TEXT(":") + Nonce);
}
