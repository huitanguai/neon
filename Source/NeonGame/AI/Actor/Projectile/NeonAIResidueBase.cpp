// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIResidueBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AI/NeonAIBlueprintLibrary.h"


// Sets default values
ANeonAIResidueBase::ANeonAIResidueBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRootComp")));
}

// Called when the game starts or when spawned
void ANeonAIResidueBase::BeginPlay()
{
	Super::BeginPlay();
	if (EffectActorType==EEffectActorType::Residue)
	{
		SetLifeSpan(ResidueData.ResidueTime);
	}

}
bool ANeonAIResidueBase::IsValidOverlap(AActor* OtherActor, const FEffectWithPolicy& CurentEffectPolicy) const
{
	if (DamageEffectParams.SourceASComponent == nullptr) return false;

	const auto SourceAvatarActor = DamageEffectParams.SourceASComponent->GetAvatarActor();
	if (SourceAvatarActor == OtherActor) return false;
	if (!UNeonAIBlueprintLibrary::IsHostile(SourceAvatarActor,OtherActor)&& !CurentEffectPolicy.bApplyToEnemy)return false;
	return true;
}



void ANeonAIResidueBase::ServerExecuteDamage_Implementation(AActor* TargetActor,
                                                            const FEffectWithPolicy& EffectWithPolicy)
{
	auto TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!IsValid(TargetASC))return;
	if(IsValid(EffectWithPolicy.GameplayEffectClass))
	{

		auto EffectContext = TargetASC->MakeEffectContext();
		EffectContext.AddSourceObject(GetOwner());
		auto EffectSpec = TargetASC->MakeOutgoingSpec(EffectWithPolicy.GameplayEffectClass, ActorLevel, EffectContext);
		TargetASC->ApplyGameplayEffectSpecToSelf(*(EffectSpec.Data.Get()));
	}
	else
	{
		SimpleExecuteDamage(TargetActor);
	}
}

void ANeonAIResidueBase::OnOverlap(AActor* TargetActor)
{
	//覆盖物可以通过Owner得到ASC
	if (EffectActorType==EEffectActorType::Residue)
	{
		if (!GetOwner())
		{
			return;
		}
		DamageEffectParams.SourceASComponent=UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
		if (DamageEffectParams.SourceASComponent==nullptr) return;
	}
	if (!IsValid(TargetActor)) return;;

	if (EffectWithPolicys.Num()==0)
	{
		SimpleExecuteDamage(TargetActor);
		return;
	}
	
	for (auto& it : EffectWithPolicys)
	{
		if (it.EffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
		{
			if (!IsValidOverlap(TargetActor,it))continue;
		
	         ServerExecuteDamage(TargetActor,it);
		}
	}

    
}

 void ANeonAIResidueBase::SimpleExecuteDamage_Implementation(AActor* TargetActor)
{
	auto TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!IsValid(TargetASC))return;
	// 简单伤害逻辑
	UGameplayEffect*DamageEffect = NewObject<UGameplayEffect>();
	//Duration
	//DamageEffect->DurationPolicy = EGameplayEffectDurationType::HasDuration;
	//DamageEffect->DurationMagnitude=FScalableFloat(ResidueData.ResidueTime);
	DamageEffect->DurationPolicy = EGameplayEffectDurationType::Infinite;
	DamageEffect->Period=ResidueData.ResiduePeriod;

		
	FGameplayModifierInfo DamageInfo;
	DamageInfo.Attribute = ULyraHealthSet::GetHealingAttribute();
	DamageInfo.ModifierOp = EGameplayModOp::Additive;
	DamageInfo.ModifierMagnitude = FScalableFloat(-ResidueData.ResidueDamage);
	DamageEffect->Modifiers.Add(DamageInfo);

	FGameplayEffectContextHandle InEffectContext = TargetASC->MakeEffectContext();
	InEffectContext.AddInstigator(GetInstigator(),
								  GetInstigator());

	InEffectContext.AddSourceObject(GetInstigator());
	auto EffectSpec = FGameplayEffectSpec(DamageEffect, InEffectContext);
	ActiveGameplayEffectHandle=TargetASC->ApplyGameplayEffectSpecToSelf(EffectSpec);
}

void ANeonAIResidueBase::OnEndOverlap(AActor* TargetActor)
{
	auto TargetAsc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	if (!IsValid(TargetAsc))return;
    if (ActiveGameplayEffectHandle.IsValid())TargetAsc->RemoveActiveGameplayEffect(ActiveGameplayEffectHandle);
	for (auto& it : EffectWithPolicys)
	{
		if (it.InfiniteRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
		{
			TargetAsc->RemoveActiveGameplayEffectBySourceEffect(it.GameplayEffectClass, TargetAsc, 1); //移除一层
		}
	}
}

