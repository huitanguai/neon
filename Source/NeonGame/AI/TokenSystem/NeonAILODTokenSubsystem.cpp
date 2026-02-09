// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAILODTokenSubsystem.h"
#include "NeonAITokenSettings.h"
#include "TimerManager.h"
#include "Tools/NeonLogSetting.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Engine/Engine.h"

void UNeonAILODTokenSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    NEON_UE_LOG(this, LogNeonAI, Log,  TEXT("Token Subsystem OnWorldBeginPlay"));

#if WITH_EDITOR
    if (false)
    {
        if ( GetWorld())
        {
            FTimerHandle TimerHandle;
            FTimerDelegate TimerDelegate;
            TimerDelegate.BindUObject(this, &UNeonAILODTokenSubsystem::PrintDebug, 2.f);
            GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDelegate, 2.f, true);
        }
    }
#endif
    
}

void UNeonAILODTokenSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
    ReleaseAllTokens();
    Super::OnWorldEndPlay(InWorld);

    NEON_UE_LOG(this, LogNeonAI, Log,  TEXT("Token Subsystem OnWorldEndPlay"));

#if WITH_EDITOR
    if (false)
    {
        if ( GetWorld() )
        {
            GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
        }
    }
#endif
    
}

bool UNeonAILODTokenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    // 只在服务器和Standalone模式下创建
    UWorld* World = Cast<UWorld>(Outer);
    if (!World)
    {
        World = Outer->GetWorld();
    }
    
    if (!World)
    {
        return false;
    }
    
    // 检查网络模式
    ENetMode NetMode = World->GetNetMode();
    return NetMode == NM_DedicatedServer || 
           NetMode == NM_ListenServer || 
           NetMode == NM_Standalone;
}

UNeonAILODTokenSubsystem* UNeonAILODTokenSubsystem::Get(const UObject* WorldObject)
{
    if (!IsValid(WorldObject))
    {
        return nullptr;
    }

    if (!IsValid(WorldObject->GetWorld()))
    {
        return nullptr;
    }
	
    return WorldObject->GetWorld()->GetSubsystem<UNeonAILODTokenSubsystem>();
}

void UNeonAILODTokenSubsystem::PrintDebug(float DeltaTime)
{
    // 创建一个映射来按Actor分组Token
    TMap<TWeakObjectPtr<AActor>, TArray<FNeonAITokenInfo>> ActorToTokensMap;

    // 按Actor分组所有被占用的Token
    for (const FNeonAITokenInfo& TokenInfo : OccupiedTokens)
    {
        if (TokenInfo.OwnerActor.IsValid())
        {
            ActorToTokensMap.FindOrAdd(TokenInfo.OwnerActor).Add(TokenInfo);
        }
    }

    // 打印每个Actor占用的Token
    for (const TPair<TWeakObjectPtr<AActor>, TArray<FNeonAITokenInfo>>& Pair : ActorToTokensMap)
    {
        if (AActor* Actor = Pair.Key.Get())
        {
            FString ActorName = Actor->GetName();
        
            // 收集该Actor的所有Token信息
            TArray<FString> TokenInfos;
            for (const FNeonAITokenInfo& TokenInfo : Pair.Value)
            {
                TokenInfos.Add(FString::Printf(TEXT("%s(LOD:%d)"), 
                    *TokenInfo.TokenTag.ToString(), 
                    TokenInfo.LODLevel));
            }
        
            // 打印
            NEON_UE_LOG(this, LogNeonAI, Log, TEXT("Actor '%s' 占用Token: %s"), 
                *ActorName,
                *FString::Join(TokenInfos, TEXT(", ")));
        }
    }

    const UNeonAITokenSettings* TokenSettings = UNeonAITokenSettings::Get();

    if (!IsValid(TokenSettings))
    {
        return;
    }
    
    for (const TPair<FGameplayTag, FNeonAITokenLODConfig>& Pair : TokenSettings->TokenLODConfigs)
    {
        for (const FNeonAITokenLODConfigItem& ConfigItem : Pair.Value.MaxTokensPerLOD)
        {
            int32 Remaining = ConfigItem.MaxNumber - GetOccupiedTokenCount(Pair.Key, ConfigItem.LOD);
            NEON_UE_LOG(this, LogNeonAI, Log, TEXT("Token %s LOD %d MaxToken %d Remaining %d"), *Pair.Key.ToString(),ConfigItem.LOD, ConfigItem.MaxNumber, Remaining);
        }
    }
}

