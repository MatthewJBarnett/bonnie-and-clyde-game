#include "BCLanBeacon.h"

#include "BCLog.h"
#include "BCOnlineSettings.h"
#include "Common/UdpSocketBuilder.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "IPAddress.h"
#include "Misc/ScopeLock.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace
{
	/** Question: BCQ1|nonce|code   Answer: BCA1|nonce|proof|game|code|generation|port|players|access|version|host name in hex */
	const TCHAR* const QuestionTag = TEXT("BCQ1");
	const TCHAR* const AnswerTag = TEXT("BCA1");
	constexpr int32 MaxDatagram = 1024;
	constexpr int32 AnswersPerSecond = 40;

	bool Send(FSocket* Socket, const FString& Text, const FInternetAddr& To)
	{
		const FTCHARToUTF8 Bytes(*Text);
		int32 Sent = 0;
		return Socket && Socket->SendTo(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length(), Sent, To) && Sent > 0;
	}

	void Close(FSocket*& Socket)
	{
		if (Socket)
		{
			Socket->Close();
			if (ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
			{
				Sockets->DestroySocket(Socket);
			}
			Socket = nullptr;
		}
	}
}

FBCLanBeacon::FBCLanBeacon()
{
	AskSocket = FUdpSocketBuilder(TEXT("BCBeaconAsk")).AsNonBlocking().WithBroadcast().Build();
	if (!AskSocket)
	{
		UE_LOG(LogBC, Warning, TEXT("No socket for finding games on the local network."));
	}
	Thread = FRunnableThread::Create(this, TEXT("BCLanBeacon"), 0, TPri_BelowNormal);
}

FBCLanBeacon::~FBCLanBeacon()
{
	if (Thread)
	{
		Thread->Kill(true);
		delete Thread;
	}
	Close(AskSocket);
	Close(AnswerSocket);
}

void FBCLanBeacon::Stop()
{
	bStop = true;
}

uint32 FBCLanBeacon::Run()
{
	while (!bStop)
	{
		{
			FScopeLock Guard(&Lock);
			if (bHosting && !AnswerSocket)
			{
				OpenAnswerSocket();
			}
			Read(AskSocket);
			if (bHosting)
			{
				Read(AnswerSocket);
			}
		}
		FPlatformProcess::Sleep(0.03f);
	}
	return 0;
}

bool FBCLanBeacon::OpenAnswerSocket()
{
	AnswerSocket = FUdpSocketBuilder(TEXT("BCBeaconAnswer")).AsNonBlocking().AsReusable().WithBroadcast().BoundToPort(UBCOnlineSettings::Get().BeaconPort).Build();
	return AnswerSocket != nullptr;
}

void FBCLanBeacon::Host(const FBCFoundGame& Game, int32 GamePort, const FString& Secret)
{
	FScopeLock Guard(&Lock);
	Hosted = Game;
	HostedPort = GamePort;
	HostedSecret = Secret;
	bHosting = true;
}

void FBCLanBeacon::StopHosting()
{
	FScopeLock Guard(&Lock);
	bHosting = false;
	Close(AnswerSocket);
}

void FBCLanBeacon::Ask(const FString& Code, const TArray<FString>& Addresses, const FString& Secret)
{
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	FScopeLock Guard(&Lock);
	if (!AskSocket || !Sockets)
	{
		return;
	}
	if (Nonce.IsEmpty() || AskSecret != Secret)
	{
		Nonce = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		AskSecret = Secret;
	}
	const FString Question = FString::Printf(TEXT("%s|%s|%s"), QuestionTag, *Nonce, Code.IsEmpty() ? TEXT("*") : *Code);
	const int32 Port = UBCOnlineSettings::Get().BeaconPort;

	const TSharedRef<FInternetAddr> Everybody = Sockets->CreateInternetAddr();
	Everybody->SetBroadcastAddress();
	Everybody->SetPort(Port);
	bool bOut = Send(AskSocket, Question, *Everybody);

	// That one leaves through one door only. A Mac with cable and Wi-Fi, or with a VPN, has several, and the brother may be behind another.
	TArray<FString> Own;
	GetOwnAddresses(Own);
	for (const FString& Mine : Own)
	{
		int32 Dot = INDEX_NONE;
		bool bValid = false;
		const TSharedRef<FInternetAddr> Street = Sockets->CreateInternetAddr();
		if (Mine.FindLastChar(TEXT('.'), Dot))
		{
			Street->SetIp(*(Mine.Left(Dot) + TEXT(".255")), bValid);
		}
		if (bValid)
		{
			Street->SetPort(Port);
			bOut |= Send(AskSocket, Question, *Street);
		}
	}
	Failures = bOut ? 0 : Failures + 1;

	TSet<FString> Asked;
	TArray<FString> All = Addresses;
	// Broadcasts do not reach other programs on the same computer everywhere.
	All.Add(TEXT("127.0.0.1"));
	for (const FString& Address : All)
	{
		bool bValid = false;
		const TSharedRef<FInternetAddr> One = Sockets->CreateInternetAddr();
		One->SetIp(*Address, bValid);
		if (bValid && !Asked.Contains(Address))
		{
			Asked.Add(Address);
			One->SetPort(Port);
			Send(AskSocket, Question, *One);
		}
	}
}

bool FBCLanBeacon::IsBlocked()
{
	FScopeLock Guard(&Lock);
	return Failures >= 3;
}

void FBCLanBeacon::GetOwnAddresses(TArray<FString>& Out)
{
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	TArray<TSharedPtr<FInternetAddr>> Adapters;
	if (!Sockets || !Sockets->GetLocalAdapterAddresses(Adapters))
	{
		return;
	}
	for (const TSharedPtr<FInternetAddr>& Adapter : Adapters)
	{
		const FString Ip = Adapter.IsValid() ? Adapter->ToString(false) : FString();
		TArray<FString> Parts;
		Ip.ParseIntoArray(Parts, TEXT("."), false);
		if (Parts.Num() != 4 || Ip.Contains(TEXT(":")))
		{
			continue;
		}
		const int32 First = FCString::Atoi(*Parts[0]);
		const int32 Second = FCString::Atoi(*Parts[1]);
		if (First == 192 && Second == 168)
		{
			// What nearly every router at home gives out.
			Out.Remove(Ip);
			Out.Insert(Ip, 0);
		}
		else if (First == 10 || (First == 172 && Second >= 16 && Second < 32) || (First == 100 && Second >= 64 && Second < 128))
		{
			Out.AddUnique(Ip);
		}
	}
}

void FBCLanBeacon::Collect(TArray<FBCFoundGame>& Out)
{
	FScopeLock Guard(&Lock);
	Out.Append(Answers);
	Answers.Reset();
}

void FBCLanBeacon::Read(FSocket* Socket)
{
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	uint32 Pending = 0;
	for (int32 Round = 0; Round < 32 && Socket && Sockets && Socket->HasPendingData(Pending); ++Round)
	{
		uint8 Buffer[MaxDatagram];
		int32 Num = 0;
		const TSharedRef<FInternetAddr> From = Sockets->CreateInternetAddr();
		if (!Socket->RecvFrom(Buffer, sizeof(Buffer), Num, *From) || Num <= 0)
		{
			break;
		}
		const FUTF8ToTCHAR Converted(reinterpret_cast<const ANSICHAR*>(Buffer), Num);
		FString Text;
		Text.AppendChars(Converted.Get(), Converted.Length());
		if (Text.StartsWith(QuestionTag))
		{
			Answer(Text, *From);
		}
		else if (Text.StartsWith(AnswerTag))
		{
			Learn(Text, *From);
		}
	}
}

void FBCLanBeacon::Answer(const FString& Text, const FInternetAddr& From)
{
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT("|"), false);
	if (!bHosting || Parts.Num() != 3 || Parts[1].Len() != 32 || Hosted.Access == EBCJoinAccess::Solo)
	{
		return;
	}
	// At home the name of a game with a code can be seen as well. The code itself is told to nobody who does not know it.
	const bool bAnybody = Parts[2] == TEXT("*") && (Hosted.Access == EBCJoinAccess::Local || Hosted.Access == EBCJoinAccess::Invited) && BCOnline::IsHomeAddress(From.ToString(false));
	const bool bKeepsCode = Hosted.Access != EBCJoinAccess::Local && Parts[2] != Hosted.Code;
	if (!bAnybody && Parts[2] != Hosted.Code)
	{
		return;
	}
	// Somebody trying out codes, or using us to flood a third machine, gets nowhere.
	const double Now = FPlatformTime::Seconds();
	if (Now - BudgetTime > 1.0)
	{
		BudgetTime = Now;
		Budget = AnswersPerSecond;
	}
	if (--Budget < 0)
	{
		return;
	}
	const FString Reply = FString::Printf(TEXT("%s|%s|%s|%s|%s|%d|%d|%d|%d|%s|%s"), AnswerTag, *Parts[1], *BCOnline::Prove(HostedSecret, Parts[1]), *Hosted.GameId, bKeepsCode ? TEXT("") : *Hosted.Code,
		Hosted.Generation, HostedPort, Hosted.Players, static_cast<int32>(Hosted.Access), *Hosted.Version, *BCOnline::EncodeName(Hosted.HostName));
	Send(AnswerSocket, Reply, From);
}

