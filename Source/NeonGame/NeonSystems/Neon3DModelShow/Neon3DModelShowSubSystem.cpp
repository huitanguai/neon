#include "Neon3DModelShowSubSystem.h"
#include "Engine/LevelStreaming.h"

#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"

void UNeon3DModelShowSubSystem::OnNativeInited()
{
	Super::OnNativeInited();
	Destroy3DModelLevel();
}

void UNeon3DModelShowSubSystem::OnNativeDestroy()
{
	Destroy3DModelLevel();
	Super::OnNativeDestroy();
}

void UNeon3DModelShowSubSystem::Create3DModelLevel(const TSoftObjectPtr<UWorld>& LevelAsset)
{
	if (StreamingLevel)
	{
		LevelLoadedEvent.Broadcast(StreamingLevel);
	}
	else
	{
		LevelAsset.LoadAsync(
		FLoadSoftObjectPathAsyncDelegate::CreateLambda([this, LevelAsset](const FSoftObjectPath& InSoftObjectPath, UObject* InObject)
			{
				On3DModelLevelLoaded(LevelAsset);
			}));	
	}
}

void UNeon3DModelShowSubSystem::Destroy3DModelLevel()
{
	if (StreamingLevel)
	{
		if (UWorld* CurrentWorld = GetWorld())
		{
			CurrentWorld->RemoveStreamingLevel(StreamingLevel);
		}
	}
	StreamingLevel = nullptr;
}

void UNeon3DModelShowSubSystem::On3DModelLevelLoaded(const TSoftObjectPtr<UWorld>& LoadedLevel)
{
	if (UWorld* CurrentWorld = GetWorld())
	{
		Destroy3DModelLevel();
		StreamingLevel = NewObject<ULevelStreamingDynamic>(CurrentWorld);
		if (StreamingLevel)
		{
			StreamingLevel->SetWorldAssetByPackageName(LoadedLevel.GetLongPackageFName());	
			StreamingLevel->LevelTransform = FTransform::Identity;
			StreamingLevel->LevelColor = FLinearColor::MakeRandomColor();
			StreamingLevel->SetShouldBeLoaded(true);
			StreamingLevel->SetShouldBeVisible(true);
			CurrentWorld->AddStreamingLevel(StreamingLevel);
			CurrentWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
			if (!StreamingLevel->HasAnyFlags(RF_Transient))
			{
				CurrentWorld->MarkPackageDirty();
			}
			LevelLoadedEvent.Broadcast(StreamingLevel);
		}
	}
}
