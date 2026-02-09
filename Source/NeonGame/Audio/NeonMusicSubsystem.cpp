// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonMusicSubsystem.h"

#include "AkGameplayStatics.h"
#include "AkAudioEvent.h"
#include "Internationalization/Regex.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

DEFINE_LOG_CATEGORY(LogNeonMusic);

void UNeonMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LevelChangedHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(
		this,
		&UNeonMusicSubsystem::OnWorldActorsInitialized
	);

	FWorldDelegates::OnWorldBeginTearDown.AddUObject(
		this,
		&UNeonMusicSubsystem::OnWorldBeginTearDown
	);

	FCoreDelegates::OnPreExit.AddUObject(
		this,
		&UNeonMusicSubsystem::OnGamePreExit
	);
}

void UNeonMusicSubsystem::Deinitialize()
{
	UE_LOG(LogNeonMusic, Log, TEXT("Deinitializing NeonMusicSubsystem"));
	if (FAkAudioDevice::Get() && FAkAudioDevice::Get()->IsInitialized())
	{
		UE_LOG(LogNeonMusic, Log, TEXT("Stopping all sounds during deinitialization"));
		FAkAudioDevice::Get()->StopAllSounds();
	}
	else
	{
		UE_LOG(LogNeonMusic, Warning, TEXT("AK Audio Device not available during deinitialization"));
	}

	if (LevelChangedHandle.IsValid())
	{
		FWorldDelegates::OnWorldInitializedActors.Remove(LevelChangedHandle);
		LevelChangedHandle.Reset();
	}
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
	FCoreDelegates::OnPreExit.RemoveAll(this);
	Super::Deinitialize();
}

void UNeonMusicSubsystem::OnWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params)
{
	if (!Params.World)
	{
		UE_LOG(LogNeonMusic, Error, TEXT("OnWorldActorsInitialized: Invalid World"));
		return;
	}

	FString MapPath = Params.World->GetPathName();
	UE_LOG(LogNeonMusic, Log, TEXT("OnWorldActorsInitialized: Map=%s"), *MapPath);
	UpdateBackgroundMusic(MapPath);
}

