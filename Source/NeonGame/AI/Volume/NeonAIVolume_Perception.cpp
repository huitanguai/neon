#include "NeonAIVolume_Perception.h"

#include "NeonAIVolume_BossArea.h"
#include "NeonAIVolume_BossDoor.h"
#include "NeonAIVolume_FogDoor.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Character/LyraCharacter.h"

ANeonAIVolume_Perception::ANeonAIVolume_Perception()
{
	OnActorBeginOverlap.AddDynamic(this, &ANeonAIVolume_Perception::OnOverlapBegin);
	OnActorEndOverlap.AddDynamic(this, &ANeonAIVolume_Perception::OnOverlapEnd);
	bReplicates = false;
	bNetLoadOnClient = false;

	//仅服务器有
}

void ANeonAIVolume_Perception::BeginPlay()
{
	Super::BeginPlay();
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		for (auto& OwnerMonster : OwnerAiCharacters)
		{
			if (IsValid(OwnerMonster))
			{
				for (auto& EnterHero : OverlapHeroes)
				{
					//隐身技能会清除Boss对玩家的仇恨
					if (IsValid(EnterHero))
					{
						AddPotentialTarget(OwnerMonster, EnterHero);
					}
				}
			}
		}
	}), 2.0f, true);
}


void ANeonAIVolume_Perception::OnOverlapBegin(AActor* OverlappedActor, AActor* OtherActor)
{
	if (ANeonAICharacter* AiCharacter = Cast<ANeonAICharacter>(OtherActor); AiCharacter && InVolumeOrWorld)
	{
		if (AiCharacter->GetAITag() == OwnerAiTag)
		{
			if (!OwnerAiCharacters.Contains(AiCharacter))
			{
				OwnerAiCharacters.Add(AiCharacter);
				
				for (auto& Ele : FogDoors)
				{
					Ele->SetOwnerBoss(AiCharacter);
				}

				for (auto& Ele : BossDoors)
				{
					Ele->SetOwnerBoss(AiCharacter);
				}

				for (auto& Ele : BossArea)
				{
					Ele->SetOwnerBoss(AiCharacter);
				}
				
				for (TObjectPtr<ALyraCharacter>& OverlapHero : OverlapHeroes)
				{
					AddPotentialTarget(AiCharacter, OverlapHero);
				}
				
			}
		}
	}
	

	if (ALyraCharacter* Hero = Cast<ALyraCharacter>(OtherActor))
	{
		//有玩家进入Volume
		if (!InVolumeOrWorld)
		{
			//不推荐 World内的所有带这个Tag的怪
			TArray<AActor*> AllAiCharacters;
			UGameplayStatics::GetAllActorsOfClass(this, ANeonAICharacter::StaticClass(), AllAiCharacters);
			for (auto& Ele : AllAiCharacters)
			{
				if (ANeonAICharacter* AiCharacter = Cast<ANeonAICharacter>(Ele))
				{
					if (AiCharacter->GetAITag() == OwnerAiTag)
					{
						if (!OwnerAiCharacters.Contains(AiCharacter))
						{
							for (auto& FogDoor : FogDoors)
							{
								FogDoor->SetOwnerBoss(AiCharacter);
							}

							for (auto& BossDoor : BossDoors)
							{
								BossDoor->SetOwnerBoss(AiCharacter);
							}

							for (auto& BA : BossArea)
							{
								BA->SetOwnerBoss(AiCharacter);
							}
							
							for (TObjectPtr<ALyraCharacter>& OverlapHero : OverlapHeroes)
							{
								AddPotentialTarget(AiCharacter, OverlapHero);
							}
							OwnerAiCharacters.Add(AiCharacter);
						}
					}
				}
			}
		}
		
		for (auto& Ele : OwnerAiCharacters)
		{
			AddPotentialTarget(Ele, Hero);
		}
		
		OverlapHeroes.Add(Hero);
	}
}

void ANeonAIVolume_Perception::OnOverlapEnd(AActor* OverlappedActor, AActor* OtherActor)
{
	if (ALyraCharacter* Hero = Cast<ALyraCharacter>(OtherActor))
	{
		OverlapHeroes.Remove(Hero);
	}

	if (ANeonAICharacter* AiCharacter = Cast<ANeonAICharacter>(OtherActor); AiCharacter && InVolumeOrWorld)
	{
		if (AiCharacter->GetAITag() == OwnerAiTag)
		{
			OwnerAiCharacters.Remove(AiCharacter);
		}
	}
}

void ANeonAIVolume_Perception::AddPotentialTarget(ANeonAICharacter* Monster, ALyraCharacter* TargetHero)
{
	if (!IsValid(Monster))
	{
		return;
	}
	
	ANeonAIController* AiController = Cast<ANeonAIController>(Monster->GetController());
	if (!IsValid(AiController))
	{
		//怪物死亡 会移除Controller
		return;
	}
	
	UNeonAIHatredComponent* HateComponent = AiController->GetAIHatredComponent();
	if (!HateComponent)
	{
		return;
	}
	HateComponent->ForceAddPotentialTarget(TargetHero);
}
