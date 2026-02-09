// Fill out your copyright notice in the Description page of Project Settings.


#include "USkillRadialForceComponent.h"

#include "NiagaraFunctionLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

class UMovementComponent;

void UUSkillRadialForceComponent::RemoveMonster(TWeakObjectPtr<ANeonAICharacter> MonsterPtr, bool bRestoreAvoidance)
{
    // 1. 尝试恢复回避状态（如果要求，且怪物还活着）
    if (bRestoreAvoidance)
    {
        if (ANeonAICharacter* LiveMonster = MonsterPtr.Get())
        {
            if (UNeonAICharacterMovementComponent* MovementComp = LiveMonster->GetAIMovementComponent())
            {
                MovementComp->SetAvoidanceEnabled(true);
                TWeakObjectPtr<UCapsuleComponent> CC = LiveMonster->GetCapsuleComponent();
                if (CC.Get())
                {
                    CC->SetCollisionResponseToChannel(ECollisionChannel::ECC_GameTraceChannel9,ECR_Ignore);
                }
            }
        }
    }

    // 2. 销毁特效组件
    if (UNiagaraComponent** CompPtr = MonsterConnectionMap.Find(MonsterPtr))
    {
        UNiagaraComponent* CompToRemove = *CompPtr;
        if (IsValid(CompToRemove))
        {
            CompToRemove->DestroyComponent();
        }
        // 3. 从 Map 中移除该条目
        MonsterConnectionMap.Remove(MonsterPtr);
    }
}
void UUSkillRadialForceComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // 处理组件不再激活的情况：清理所有连接和状态
    if (!IsActive())
    {
        TArray<TWeakObjectPtr<ANeonAICharacter>> Keys;
        MonsterConnectionMap.GetKeys(Keys);
        for (auto& Key : Keys)
        {
            // 调用 RemoveMonster 并传入 true，让它负责恢复状态
            RemoveMonster(Key, true);
        }
        // MonsterConnectionMap 已经在循环里 Remove 空了，不需要再 Empty()
        ConnectedMonsters.Empty();
        return;
    }
    
    const FVector Origin = GetComponentLocation();
    TArray<FOverlapResult> Overlaps;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(AddForceOverlap), false);
    if (bIgnoreOwningActor)
    {
        Params.AddIgnoredActor(GetOwner());
    }
    GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, CollisionObjectQueryParams, FCollisionShape::MakeSphere(Radius), Params);

    // 1. 收集当前帧检测到的所有潜在目标
    TSet<TWeakObjectPtr<ANeonAICharacter>> CurrentFrameOverlaps;
    TArray<TWeakObjectPtr<ANeonAICharacter>> PotentialNewTargets;

    for (auto Overlap : Overlaps)
    {
        if (ANeonAICharacter* AI = Cast<ANeonAICharacter>(Overlap.GetActor()))
        {
            // [NEW] Level Check: 如果怪物等级 >= 4，则忽略该怪物。
            const int32 Level =  uint32(AI->GetMonsterSizeType());
            if (Level >= IgnoreAILevelThreshold)
            {
                // 如果它之前被连接，稍后的 CleanupInvalidConnections 会自动清理它。
                continue;
            }
            TWeakObjectPtr<ANeonAICharacter> WeakAI(AI);
            if (WeakAI.IsValid())
            {
                CurrentFrameOverlaps.Add(WeakAI);
                if (!MonsterConnectionMap.Contains(WeakAI))
                {
                    PotentialNewTargets.AddUnique(WeakAI);
                }
            }
        }
    }
    // [NEW] 对潜在新目标数组进行排序
    // 我们利用 TWeakObjectPtr 可以直接比较的特性来进行排序。
    // 这会使得 AddUnique 的结果按照内存地址从小到大的顺序排列，从而让加入的顺序变得确定。
    PotentialNewTargets.Sort(
        [](const TWeakObjectPtr<ANeonAICharacter>& A, const TWeakObjectPtr<ANeonAICharacter>& B)
        {
            return GetTypeHash(A) < GetTypeHash(B); 
        });
    // 2. 清理已经失效的连接 (死亡或离开范围)
    CleanupInvalidConnections(CurrentFrameOverlaps);
    
    // 3. 核心逻辑：处理新增目标并应用数量限制
    int32 SlotsAvailable = (MaxAffectedMonsters > 0) ? (MaxAffectedMonsters - MonsterConnectionMap.Num()) : INDEX_NONE;
    TArray<TWeakObjectPtr<ANeonAICharacter>> FinalNewTargetsForThisFrame;

    // 挑选新目标 (省略了部分无变化的逻辑代码...)
    if (SlotsAvailable == INDEX_NONE)
    {
        FinalNewTargetsForThisFrame = PotentialNewTargets;
    }
    else if (SlotsAvailable > 0)
    {
        for (int32 i = 0; i < PotentialNewTargets.Num() && SlotsAvailable > 0; ++i)
        {
            FinalNewTargetsForThisFrame.Add(PotentialNewTargets[i]);
            SlotsAvailable--;
        }
    }

    // 为新目标创建特效组件并加入 Map
    for (auto& NewTargetPtr : FinalNewTargetsForThisFrame)
    {
        ANeonAICharacter* HitMonsterPtr = NewTargetPtr.Get();
        if (IsValid(HitMonsterPtr))
        {
            if (ConnectionVFXSystem)
            {
                UNiagaraComponent* ConnectionComp = UNiagaraFunctionLibrary::SpawnSystemAttached(ConnectionVFXSystem, this, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
                MonsterConnectionMap.Add(NewTargetPtr, ConnectionComp); // Comp 可能为 null
            }
            else
            {
                MonsterConnectionMap.Add(NewTargetPtr, nullptr); // 没有特效资源也占位
            }
        }
    }
    // 在每帧开始时清空队列，重新填充
    ConnectedMonsters.Reset();

    // 4. 遍历 Map，同时处理特效更新和施加力
    for (auto It = MonsterConnectionMap.CreateIterator(); It; ++It)
    {
        TWeakObjectPtr<ANeonAICharacter> MonsterWeakPtr = It.Key();
        ANeonAICharacter* HitMonster = MonsterWeakPtr.Get();

        if (IsValid(HitMonster)) 
        {
            // a. 加入到当前帧的公开队列中
            ConnectedMonsters.Add(HitMonster);

            // b. 处理特效更新逻辑（如果组件存在）
            UNiagaraComponent* ConnectionComp = It.Value();
            if (IsValid(ConnectionComp))
            {
                ConnectionComp->SetVectorParameter(VFXTargetParameterName, HitMonster->GetMesh()->GetSocketLocation("pelvis"));
            }
            
            // c.处理施加力的逻辑（现在它会被正确执行了）
            if (UNeonAICharacterMovementComponent* MovementComp = HitMonster->GetAIMovementComponent())
            {
                float MaxSpeed = MovementComp->GetMaxSpeed();
                if (FMath::IsNearlyZero(MaxSpeed))
                {
                    continue;
                }
                AActor* OwnerActor = GetOwner();
                if (!IsValid(OwnerActor)) continue;

                if (AnchorCurveFloat)
                {
                    float Dis = FVector::Distance(HitMonster->GetActorLocation(),GetOwner()->GetActorLocation());
                    float ForceStr = AnchorCurveFloat->GetFloatValue(Dis / 100.f); 
                    FVector Dir = (HitMonster->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal() * ForceStr / MaxSpeed;
                    HitMonster->AddMovementInput(Dir);
                    // 确保被力作用时禁用回避，防止互相推挤抖动
                    MovementComp->SetAvoidanceEnabled(false);
                    TWeakObjectPtr<UCapsuleComponent> CC = HitMonster->GetCapsuleComponent();
                    if (CC.Get())
                    {
                        CC->SetCollisionResponseToChannel(ECollisionChannel::ECC_GameTraceChannel9,ECR_Block);
                    }
                }
            }
        }
    }
}
void UUSkillRadialForceComponent::DestroyComponent(bool bPromoteChildren)
{
	Super::DestroyComponent(bPromoteChildren);
    // [MODIFIED] 使用统一的清理逻辑
    TArray<TWeakObjectPtr<ANeonAICharacter>> MonstersToRemove;
    MonsterConnectionMap.GetKeys(MonstersToRemove);
    for (auto& MonsterPtr : MonstersToRemove)
    {
        RemoveMonster(MonsterPtr, true); // true 表示恢复 Avoidance
    }
    MonsterConnectionMap.Empty();
    
}


// 辅助函数实现：清理无效的连接
// 传入 CurrentFrameOverlaps 用于对比哪些怪物离开了范围
void UUSkillRadialForceComponent::CleanupInvalidConnections(const TSet<TWeakObjectPtr<ANeonAICharacter>>& CurrentFrameOverlaps)
{
    TArray<TWeakObjectPtr<ANeonAICharacter>> MonstersToRemove;

    for (auto It = MonsterConnectionMap.CreateConstIterator(); It; ++It)
    {
        const TWeakObjectPtr<ANeonAICharacter>& MonsterWeakPtr = It.Key();
        
        // 条件：怪物已死 OR 怪物活着但离开范围
        if (!MonsterWeakPtr.IsValid() || !CurrentFrameOverlaps.Contains(MonsterWeakPtr))
        {
            MonstersToRemove.Add(MonsterWeakPtr);
        }
    }

    for (const auto& MonsterToRemove : MonstersToRemove)
    {
        // [KEY POINT] 智能调用：如果怪物指针还 IsValid，说明是活着离开的，传入 true 恢复状态；
        // 如果已经 IsValid 为 false，说明是死了，传入 false 不需要恢复。
        RemoveMonster(MonsterToRemove, MonsterToRemove.IsValid());
    }
}
