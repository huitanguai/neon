// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISpawnLevelActor.h"



void AScriptNeonAISpawnLevelInstance::SetLevelMap(TSoftObjectPtr<UWorld> LocalWorldAsset)
{
	//if (!LocalWorldAsset)
	//	return;
	/* ---------- 1. 运行时（包括 PIE）统一走异步 ---------- */
	UE_LOG(LogTemp, Log, TEXT("[AScriptNeonAISpawnLevelInstance]: SetLevelMap"));
	if (GetWorld()->IsPlayInEditor() || GetWorld()->IsGameWorld())
	{
		//UnloadLevelInstance();      // 先卸载旧关卡
		SetWorldAsset(LocalWorldAsset);
#if UE_BUILD_SHIPPING || UE_BUILD_DEVELOPMENT || UE_BUILD_TEST
        if (GetWorld()->IsPlayInEditor() || GetWorld()->IsGameWorld())
        {

            if (!LocalWorldAsset)
            {
                UE_LOG(LogTemp, Warning, TEXT("LocalWorldAsset is null!"));
                //return;
            }

            // 获取关卡的完整路径
            FString LevelPackage = LocalWorldAsset.GetLongPackageName();
            UE_LOG(LogTemp, Log, TEXT("Loading level: %s"), *LevelPackage);

            // 使用 ULevelStreamingDynamic 同步加载
            bool bLoadSuccess = false;
            DynamicLevel = ULevelStreamingDynamic::LoadLevelInstance(
                GetWorld(),                    // WorldContext
                LevelPackage,                  // 关卡完整路径
                GetActorLocation(),            // 位置
                GetActorRotation(),            // 旋转
                bLoadSuccess,                  // 输出：是否成功
                TEXT(""),                      // 可选名称覆盖
                ULevelStreamingDynamic::StaticClass(), // 流式关卡类
                false                          // 不作为临时包
            );

            if (bLoadSuccess && DynamicLevel)
            {
                // 关键配置：确保关卡可见并立即加载
                DynamicLevel->SetShouldBeVisible(true);
                DynamicLevel->SetShouldBeLoaded(true);
                //DynamicLevel->bLocked = true;
                DynamicLevel->bShouldBlockOnLoad = true;  // 同步阻塞加载

                // 立即刷新关卡流
                GetWorld()->FlushLevelStreaming();

                UE_LOG(LogTemp, Log, TEXT("Level loaded successfully via ULevelStreamingDynamic"));

            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("Failed to load level: %s"), *LevelPackage);
            }

            UE_LOG(LogTemp, Log, TEXT("[AScriptNeonAISpawnLevelInstance]: SetLevelMap finish"));
            return;
        }
#else

		LoadLevelInstance();
#endif
		UE_LOG(LogTemp, Log, TEXT("[AScriptNeonAISpawnLevelInstance]: SetLevelMap finish"));

		return;
	}
#if WITH_EDITOR
	ALevelInstance* Actor = this;
	Actor->Modify();
	//Actor->PostEditChange();
	Actor->SetWorldAsset(LocalWorldAsset);

	FProperty* Property = Actor->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(AScriptNeonAISpawnLevelInstance, WorldAsset));
	//FEditPropertyChain PropertyChain;
	//PropertyChain.SetActivePropertyNode(Property);
	FPropertyChangedEvent ChangedEvent(Property);
	//FPropertyChangedChainEvent ChangedChainEvent(PropertyChain, ChangedEvent);
	//Actor->PostEditChangeChainProperty(ChangedChainEvent);
	Actor->PostEditChangeProperty(ChangedEvent);
	//PreEditChange(Property);
	//Actor->OnLevelInstanceLoaded();

	Actor->MarkPackageDirty();

#endif //WITH_EDITOR
}

void AScriptNeonAISpawnLevelInstance::UnSetLevelMap()
{
    if (DynamicLevel && GetWorld())
    {
        GetWorld()->RemoveStreamingLevel(DynamicLevel);
    }
        
}
// Sets default values
AScriptNeonAISpawnLevelActor::AScriptNeonAISpawnLevelActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
//void AScriptNeonAISpawnLevelActor::BeginPlay()
//{
//	Super::BeginPlay();
//	
//}

// Called every frame
void AScriptNeonAISpawnLevelActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AScriptNeonAISpawnLevelActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (!IsUnreachable())
	{
		BP_PostInitializeComponents();
	}
}

void AScriptNeonAISpawnLevelActor::SpawnLevels_Implementation()
{
}

void AScriptNeonAISpawnLevelActor::SpawnSecondLevels_Implementation()
{
}

void AScriptNeonAISpawnLevelActor::SetGlobalSeed_Implementation(int Seed)
{
}

void AScriptNeonAISpawnLevelActor::SetModeMapDifficultID_Implementation(int32 Difficulty)
{
}

void AScriptNeonAISpawnLevelActor::SetPOILocationCSVPath_Implementation(const FString& CSVPath)
{
}

//void AScriptNeonAISpawnLevelActor::GeneratePOIScatter_Implementation()
//{
//}

