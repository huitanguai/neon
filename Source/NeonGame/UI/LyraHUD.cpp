// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraHUD.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NeonInputTraceComponent.h"
#include "Async/TaskGraphInterfaces.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Player/NeonPlayerController.h"
#include "UObject/UObjectIterator.h"
#include "LoadingScreenManager.h"
#if WITH_EDITOR
#include "IRewindDebugger.h"
#endif
#include "Engine/GameInstance.h"
#include "Engine/Canvas.h"
#include "Engine/NetConnection.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerState.h"
#include "GameModes/LyraGameState.h"
#include "Misc/DateTime.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraHUD)

class AActor;
class UWorld;

//////////////////////////////////////////////////////////////////////
// ALyraHUD

extern ENGINE_API float GAverageFPS;
extern ENGINE_API float GAverageMS;

static int32 ShowDebugHUDText = 1;
FAutoConsoleVariableRef CVarShowDebugHUDText(TEXT("ShowHUD.DebugText"), ShowDebugHUDText, TEXT("Show Debug Text"), ECVF_Default);

ALyraHUD::ALyraHUD(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ALyraHUD::DrawHUD()
{
	Super::DrawHUD();

	static TAutoConsoleVariable<int32> CVarMyBooleanCmd(
		TEXT("ShowDebugTrace_Input"),
		0,
		TEXT("Draw Input Trace"),
		ECVF_Default);

	if (
#if WITH_EDITOR
		IRewindDebugger* RewindDebugger = IRewindDebugger::Instance(); RewindDebugger != nullptr ||
#endif
		CVarMyBooleanCmd.GetValueOnGameThread() == 1)
	{
		const auto NeonPlayerController = Cast<ANeonPlayerController>(GetOwningPlayerController());
		if (!IsValid(NeonPlayerController))
		{
			return;
		}

		const auto InputTraceComponent = Cast<UNeonInputTraceComponent>(NeonPlayerController->GetComponentByClass(UNeonInputTraceComponent::StaticClass()));
		if (!IsValid(InputTraceComponent))
		{
			return;
		}
	
		for (auto& InputDesc : InputTraceComponent->InputHudDesc)
		{
			if (!InputDesc.bDraw)
			{
				continue;
			}

			InputDesc.DrawInHUD(this);

			break;
		}
	}
}

void ALyraHUD::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void ALyraHUD::BeginPlay()
{
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, UGameFrameworkComponentManager::NAME_GameActorReady);

	Super::BeginPlay();
	if (UGameInstance* GameInstance = Cast<UGameInstance>(GetGameInstance()))
	{
		LoadingScreenManager = GameInstance->GetSubsystem<ULoadingScreenManager>();
	}
}

void ALyraHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	Super::EndPlay(EndPlayReason);
}

void ALyraHUD::GetDebugActorList(TArray<AActor*>& InOutList)
{
	UWorld* World = GetWorld();

	Super::GetDebugActorList(InOutList);

	// Add all actors with an ability system component.
	for (TObjectIterator<UAbilitySystemComponent> It; It; ++It)
	{
		if (UAbilitySystemComponent* ASC = *It)
		{
			if (!ASC->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
			{
				AActor* AvatarActor = ASC->GetAvatarActor();
				AActor* OwnerActor = ASC->GetOwnerActor();

				if (AvatarActor && UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(AvatarActor))
				{
					AddActorToDebugList(AvatarActor, InOutList, World);
				}
				else if (OwnerActor && UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor))
				{
					AddActorToDebugList(OwnerActor, InOutList, World);
				}
			}
		}
	}
}

void ALyraHUD::PostRender()
{
	Super::PostRender();
	//
	DrawDebugHUDText();

	// 打印日志信息
	DrawNeonLogInfos();
}

UCanvas* ALyraHUD::GetDebugCanvas()
{
	return DebugCanvas;
}

