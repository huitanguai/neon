#include "NeonAIVolume_FogDoor.h"

#include "MaterialShared.h"
#include "NiagaraComponent.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "Character/LyraCharacter.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/BrushComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

ANeonAIVolume_FogDoor::ANeonAIVolume_FogDoor()
{
	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>("NiagaraComponent");
	NiagaraComponent->SetupAttachment(GetRootComponent(), "Root");

	InsideBrushComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("InsideBrushComponent"));
	InsideBrushComponent->Mobility = EComponentMobility::Static;
	InsideBrushComponent->SetGenerateOverlapEvents(true);
	InsideBrushComponent->SetCanEverAffectNavigation(true);
	InsideBrushComponent->SetupAttachment(GetRootComponent(), "Root");
	InsideBrushComponent->SetIsReplicated(true);
	
	OutsideBrushComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("OutsideBrushComponent"));
	OutsideBrushComponent->Mobility = EComponentMobility::Static;
	OutsideBrushComponent->SetGenerateOverlapEvents(true);
	OutsideBrushComponent->SetCanEverAffectNavigation(false);
	OutsideBrushComponent->SetupAttachment(GetRootComponent(), "Root");
	OutsideBrushComponent->SetIsReplicated(true);
	
	bReplicates = true;
	bNetLoadOnClient = true;
	//前后端都有
}

void ANeonAIVolume_FogDoor::BeginPlay()
{
	Super::BeginPlay();
	InsideBrushComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ANeonAIVolume_FogDoor::OnInsideComponentBeginOverlap);
	OutsideBrushComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ANeonAIVolume_FogDoor::OnOutsideComponentBeginOverlap);
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		OnRep_ActiveFogDoor();
	}
}

void ANeonAIVolume_FogDoor::SetOwnerBoss(ANeonAICharacter* InBoss)
{
	//仅Server 
	if (Boss.Get())
	{
		return;
	}
	
	Boss = InBoss;
	if (Boss.Get())
	{
		if (ANeonAIController* AIController = Cast<ANeonAIController>(Boss->GetController()))
		{
			AIController->GetBehaviorChangeDelegate().AddUniqueDynamic(this, &ANeonAIVolume_FogDoor::OnBossBehaviorTagChange);
		}
		Boss->OnCharacterDeath.AddUniqueDynamic(this, &ANeonAIVolume_FogDoor::OnBossDead);
	}
}

void ANeonAIVolume_FogDoor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bActiveFogDoor, SharedParams);
}

void ANeonAIVolume_FogDoor::OnInsideComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ALyraCharacter* Hero = Cast<ALyraCharacter>(OtherActor))
	{
		if (OtherComp == Hero->GetCapsuleComponent())
		{
			Hero->GetCapsuleComponent()->IgnoreComponentWhenMoving(GetBrushComponent(), false);
		}
	}
}

void ANeonAIVolume_FogDoor::OnOutsideComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ALyraCharacter* Hero = Cast<ALyraCharacter>(OtherActor))
	{
		if (OtherComp == Hero->GetCapsuleComponent())
		{
			Hero->GetCapsuleComponent()->IgnoreComponentWhenMoving(GetBrushComponent(), true);
		}
	}
}

void ANeonAIVolume_FogDoor::OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior,
                                                    FGameplayTag NewBehavior)
{
	//Boss进入战斗状态 才会激活 Boss房雾门
	const UNeonAIBehaviorSettings* BehaviorSetting = GetDefault<UNeonAIBehaviorSettings>();
	if (NewBehavior == BehaviorSetting->BehaviorCombatTag)
	{
		SetFogDoorActive(true);
	}
}

void ANeonAIVolume_FogDoor::OnBossDead(ACharacter* Character)
{
	SetFogDoorActive(false);
}

void ANeonAIVolume_FogDoor::SetFogDoorActive(bool bActive)
{
	//防雾门激活 状态变化
	if (bActiveFogDoor != bActive)
	{
		bActiveFogDoor = bActive;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bActiveFogDoor, this);
		CheckFogDoorOverlap();
		GetBrushComponent()->SetCollisionResponseToChannel(PlayerCollisionChannel, bActiveFogDoor ? ECollisionResponse::ECR_Block : ECollisionResponse::ECR_Overlap);
	}
}

void ANeonAIVolume_FogDoor::CheckFogDoorOverlap()
{
	//如果防雾门被激活时  有玩家正处于这片区域的处理
	if (bActiveFogDoor)
	{
		//门中心Overlap的Actor
		TArray<AActor*> OverlappingActors;
		GetBrushComponent()->GetOverlappingActors(OverlappingActors);
		TArray<UPrimitiveComponent*> OverlappingComponents;
		GetBrushComponent()->GetOverlappingComponents(OverlappingComponents);
        				
		//门内Overlap的Component
		TArray<UPrimitiveComponent*> OverlappingComponentsInside;
		InsideBrushComponent->GetOverlappingComponents(OverlappingComponentsInside);
		
		for (AActor* OverlappingActor : OverlappingActors)
		{
			if (ALyraCharacter* Hero = Cast<ALyraCharacter>(OverlappingActor))
			{
				if (OverlappingComponents.Contains(Hero->GetCapsuleComponent()))
				{
					if (OverlappingComponentsInside.Contains(Hero->GetCapsuleComponent()))
					{
						//胶囊体 同时覆盖 门中心和门内 算作进入门内  挤进门内
						Hero->GetCapsuleComponent()->IgnoreComponentWhenMoving(GetBrushComponent(), false);
					}
					else
					{
						//胶囊体 仅仅在门中心 仍然忽略
						Hero->GetCapsuleComponent()->IgnoreComponentWhenMoving(GetBrushComponent(), true);
					}
				}
			}
		}
	}
}

void ANeonAIVolume_FogDoor::OnRep_ActiveFogDoor()
{
	//客户端效果显示
	NiagaraComponent->SetActive(bActiveFogDoor);
	CheckFogDoorOverlap();
	GetBrushComponent()->SetCollisionResponseToChannel(PlayerCollisionChannel, bActiveFogDoor ? ECollisionResponse::ECR_Block : ECollisionResponse::ECR_Overlap);
}

