// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIActorWithAbilities.h"

#include "AbilitySystem/LyraAbilitySet.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraCombatSet.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Character/LyraHealthComponent.h"


ANeonAIActorWithAbilities::ANeonAIActorWithAbilities()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystem = CreateDefaultSubobject<ULyraAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	HealthComponent = CreateDefaultSubobject<ULyraHealthComponent>(TEXT("HealthComponent"));

	bAbilitiesInitialized = false;

	HealthSet = CreateDefaultSubobject<ULyraHealthSet>(TEXT("HealthSet"));
	CombatSet = CreateDefaultSubobject<ULyraCombatSet>(TEXT("CombatSet"));

	if (HealthComponent)
	{
		HealthComponent->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStarted);
		HealthComponent->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinished);
	}
}

void ANeonAIActorWithAbilities::BeginPlay()
{
	Super::BeginPlay();

	if (GetAbilitySystemComponent() && HasAuthority())
	{
		GetAbilitySystemComponent()->InitAbilityActorInfo(GetOwner() ? GetOwner() : this, this);
		AddStartupGameplayAbilities();
	}
}

UAbilitySystemComponent* ANeonAIActorWithAbilities::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

ULyraHealthComponent* ANeonAIActorWithAbilities::GetHealthComponent() const
{
	return HealthComponent;
}

void ANeonAIActorWithAbilities::AddStartupGameplayAbilities()
{
	if (GetLocalRole() == ROLE_Authority && !bAbilitiesInitialized)
	{
		if (AIAbilitySet)
		{
			AIAbilitySet->GiveToAbilitySystem(AbilitySystem, nullptr);
		}

		bAbilitiesInitialized = true;
		if (HealthComponent)
			HealthComponent->InitializeWithAbilitySystem(AbilitySystem);
	}
}

void ANeonAIActorWithAbilities::RemoveStartupGameplayAbilities()
{
	if (GetLocalRole() == ROLE_Authority && bAbilitiesInitialized)
	{
		bAbilitiesInitialized = false;

		if (HealthComponent)
			HealthComponent->UninitializeFromAbilitySystem();
	}
}

void ANeonAIActorWithAbilities::OnDeathStarted_Implementation(AActor* OwningActor)
{
}

void ANeonAIActorWithAbilities::OnDeathFinished_Implementation(AActor* OwningActor)
{
}