void ALyraHUD::DrawDebugHUDText()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(NeonHUD_DrawDebugHUDText);
	//注意： DrawHUD会有几百微妙的消耗

	if (LoadingScreenManager && LoadingScreenManager->GetLoadingScreenDisplayStatus())
	{
		return;
	}

	//#if !UE_BUILD_SHIPPING
	if (!bShowHUD) 
		return;

	if (ShowDebugHUDText == 0) 
		return;

	FCanvas* DrawingCanvas = IsValid(DebugCanvas) ? DebugCanvas->Canvas : nullptr;
	if (DrawingCanvas == nullptr) 
		return;

	// Pick a larger font on console.
	UFont* Font = FPlatformProperties::SupportsWindowedMode() ? GEngine->GetSmallFont() : GEngine->GetMediumFont();

	const FColor GoodColor = FColor::Green;
	const FColor NormalColor = FColor::Yellow;
	const FColor BadColor = FColor::Red;
	FColor FontColor = GoodColor;

	const int32 RowHeight = FMath::TruncToInt(Font->GetMaxCharHeight() * 1.1f);
	float X = 40.f;
	float Y = 10.f;

	// SystemInfo.
	// FString OSLabel, OSVersion;
	// FPlatformMisc::GetOSVersions(OSLabel, OSVersion);
	// DrawingCanvas->DrawShadowedString(
	// 	X,
	// 	Y,
	// 	*FString::Printf(TEXT("%s%s %s %s(%s)"), *OSLabel, *OSVersion, *FPlatformMisc::GetCPUBrand(), *FPlatformMisc::GetPrimaryGPUBrand(), *GRHIAdapterUserDriverVersion),
	// 	Font,
	// 	FontColor
	// );
	// Y += RowHeight;
	// 
	FDateTime Now = FDateTime::Now();
	FString TimeNow = FString::Printf(TEXT("%02d:%02d:%02d.%03d"),
		Now.GetHour(),
		Now.GetMinute(),
		Now.GetSecond(),
		Now.GetMillisecond());

	FInt64Vector3 pawnLocation = FInt64Vector3::ZeroValue;
	if (PlayerOwner && PlayerOwner->GetPawn())
	{
		APawn* localPawn = PlayerOwner->GetPawn();
		pawnLocation.X = (int64)localPawn->GetActorLocation().X;
		pawnLocation.Y = (int64)localPawn->GetActorLocation().Y;
		pawnLocation.Z = (int64)localPawn->GetActorLocation().Z;
	}

	if (GAverageFPS < 10) FontColor = BadColor;
	else if (GAverageFPS < 20) FontColor = NormalColor;
	else FontColor = GoodColor;

	//assume we use gpu0
	const uint32 GPUCycles = RHIGetGPUFrameCycles(0);
	float gputime = FPlatformTime::ToMilliseconds(GPUCycles);
	int32 NumPrimitives = GNumPrimitivesDrawnRHI[0];
	float NumPrimitivesK = NumPrimitives / 10000.f;
	const FPlatformMemoryStats Stats = FPlatformMemory::GetStats();

	// Version Info
	const FNeonGameVersionInfo GameVersionInfo = UNeonBlueprintFunctionLibrary::GetGameVersionInfo();
	FString PipelineBuildNum = GameVersionInfo.PipelineBuildNum;

	int DifficultLevel = (int)(UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld()));

// 		PerformanceInfo = FString::Printf(TEXT(
// 			"FPS: %d, Frame: %d, Game: %d, GPU: %d, DC: %d, Prims:%.1fW, Mem:%s/%s VMem:%s/%s "),
// 			(int)GAverageFPS, (int)GAverageMS, (int)FPlatformTime::ToMilliseconds(GGameThreadTime), (int)gputime, GNumDrawCallsRHI[0], NumPrimitivesK, *GetMemoryString(Stats.UsedPhysical), *GetMemoryString(Stats.TotalPhysical),
// 			*GetMemoryString(CurrentGraphicsMemoryUsage), *GetMemoryString(TotalGraphicsMemory));  ,
		
	PerformanceInfo = FString::Printf(TEXT(
		"Time:%s Loc:%s FPS:%d Mem:%s/%s DC:%d Prims:%.1fW BN:%s DI:%d"),
		*TimeNow, *pawnLocation.ToString(), (int)GAverageFPS, *GetMemoryString(Stats.UsedPhysical), 
		*GetMemoryString(Stats.TotalPhysical), GNumDrawCallsRHI[0], NumPrimitivesK, *PipelineBuildNum, DifficultLevel); //
	DrawingCanvas->DrawShadowedString(
		X,
		Y,
		*PerformanceInfo,
		Font,
		FontColor
	);
	//Y += RowHeight;

	int32 Width, Height;
	Font->GetStringHeightAndWidth(PerformanceInfo, Height, Width);

	float CachedServerFPS = 0.0f;
	int ServerMonsterAliveCount = 0;
	int ServerMonsterDeadBodyCount = 0;
	int ClientMonsterAliveCount = 0;
	int ClientMonsterDeadBodyCount = 0;
	int ServerMonsterActiveCount = 0;
	int ClientMonsterActiveCount = 0;

	if (UNetConnection* Conn = PlayerOwner ? PlayerOwner->NetConnection : nullptr)
	{
		UWorld* CurrentWorld = GetWorld();
		if (PlayerOwner == nullptr || PlayerOwner->PlayerState == nullptr) return;
		// Monster Count
		if (const ALyraGameState* GameState = Cast<ALyraGameState>(CurrentWorld->GetGameState()))
		{
			CachedServerFPS = GameState->GetServerFPS();
			ServerMonsterAliveCount = GameState->GetMonsterAliveCount(true);
			ClientMonsterAliveCount = GameState->GetMonsterAliveCount(false);
			ServerMonsterDeadBodyCount = GameState->GetMonsterDeadBodyCount(true);
			ClientMonsterDeadBodyCount = GameState->GetMonsterDeadBodyCount(false);

			int ServerMonsterInactiveCount = GameState->GetMonsterInactiveCount(true);
			ServerMonsterActiveCount = ServerMonsterAliveCount - ServerMonsterInactiveCount;

			int ClientMonsterInactiveCount = GameState->GetMonsterInactiveCount(false);
			ClientMonsterActiveCount = ClientMonsterAliveCount - ClientMonsterInactiveCount;
		}
		FString MonsterInfo = FString::Printf(TEXT("AI:S%d|%d|%d C%d|%d|%d"),
			ServerMonsterAliveCount, ServerMonsterDeadBodyCount, ServerMonsterActiveCount, ClientMonsterAliveCount, ClientMonsterDeadBodyCount, ClientMonsterActiveCount);

		X += Width + 40;
		if (ServerMonsterAliveCount > 100) FontColor = BadColor;
		else if (ServerMonsterAliveCount > 50) FontColor = NormalColor;
		else FontColor = GoodColor;

		DrawingCanvas->DrawShadowedString(
			X,
			Y,
			*MonsterInfo,
			Font,
			FontColor
		);

		// Ping.
		int32 Ping = PlayerOwner->PlayerState->ExactPing;
		if (Ping < 100) FontColor = GoodColor;
		else if (Ping < 200) FontColor = NormalColor;
		else FontColor = BadColor;

		// Rate.
		float InOutRate = (Conn->InBytesPerSecond + Conn->OutBytesPerSecond) / 1024.f;
		float InRate = Conn->InBytesPerSecond / 1024.f;
		float OutRate = Conn->OutBytesPerSecond / 1024.f;

		// Packet Loss.
		int32 InOutLoss = FMath::TruncToInt(100.f * (Conn->InPacketsLost + Conn->OutPacketsLost) / FMath::Max(1, Conn->InPackets + Conn->InPacketsLost + Conn->OutPackets));
		int32 InLoss = FMath::TruncToInt(100.f * (Conn->InPacketsLost) / FMath::Max(1, Conn->InPackets + Conn->InPacketsLost));
		int32 OutLoss = FMath::TruncToInt(100.f * (Conn->OutPacketsLost) / FMath::Max(1, Conn->OutPackets));

		FString Info = FString::Printf(TEXT("SFPS:%d Ping:%dms Rate:%4.1fKB/s(In %4.1f, Out %4.1f) Loss: %d%%(In %d%%, Out %d%%)"),
			(int)CachedServerFPS, Ping, InOutRate, InRate, OutRate, InOutLoss, InLoss, OutLoss);
		Font->GetStringHeightAndWidth(MonsterInfo, Height, Width);
		X += Width + 20;
		DrawingCanvas->DrawShadowedString(
			X,
			Y,
			*Info,
			Font,
			FontColor
		);
	}
}


