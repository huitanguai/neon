// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BaseClasses/ScriptLocalPlayerSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include <AK/SoundEngine/Common/AkTypes.h>

#include "AkRtpc.h"
#include "Engine/World.h"
#include "NeonMusicSubsystem.generated.h"

class UAkAudioEvent;

DECLARE_LOG_CATEGORY_EXTERN(LogNeonMusic, Log, All);

UCLASS(config = Game, defaultconfig)
class NEONGAME_API UNeonMusicSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonMusicSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Music System");
	}

	// 地图音乐配置表
	UPROPERTY(config, EditAnywhere, Category = "Music Data")
	TSoftObjectPtr<UDataTable> MapMusicDataTable;

	// 默认背景音乐
	UPROPERTY(config, EditAnywhere, Category = "Music Data")
	TSoftObjectPtr<UAkAudioEvent> DefaultBackgroundMusic;
	
	UPROPERTY(config, EditAnywhere, Category = "Perspective")
	TSoftObjectPtr<UAkAudioEvent> FirstPersonEvent;

	UPROPERTY(config, EditAnywhere, Category = "Perspective", meta = (ToolTip = "Teammate combat music"))
	TSoftObjectPtr<UAkAudioEvent> SecondPersonEvent;

	UPROPERTY(config, EditAnywhere, Category = "Perspective", meta = (ToolTip = "Enemy combat music"))
	TSoftObjectPtr<UAkAudioEvent> ThirdPersonEvent;
	
	UPROPERTY(config, EditAnywhere, Category = "Perspective")
	TSoftObjectPtr<UAkAudioEvent> FirstPersonHitEvent;

	UPROPERTY(config, EditAnywhere, Category = "Perspective", meta = (ToolTip = "Teammate hit reaction music"))
	TSoftObjectPtr<UAkAudioEvent> SecondPersonHitEvent;
	
	static const UNeonMusicSettings* Get()
	{
		return GetDefault<UNeonMusicSettings>();
	}
};

USTRUCT(BlueprintType)
struct FNeonMusicData : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	FString DevComment;

	UPROPERTY(EditAnywhere)
	FString MapPath;

	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UAkAudioEvent> BackgroundMusic;
};

UCLASS()
class NEONGAME_API UNeonMusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, Category = "Neon|Music")
	void PlayCurrentBackgroundMusic();
    
private:
	FDelegateHandle LevelChangedHandle;
	
	void UpdateBackgroundMusic(const FString& MapPath);

	
	void OnWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params);

	UPROPERTY()
	TSoftObjectPtr<UAkAudioEvent> CurrentBackgroundMusic;

	UPROPERTY()
	TObjectPtr<UAkAudioEvent> LoadedBackgroundMusic;

private:
	void OnWorldBeginTearDown(UWorld* World);

	void OnGamePreExit();
};

/////////////////////////////////////////////////////////////////////////////

//UCLASS(config = Game, defaultconfig)
//class NEONGAME_API UScriptNeonPlayerMusicBaseSettings : public UDeveloperSettings
//{
//	GENERATED_BODY()
//
//public:
//	//UNeonPlayerMusicSettings()
//	//{
//	//	CategoryName = TEXT("Game");
//	//	SectionName = TEXT("Player Music System");
//	//}
//
//};


UCLASS(Abstract)
class NEONGAME_API UScripNeonPlayerMusicBaseSubsystem : public UScriptLocalPlayerSubsystem
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable)
	APlayerController* K2_GetPlayerController();

	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	UFUNCTION(BlueprintNativeEvent)
	void K2_PlayerControllerChanged(APlayerController* NewPlayerController);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic")
	bool PostEvent(const TSoftObjectPtr<UAkAudioEvent>& AudioEvent, AActor* const Actor = nullptr, bool bStopWhenAttachedObjectDestroyed = false);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Audiokinetic")
	void SetRTPCValue(const TSoftObjectPtr<UAkRtpc>& RTPCValue, float Value, int32 InterpolationTimeMs, class AActor* Actor);
};