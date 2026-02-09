// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameplayDebuggerCategory_NeonAIHatred.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "DrawDebugHelpers.h"
#include "CanvasItem.h"

#include "AI/NeonAILog.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Hatred/NeonAIHatredBucket.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "Engine/PackageMapClient.h"

namespace FGameplayDebuggerCategoryTweakables
{
    bool bDrawHatredDebugTargets = true;
    float HatredDebugDrawDuration = 0.0f;  // 0.0为单帧显示
    bool bShowFullHatredData = false;
}

namespace
{
    FAutoConsoleVariableRef CVars_GameplayDebuggerCategory_Hatred[] = {
        FAutoConsoleVariableRef(TEXT("ai.debug.hatred.DrawTargets"), FGameplayDebuggerCategoryTweakables::bDrawHatredDebugTargets, TEXT("是否绘制仇恨目标调试图形"), ECVF_Default),
        FAutoConsoleVariableRef(TEXT("ai.debug.hatred.DrawDuration"), FGameplayDebuggerCategoryTweakables::HatredDebugDrawDuration, TEXT("仇恨目标调试绘制持续时间"), ECVF_Default),
        FAutoConsoleVariableRef(TEXT("ai.debug.hatred.ShowFullData"), FGameplayDebuggerCategoryTweakables::bShowFullHatredData, TEXT("显示完整的仇恨数据"), ECVF_Default)
    };
}

FGameplayDebuggerCategory_NeonAIHatred::FGameplayDebuggerCategory_NeonAIHatred()
{
    //CategoryName = TEXT("NeonAIHatred");
    bShowOnlyWithDebugActor = false;

    SetDataPackReplication<FRepData>(&DataPack);
}

TSharedRef<FGameplayDebuggerCategory> FGameplayDebuggerCategory_NeonAIHatred::MakeInstance()
{
    return MakeShared<FGameplayDebuggerCategory_NeonAIHatred>();
}

void FGameplayDebuggerCategory_NeonAIHatred::FRepData::Serialize(FArchive& Ar)
{
    Ar << OwnerName;
    Ar << PawnName;
    Ar << bIsHatredComponentValid;
    Ar << bIsHatredBucketValid;
    Ar << HatredConfigName;
    Ar << BucketNames;
    Ar << BucketDescriptions;
    Ar << MainTargetName;
    Ar << MainTargetType;
    Ar << MainTargetDetectionMode;
    Ar << MainTargetLocation;
    Ar << MainTargetScore;
    // Ar << PotentialTargetsCount;
    // Ar << CachedSightActorsCount;
    // Ar << CachedDamageActorsCount;
    // Ar << BroadcastActorsCount;
    // Ar << TargetSelectDistanceLimit;
    // Ar << MaxTrackTimeOfTarget;
    Ar << TargetNetworkGUID;
}