bool UNeonAILODTokenSubsystem::OccupyToken(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD)
{
    if (!CanOccupyTokenInternal(TokenTag, OwnerActor, CurrentLOD, true))
    {
        return false;
    }
    
    int32 LODToUse = FMath::Max(CurrentLOD, 0);

    // 创建Token信息
    FNeonAITokenInfo NewToken;
    NewToken.OwnerActor = OwnerActor;
    NewToken.TokenTag = TokenTag;
    NewToken.LODLevel = CurrentLOD;
    
    // 添加到占用列表
    OccupiedTokens.Add(NewToken);
    
    NEON_UE_LOG(this, LogNeonAI, Log, TEXT("OccupyToken Token occupied: %s by %s at LOD %d"), 
           *TokenTag.ToString(), *OwnerActor->GetName(), LODToUse);
    return true;
}

void UNeonAILODTokenSubsystem::ReleaseTokenByActor(AActor* OwnerActor, const FGameplayTag& TokenTag)
{
    if (!IsValid(OwnerActor))
    {
        return;
    }

    if (!TokenTag.IsValid())
    {
        return;
    }
    
    for (TArray<FNeonAITokenInfo>::TIterator it = OccupiedTokens.CreateIterator(); it; ++it)
    {
        if (it->OwnerActor == OwnerActor && it->TokenTag == TokenTag)
        {
            NEON_UE_LOG(this, LogNeonAI, Log, TEXT("ReleaseToken Token released: %s from %s"), 
                   *TokenTag.ToString(), *OwnerActor->GetName());
            it.RemoveCurrent();
        }
    }
    
}

void UNeonAILODTokenSubsystem::ReleaseAllTokensByActor(AActor* OwnerActor)
{
    if (!IsValid(OwnerActor))
    {
        return;
    }
    
    // 移除Actor的所有Token
    for (TArray<FNeonAITokenInfo>::TIterator it = OccupiedTokens.CreateIterator(); it; ++it)
    {
        if (it->OwnerActor == OwnerActor)
        {
            NEON_UE_LOG(this, LogNeonAI, Log, TEXT("All tokens released from %s"), 
                   *OwnerActor->GetName());
            it.RemoveCurrent();
        }
    }
}

bool UNeonAILODTokenSubsystem::CanOccupyToken(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD) const
{
    return CanOccupyTokenInternal(TokenTag, OwnerActor, CurrentLOD, false); 
}

bool UNeonAILODTokenSubsystem::CanOccupyTokenInternal(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD, bool bPrintLog) const
{
    if (!IsValid(OwnerActor))
    {
        if (bPrintLog)
        {
            NEON_UE_LOG(this, LogNeonAI, Warning,  TEXT("Invalid owner actor"));
        }
        return false;
    }
    
    if (!TokenTag.IsValid())
    {
        if (bPrintLog)
        {
            NEON_UE_LOG(this, LogNeonAI, Warning,  TEXT("Invalid token tag"));
        }
        return false;
    }

    // 检查是否已经占用了该Token
    if (FindTokenInfo(OwnerActor, TokenTag) != nullptr)
    {
        if (bPrintLog)
        {
            NEON_UE_LOG(this, LogNeonAI, Warning,  TEXT("Actor already occupies this token type"));
        }
        return false;
    }
    
    int32 LODToUse = FMath::Max(CurrentLOD, 0);
    
    // 获取最大数量和已占用数量
    int32 MaxTokens = GetMaxTokensForLOD(TokenTag, LODToUse);

    if (MaxTokens <= 0)
    {
        if (bPrintLog)
        {
            NEON_UE_LOG(this, LogNeonAI, Error,  TEXT("CurrentLOD %d MaxTokens <= config error!"), CurrentLOD);
        }
        return false;
    }
    
    int32 OccupiedCount = GetOccupiedTokenCount(TokenTag, CurrentLOD);
    
    // 检查是否有可用Token
    if (OccupiedCount >= MaxTokens)
    {
        if (bPrintLog)
        {
            NEON_UE_LOG(this, LogNeonAI, Warning, TEXT("No available tokens for %s at LOD %d"), 
                  *TokenTag.ToString(), LODToUse);
        }
        return false;
    }
    
    return true;
}