void FBCLanBeacon::Learn(const FString& Text, const FInternetAddr& From)
{
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT("|"), false);
	if (Parts.Num() != 11 || Nonce.IsEmpty() || Parts[1] != Nonce || Answers.Num() >= 64)
	{
		return;
	}
	const int32 Port = FCString::Atoi(*Parts[6]);
	if (Port < 0 || Port > 65535)
	{
		return;
	}
	FBCFoundGame& Game = Answers.AddDefaulted_GetRef();
	Game.bProven = !AskSecret.IsEmpty() && Parts[2] == BCOnline::Prove(AskSecret, Nonce);
	Game.GameId = Parts[3].Left(40);
	Game.Code = Parts[4].Left(8);
	Game.Generation = FCString::Atoi(*Parts[5]);
	Game.bReady = Port > 0;
	Game.Address = FString::Printf(TEXT("%s:%d"), *From.ToString(false), Port);
	Game.Players = FCString::Atoi(*Parts[7]);
	Game.Access = static_cast<EBCJoinAccess>(FMath::Clamp(FCString::Atoi(*Parts[8]), 0, 3));
	Game.Version = Parts[9].Left(64);
	Game.HostName = BCOnline::DecodeName(Parts[10]);
	Game.SeenAt = FPlatformTime::Seconds();
}