void UNeonMusicSubsystem::PlayCurrentBackgroundMusic()
{
	if (!CurrentBackgroundMusic.IsNull())
	{
		// 加载并保持引用
		LoadedBackgroundMusic = CurrentBackgroundMusic.LoadSynchronous();
        
		if (LoadedBackgroundMusic)
		{
			UAkGameplayStatics::PostEvent(
				LoadedBackgroundMusic,
				nullptr,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
}

void UNeonMusicSubsystem::UpdateBackgroundMusic(const FString& MapPath)
{
    UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic called with MapPath=%s"), *MapPath);

    const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
    if (Settings->MapMusicDataTable.IsNull())
    {
        UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: MapMusicDataTable is null"));
        return;
    }

    UDataTable* MusicDataTable = Settings->MapMusicDataTable.LoadSynchronous();
    if (!MusicDataTable)
    {
        UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: Failed to load MapMusicDataTable"));
        return;
    }

    FString CleanMapPath = MapPath;
    FString Pattern = TEXT("UEDPIE_\\d+_");
    FRegexPattern RegexPattern(Pattern);
    FRegexMatcher Matcher(RegexPattern, MapPath);
    if (Matcher.FindNext())
    {
        // 注意这里要赋值替换结果才生效
        CleanMapPath = CleanMapPath.Replace(*Matcher.GetCaptureGroup(0), TEXT(""));
        UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic: Cleaned map path=%s"), *CleanMapPath);
    }
    else
    {
        UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic: No PIE prefix detected"));
    }

    static const FString ContextString(TEXT("Find Background Music"));
    TArray<FNeonMusicData*> MusicRows;
    MusicDataTable->GetAllRows<FNeonMusicData>(ContextString, MusicRows);

    bool bFoundMusic = false;
    for (const FNeonMusicData* MusicData : MusicRows)
    {
        if (MusicData && MusicData->MapPath == CleanMapPath)
        {
            UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic: Found music data for map=%s"), *CleanMapPath);
            if (!MusicData->BackgroundMusic.IsNull())
            {
                LoadedBackgroundMusic = MusicData->BackgroundMusic.LoadSynchronous();
                if (LoadedBackgroundMusic)
                {
                    UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic: Loaded background music %s, posting event"), *LoadedBackgroundMusic->GetName());
                    UAkGameplayStatics::PostEvent(
                        LoadedBackgroundMusic,
                        nullptr,
                        0,
                        FOnAkPostEventCallback(),
                        true
                    );
                }
                else
                {
                    UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: Failed to load BackgroundMusic asset"));
                }
            }
            CurrentBackgroundMusic = MusicData->BackgroundMusic;
            bFoundMusic = true;
            break;
        }
    }

    if (!bFoundMusic)
    {
        UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: No background music found for map %s, using default"), *CleanMapPath);
        if (!Settings->DefaultBackgroundMusic.IsNull())
        {
            LoadedBackgroundMusic = Settings->DefaultBackgroundMusic.LoadSynchronous();
            if (LoadedBackgroundMusic)
            {
                UE_LOG(LogNeonMusic, Log, TEXT("UpdateBackgroundMusic: Loaded default background music %s, posting event"), *LoadedBackgroundMusic->GetName());
                UAkGameplayStatics::PostEvent(
                    LoadedBackgroundMusic,
                    nullptr,
                    0,
                    FOnAkPostEventCallback(),
                    true
                );
            }
            else
            {
                UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: Failed to load DefaultBackgroundMusic asset"));
            }
            CurrentBackgroundMusic = Settings->DefaultBackgroundMusic;
        }
        else
        {
            UE_LOG(LogNeonMusic, Warning, TEXT("UpdateBackgroundMusic: DefaultBackgroundMusic is null"));
        }
    }
}

void UNeonMusicSubsystem::OnWorldBeginTearDown(UWorld* World)
{
	if (World)
	{
		UE_LOG(LogNeonMusic, Log, TEXT("OnWorldBeginTearDown: Map=%s"), *World->GetPathName());
	}
	else
	{
		UE_LOG(LogNeonMusic, Warning, TEXT("OnWorldBeginTearDown: Invalid World"));
	}

	if (FAkAudioDevice::Get() && FAkAudioDevice::Get()->IsInitialized())
	{
		UE_LOG(LogNeonMusic, Log, TEXT("OnWorldBeginTearDown: Stopping all sounds"));
		FAkAudioDevice::Get()->StopAllSounds();
	}
	else
	{
		UE_LOG(LogNeonMusic, Warning, TEXT("OnWorldBeginTearDown: AK Audio Device not available"));
	}
}

void UNeonMusicSubsystem::OnGamePreExit()
{
	UE_LOG(LogNeonMusic, Log, TEXT("OnGamePreExit: Game is shutting down"));

	if (FAkAudioDevice::Get() && FAkAudioDevice::Get()->IsInitialized())
	{
		UE_LOG(LogNeonMusic, Log, TEXT("OnGamePreExit: Stopping all sounds"));
		FAkAudioDevice::Get()->StopAllSounds();
	}
	else
	{
		UE_LOG(LogNeonMusic, Warning, TEXT("OnGamePreExit: AK Audio Device not available"));
	}
}

/////////////////////////////////////////////////////////////////////////////

APlayerController* UScripNeonPlayerMusicBaseSubsystem::K2_GetPlayerController()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer<ULocalPlayer>();
	if (IsValid(LocalPlayer))
	{
		APlayerController* LocalController = LocalPlayer->GetPlayerController(GetWorld());
		return LocalController;
	}
	return nullptr;
}

void UScripNeonPlayerMusicBaseSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);

	K2_PlayerControllerChanged(NewPlayerController);
}

void UScripNeonPlayerMusicBaseSubsystem::K2_PlayerControllerChanged_Implementation(APlayerController* NewPlayerController)
{
}

bool UScripNeonPlayerMusicBaseSubsystem::PostEvent(const TSoftObjectPtr<UAkAudioEvent>& AudioEvent, AActor* const Actor, bool bStopWhenAttachedObjectDestroyed)
{
	if (UAkAudioEvent* const Event = AudioEvent.LoadSynchronous())
	{
		return Event->PostOnActor(Actor, nullptr, nullptr, nullptr,
			static_cast<AkCallbackType>(0), nullptr, bStopWhenAttachedObjectDestroyed) != AK_INVALID_PLAYING_ID;
	}
	return false;
}

void UScripNeonPlayerMusicBaseSubsystem::SetRTPCValue(const TSoftObjectPtr<UAkRtpc>& RTPCValue, float Value, int32 InterpolationTimeMs, class AActor* Actor)
{
	if (UAkRtpc* const ValueObject = RTPCValue.LoadSynchronous())
	{
		UAkGameplayStatics::SetRTPCValue(ValueObject, Value, InterpolationTimeMs, Actor);	
	}
}
