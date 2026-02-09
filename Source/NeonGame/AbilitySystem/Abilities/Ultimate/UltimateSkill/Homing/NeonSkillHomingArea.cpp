#include "NeonSkillHomingArea.h"
#include "Character/LyraCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystem/Abilities/Ultimate/NeonStageMissileDataAsset.h"

static TAutoConsoleVariable<bool> CVarNeonHomingAreaDrawDebug(TEXT("Ultimate.HomingAreaDrawDebug"),false, TEXT("Draw Trace And HitData"));

void FSkillHomingAreaHitDatArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	for (int i = 0; i < AddedIndices.Num(); ++i)
	{
		int32 Index = AddedIndices[i];
		if (AllHitData.IsValidIndex(Index))
		{
			EventHitDataAdd.Broadcast(AllHitData[Index]);
		}
	}
}

ANeonSkillHomingArea::ANeonSkillHomingArea()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	//bOnlyRelevantToOwner = true;
	// 创建碰撞胶囊体并将其设置为根组件
	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	RootComponent = CollisionCapsule;
}

void ANeonSkillHomingArea::BeginPlay()
{
	Super::BeginPlay();
	
	// 设置阵营ID, 用于伤害计算
	if (ALyraCharacter* NeonPawn = Cast<ALyraCharacter>(GetOwner()))
	{
		SetGenericTeamId(NeonPawn->GetGenericTeamId());
	}

	if (HasAuthority())
	{
		if (GetNetMode() != NM_Standalone)
		{
			if (CollisionCapsule)
			{
				CollisionCapsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}

		// 监听事件
		if (MissileConfig)
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			LaunchEventHandle = MessageSubsystem.RegisterListener(MissileConfig->LaunchEventTag, this, &ThisClass::OnLaunchEvent);
		}
	}
	
	AllHitData.EventHitDataAdd.AddDynamic(this,&ThisClass::OnHitDataItemAdded);
}

void ANeonSkillHomingArea::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANeonSkillHomingArea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonSkillHomingArea::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, AutoHomingMissile);
	DOREPLIFETIME(ThisClass, bMissileLanded);
	
	FDoRepLifetimeParams RepLifetimeParams;
	RepLifetimeParams.bIsPushBased = true;
	RepLifetimeParams.Condition = ELifetimeCondition::COND_SkipOwner;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AllHitData, RepLifetimeParams);
}

void ANeonSkillHomingArea::CacheMissileInst(AActor* MissileInst)
{
	if (HasAuthority() && IsValid(MissileInst))
	{
		AutoHomingMissile = MissileInst;
	}
}

void ANeonSkillHomingArea::OnLaunchEvent(FGameplayTag Channel, const FMissileLaunchEvent& Payload)
{
	// 装置降落完毕事件, 需要考虑同个玩家短时间内释放两个
	if (Payload.MissileType==EEmitPayload::AutoHoming && Payload.MissileStage==ENeonMissileStage::Complete && Payload.MissilePtr==AutoHomingMissile.Get())
	{
		bMissileLanded = true;
		OnStateChanged();
	}
}

void ANeonSkillHomingArea::OnStateChanged()
{
	if (bMissileLanded)
	{
		// 基本逻辑

		// 脚本钩子函数
		ScriptOnMissileLanded();
	}
}

bool ANeonSkillHomingArea::CanDrawDebug() const
{
	return CVarNeonHomingAreaDrawDebug.GetValueOnGameThread();
}

void ANeonSkillHomingArea::AddHitDataToRep(FSkillHomingAreaHitDatItem HitData)
{
	AllHitData.AllHitData.Add(HitData);
	AllHitData.MarkArrayDirty();
}