void FGameplayDebuggerCategory_NeonAIHatred::CollectData(APlayerController* OwnerPC, AActor* DebugActor)
{
    APawn* MyPawn = Cast<APawn>(DebugActor);
    DataPack.PawnName = MyPawn ? MyPawn->GetHumanReadableName() : TEXT("{red}无选中的Pawn");
    
    AAIController* MyController = MyPawn ? Cast<AAIController>(MyPawn->Controller) : nullptr;
    ANeonAIController* NeonAIController = Cast<ANeonAIController>(MyController);
    
    if (NeonAIController && IsValid(NeonAIController))
    {
        DataPack.OwnerName = NeonAIController->GetName();
        
        UNeonAIHatredComponent* HatredComponent = NeonAIController->GetAIHatredComponent();
        if (HatredComponent && IsValid(HatredComponent))
        {
            DataPack.bIsHatredComponentValid = true;
            DataPack.bIsHatredBucketValid = HatredComponent->IsHatredBucketValid();
            
            // 收集仇恨配置信息
            if (const UNeonAIHatredConfig* HatredConfig = HatredComponent->TryGetHatredConfig())
            {
                DataPack.HatredConfigName = HatredConfig->GetName();
            }
            else
            {
                DataPack.HatredConfigName = TEXT("未配置仇恨资源");
            }
            
            // 收集桶数据
            DataPack.BucketNames.Reset();
            DataPack.BucketDescriptions.Reset();
            
            if (DataPack.bIsHatredBucketValid)
            {
                for (const FNeonAIHatredBucket& Bucket : HatredComponent->GetHatredBuckets())
                {
                    if (Bucket.IsValidBucket())
                    {
                        DataPack.BucketNames.Add(FString::Printf(TEXT("桶 #%d: %s"), 
                            static_cast<int32>(Bucket.Type), 
                            *UEnum::GetValueAsString(TEXT("/Script/NeonGame.ENeonAIHatredBucketType"), Bucket.Type)));
                        
                        FString BucketDesc = Bucket.GetDebugString();
                        if (!BucketDesc.IsEmpty())
                        {
                            DataPack.BucketDescriptions.Add(BucketDesc);
                        }
                        else
                        {
                            DataPack.BucketDescriptions.Add(TEXT("空"));
                        }
                    }
                }
                
                // 主目标信息
                const FNeonAIHatredTargetRuntimeData& HighestHatredRuntimeData = HatredComponent->GetHighestHatredTargetRuntimeData();
                if (HighestHatredRuntimeData.IsValid())
                {
                    AActor* TargetActor = HighestHatredRuntimeData.TargetActor.Get();
                    DataPack.MainTargetName = IsValid(TargetActor) ? TargetActor->GetName() : TEXT("无效");
                    DataPack.MainTargetScore = HighestHatredRuntimeData.HatredScore;
                    DataPack.MainTargetLocation = HighestHatredRuntimeData.TargetLocation;
                    DataPack.MainTargetDetectionMode = StaticEnum<ENeonAIEnemyDetectionMode>()->GetNameStringByIndex(static_cast<int32>(HighestHatredRuntimeData.EnemyDetectionMode));
                }
                else
                {
                    DataPack.MainTargetName = TEXT("无目标");
                    DataPack.MainTargetScore = 0.0f;
                }
            }
            
            // 传统仇恨系统数据
            // DataPack.PotentialTargetsCount = HatredComponent->PotentialTargets.Num();
            // DataPack.CachedSightActorsCount = HatredComponent->CachePerceptedSightActors.Num();
            // DataPack.CachedDamageActorsCount = HatredComponent->CachePerceptedDamageActors.Num();
            // DataPack.BroadcastActorsCount = HatredComponent->CacheBroadcastActors.Num();
            // DataPack.TargetSelectDistanceLimit = HatredComponent->TargetSelectDistanceLimit;
            // DataPack.MaxTrackTimeOfTarget = HatredComponent->MaxTrackTimeOfTarget;
        }
        else
        {
            DataPack.bIsHatredComponentValid = false;
            DataPack.bIsHatredBucketValid = false;
            DataPack.MainTargetName = TEXT("无仇恨组件");
        }
    }
    else
    {
        DataPack.OwnerName = TEXT("无Controller");
        DataPack.bIsHatredComponentValid = false;
        DataPack.bIsHatredBucketValid = false;
    }

    ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(MyPawn);
    if (IsValid(NeonAICharacter))
    {
        DataPack.TargetNetworkGUID = NeonAICharacter->GetNetworkGUID();
    }
}