#pragma region NeonLog
TArray<FNeonLogParams>& ALyraHUD::GetNeonLogInfos()
{
	return NeonLogInfos;
}

void ALyraHUD::DrawNeonLogInfos()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(NeonHUD_DrawDebugHUDText);
	
	UWorld* World = GetWorld();
	if (nullptr == World)
	{
		NeonLogInfos.Empty();
		return;
	}

	if (LoadingScreenManager && LoadingScreenManager->GetLoadingScreenDisplayStatus())
	{
		NeonLogInfos.Empty();
		return;
	}

	
	if (!bShowHUD)
	{
		NeonLogInfos.Empty();
		return;
	}
	
	if (ShowDebugHUDText == 0)
	{
		NeonLogInfos.Empty();
		return;
	}

	FCanvas* DrawingCanvas = IsValid(DebugCanvas) ? DebugCanvas->Canvas : nullptr;
	if (DrawingCanvas == nullptr)
		return;

	// Pick a larger font on console.
	UFont* Font = FPlatformProperties::SupportsWindowedMode() ? GEngine->GetSmallFont() : GEngine->GetMediumFont();

	const FColor GoodColor = FColor::Green;
	const FColor NormalColor = FColor::Yellow;
	const FColor BadColor = FColor::Red;
	FColor FontColor = GoodColor;

	const int32 RowHeight = FMath::TruncToInt(Font->GetMaxCharHeight() * 1.1f);
	float X = 40.f;
	float Y = 100.f;

	double CurTime = World->GetTimeSeconds();

	for (auto It = NeonLogInfos.CreateIterator();It;++It)
	{
		FNeonLogParams& NeonLogInfo = (*It);
		switch (NeonLogInfo.Key)
		{
		case NeonLog::NeonDefaultScreenKey:
		{
			DrawingCanvas->DrawShadowedString(X, Y, *NeonLogInfo.LogString, Font, NeonLogInfo.DisplayColor);
		}
		break;
		case NeonLog::NeonCharacterScreenKey:
		{
			DrawingCanvas->DrawShadowedString(X, Y, *NeonLogInfo.LogString, Font, NeonLogInfo.DisplayColor);
		}
		break;
		default:
		{
			DrawingCanvas->DrawShadowedString(X, Y, *NeonLogInfo.LogString, Font, NeonLogInfo.DisplayColor);
		}
		break;
		}

		if (NeonLogInfo.TimeToDisplay <= 0.f)
		{
			It.RemoveCurrent();
		}
		else if (CurTime - NeonLogInfo.LogTime >= NeonLogInfo.TimeToDisplay)
		{
			It.RemoveCurrent();
		}
	}
}

#pragma endregion NeonLog