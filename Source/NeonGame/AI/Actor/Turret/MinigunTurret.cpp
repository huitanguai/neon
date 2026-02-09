// Fill out your copyright notice in the Description page of Project Settings.


#include "MinigunTurret.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/Attributes/NeonTurretAttributeSet.h"
#include "Engine/HitResult.h"
#include "Algo/BinarySearch.h"


AMinigunTurret::AMinigunTurret()
{
	PrimaryActorTick.bCanEverTick = true;
}


void AMinigunTurret::BeginPlay()
{
	Super::BeginPlay();

	if (UAbilitySystemComponent* OwnerASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		OwnerASC->GetGameplayAttributeValueChangeDelegate(UNeonTurretAttributeSet::GetSparePartAttribute()).AddUObject(this, &ThisClass::OnTurretSparePartChanged);
	}
}

void AMinigunTurret::StartOpenFire_Implementation(AActor* TargetActor, USceneComponent* TargetComp)
{
	Super::StartOpenFire_Implementation(TargetActor, TargetComp);
}

void AMinigunTurret::OpenFireLoop_Implementation()
{
	if (HasAuthority() && DamageGE)
	{
		FVector StartLocation = GetMuzzleComponent()->GetComponentLocation();
		FVector EndLocation = StartLocation + GetMuzzleComponent()->GetForwardVector() * MaxRadius;
		FHitResult HitResult;
		UKismetSystemLibrary::LineTraceSingleByProfile(this, StartLocation, EndLocation, TraceProfileName, true, DamageIgnore, DrawDebugType, HitResult, true, TraceColor, TraceHitColor, DrawTime);

		if (HitResult.GetActor())
		{
			UAbilitySystemComponent* SourceASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
			if (SourceASC == nullptr)
				SourceASC = GetAbilitySystemComponent();

			if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(HitResult.GetActor()))
			{
				FGameplayEffectContextHandle EffectContextHandle = FGameplayEffectContextHandle(UAbilitySystemGlobals::Get().AllocGameplayEffectContext());
				EffectContextHandle.AddInstigator(SourceASC->GetOwnerActor(), this); //Instigator是PlayerState、Causer是炮台
				FGameplayEffectSpec EffectSpecSpec(DamageGE->GetDefaultObject<UGameplayEffect>(), EffectContextHandle, 1.f);

				float FinalDamage = FMath::Max(BaseDamage * BoostMultiplier, 0.f);
				EffectSpecSpec.SetSetByCallerMagnitude(DamageDataTag, FinalDamage);
				SourceASC->ApplyGameplayEffectSpecToTarget(EffectSpecSpec, TargetASC);
			}
		}
	}
}

void AMinigunTurret::OnTurretSparePartChanged(const FOnAttributeChangeData& ChangeData)
{
	if (SparePartBoost.Num() == 0)
	{
		BoostMultiplier = 1.f;
		return;
	}

	int32 NewSparePartCount = ChangeData.NewValue;
	if (NewSparePartCount >= SparePartBoost.Last().SparePartNum)
	{
		BoostMultiplier = SparePartBoost.Last().BoostMultiplier;
	}
	else
	{
		const int32 FoundIndex = SparePartBoost.IndexOfByPredicate([NewSparePartCount](const FSparePartLevelItem& Item)
		{
			return Item.SparePartNum > NewSparePartCount;
		});

		const int32 SafeIndex = FMath::Max(0, FoundIndex - 1);

		BoostMultiplier = SparePartBoost[SafeIndex].BoostMultiplier;
	}
}