int32 UNeonAILODTokenSubsystem::GetAvailableTokens(const FGameplayTag& TokenTag, int32 CurrentLOD) const
{
    if (!TokenTag.IsValid())
    {
        return 0;
    }

    // 如果LOD在不存在永远返回有可用的Token
    if (CurrentLOD < 0)
    {
        return 1;
    }
    
    int32 LODToUse = FMath::Max(CurrentLOD, 0);
    int32 MaxTokens = GetMaxTokensForLOD(TokenTag, LODToUse);
    int32 OccupiedCount = GetOccupiedTokenCount(TokenTag, CurrentLOD);
    
    return FMath::Max(0, MaxTokens - OccupiedCount);
}

TArray<FGameplayTag> UNeonAILODTokenSubsystem::GetOccupiedTokensByActor(AActor* OwnerActor) const
{
    TArray<FGameplayTag> Result;
    
    if (!OwnerActor)
    {
        return Result;
    }

    for (const FNeonAITokenInfo& Token : OccupiedTokens)
    {
        if (Token.OwnerActor == OwnerActor)
        {
            Result.Add(Token.TokenTag);
        }
    }
    
    return Result;
}

void UNeonAILODTokenSubsystem::ReleaseAllTokens()
{
    int32 ReleasedCount = OccupiedTokens.Num();
    OccupiedTokens.Empty();
    
    NEON_UE_LOG(this, LogNeonAI, Log,  TEXT("Released all tokens: %d tokens freed"), ReleasedCount);
}

int32 UNeonAILODTokenSubsystem::GetMaxTokensForLOD(const FGameplayTag& TokenTag, int32 LODLevel) const
{
    const UNeonAITokenSettings* TokenSettings = UNeonAITokenSettings::Get();

    if (!IsValid(TokenSettings))
    {
        return -1;
    }
    
    const FNeonAITokenLODConfig* Config = TokenSettings->TokenLODConfigs.Find(TokenTag);
    
    if (!Config)
    {
        return -1;
    }
    
    const FNeonAITokenLODConfigItem* MaxTokens = Config->MaxTokensPerLOD.FindByPredicate([LODLevel](const FNeonAITokenLODConfigItem& Item)
        {
            return LODLevel == Item.LOD;
        });
    
    if (MaxTokens)
    {
        return MaxTokens->MaxNumber;
    }
    
    // 如果没有找到对应LOD，返回最高的可用配置
    int32 HighestLOD = -1;
    int32 HighestValue = -1; // 默认值

    // 获取最高可以用配置
    for (const FNeonAITokenLODConfigItem& Pair : Config->MaxTokensPerLOD)
    {
        if (Pair.LOD <= LODLevel && Pair.LOD > HighestLOD)
        {
            HighestLOD = Pair.LOD;
            HighestValue = Pair.MaxNumber;
        }
    }
    
    return HighestValue;
}

int32 UNeonAILODTokenSubsystem::GetOccupiedTokenCount(const FGameplayTag& TokenTag, int32 LODLevel) const
{
    int32 Count = 0;
    
    for (const FNeonAITokenInfo& Token : OccupiedTokens)
    {
        if (Token.TokenTag == TokenTag && Token.LODLevel == LODLevel)
        {
            Count++;
        }
    }
    
    return Count;
}

FNeonAITokenInfo* UNeonAILODTokenSubsystem::FindTokenInfo(AActor* OwnerActor, const FGameplayTag& TokenTag)
{
    for (FNeonAITokenInfo& Token : OccupiedTokens)
    {
        if (Token.OwnerActor == OwnerActor && Token.TokenTag == TokenTag)
        {
            return &Token;
        }
    }
    
    return nullptr;
}

const FNeonAITokenInfo* UNeonAILODTokenSubsystem::FindTokenInfo(AActor* OwnerActor, const FGameplayTag& TokenTag) const
{
    for (const FNeonAITokenInfo& Token : OccupiedTokens)
    {
        if (Token.OwnerActor == OwnerActor && Token.TokenTag == TokenTag)
        {
            return &Token;
        }
    }
    
    return nullptr;
}