void FGameplayDebuggerCategory_NeonAIHatred::DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext)
{
    UWorld* World = CanvasContext.GetWorld();
    APawn* SelectedPawn = Cast<APawn>(FindLocalDebugActor());
    
    // 设置分类是否显示名称的条件
    bShowCategoryName = DataPack.bIsHatredComponentValid;
    
    if (FGameplayDebuggerCategoryTweakables::bDrawHatredDebugTargets && DataPack.bIsHatredComponentValid)
    {
        float DrawDuration = FGameplayDebuggerCategoryTweakables::HatredDebugDrawDuration;
        
        // 绘制主要目标
        if (!DataPack.MainTargetName.Equals(TEXT("无目标")) && !DataPack.MainTargetName.Equals(TEXT("无效")))
        {
            FColor MainTargetColor = FColor::Red;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
            DrawDebugSphere(World, DataPack.MainTargetLocation, 50.0f, 16, MainTargetColor, false, DrawDuration, 0, 2.0f);
            DrawDebugLine(World, SelectedPawn ? SelectedPawn->GetActorLocation() : FVector::ZeroVector, 
                         DataPack.MainTargetLocation, MainTargetColor, false, DrawDuration, 0, 3.0f);
#endif
        }
    }
    
    // 绘制文本信息
    if (DataPack.bIsHatredComponentValid)
    {
        CanvasContext.Printf(TEXT("AI: {yellow}%s"), *DataPack.OwnerName);
        CanvasContext.Printf(TEXT("Pawn: {yellow}%s"), *DataPack.PawnName);
        CanvasContext.Printf(TEXT("仇恨配置: {yellow}%s"), *DataPack.HatredConfigName);
        CanvasContext.Printf(TEXT("桶系统: {%s}%s"), 
                            DataPack.bIsHatredBucketValid ? TEXT("green") : TEXT("red"), 
                            DataPack.bIsHatredBucketValid ? TEXT("有效") : TEXT("无效"));
        
        // 主目标信息
        CanvasContext.Printf(TEXT("主要目标: {yellow}%s {white}分数: {yellow}%.2f"), 
                            *DataPack.MainTargetName, DataPack.MainTargetScore);
        
        if (!DataPack.MainTargetName.Equals(TEXT("无目标")) && !DataPack.MainTargetName.Equals(TEXT("无效")))
        {
            CanvasContext.Printf(TEXT("目标状态: {yellow}%s {white}位置: {yellow}(%.1f, %.1f, %.1f)"), 
                                *DataPack.MainTargetDetectionMode,
                                DataPack.MainTargetLocation.X, DataPack.MainTargetLocation.Y, DataPack.MainTargetLocation.Z);
        }
        
        // 传统仇恨系统数据
        // CanvasContext.Printf(TEXT("仇恨列表: {yellow}%d {white}视觉: {yellow}%d {white}伤害: {yellow}%d {white}广播: {yellow}%d"), 
        //                     DataPack.PotentialTargetsCount, DataPack.CachedSightActorsCount, 
        //                     DataPack.CachedDamageActorsCount, DataPack.BroadcastActorsCount);
        //
        // CanvasContext.Printf(TEXT("索敌范围: {yellow}%.1f {white}追踪时间: {yellow}%.1f秒"), 
        //                     DataPack.TargetSelectDistanceLimit, DataPack.MaxTrackTimeOfTarget);
        
        // 显示详细的桶数据
        if (FGameplayDebuggerCategoryTweakables::bShowFullHatredData && DataPack.bIsHatredBucketValid)
        {
            CanvasContext.Printf(TEXT("{white}----------仇恨桶详情----------"));
            for (int32 i = 0; i < DataPack.BucketNames.Num(); ++i)
            {
                CanvasContext.Printf(TEXT("{yellow}%s"), *DataPack.BucketNames[i]);
                
                if (i < DataPack.BucketDescriptions.Num())
                {
                    TArray<FString> DescLines;
                    DataPack.BucketDescriptions[i].ParseIntoArrayLines(DescLines);
                    
                    for (const FString& Line : DescLines)
                    {
                        if (!Line.IsEmpty())
                        {
                            FString FormattedLine = FString::Printf(TEXT("  %s"), *Line);
                            CanvasContext.Printf(TEXT("{white}%s"), *FormattedLine);
                        }
                    }
                }
            }
        }
    }
    else
    {
        CanvasContext.Printf(TEXT("{red}无可用的仇恨组件"));
    }

    ANeonAICharacter* MainTargetActor = nullptr;
    if (World && DataPack.TargetNetworkGUID.IsValid())
    {
        // 获取当前世界的NetDriver
        UNetDriver* NetDriver = World->GetNetDriver();
        if (NetDriver)
        {
            // 获取服务器上的目标Actor
            MainTargetActor = Cast<ANeonAICharacter>(NetDriver->GuidCache->GetObjectFromNetGUID(DataPack.TargetNetworkGUID, true));
        }
    }
    if (IsValid(MainTargetActor))
    {
        CanvasContext.Printf(TEXT("{white}----------Client VMM详情----------"));
        CanvasContext.Printf(TEXT("Gait: {yellow}%s"), *MainTargetActor->GetCurrentGaitGameplayTag().ToString());
        CanvasContext.Printf(TEXT("Rotation: {yellow}%s"), *MainTargetActor->GetCurrentRotationModeGameplayTag().ToString());
        CanvasContext.Printf(TEXT("Stance: {yellow}%s"), *MainTargetActor->GetCurrentStanceGameplayTag().ToString());
        if (const auto CMC = Cast<UNeonAICharacterMovementComponent>(MainTargetActor->GetCharacterMovement()))
        {
            CanvasContext.Printf(TEXT("Input: {yellow}%d"), static_cast<int32>(CMC->InputDirection));
        }
    }
}

#endif // WITH_GAMEPLAY_DEBUGGER_MENU 