// Fill out your copyright notice in the Description page of Project Settings.


#include "AIChargeActor.h"

#include "Abilities/Tasks/AbilityTask.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Tools/NeonLogSetting.h"

// Sets default values
AAIChargeActor::AAIChargeActor()
{
	
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	
	
}

FNeonDamageResult AAIChargeActor::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	/*
	FNeonDamageResult Result;
	if (HasAuthority() && HealthNow >= 0)
	{
		//只有打到这个才算真的打中，其他挂载组件不算
		if (DamageContext.DamageHitResult.Component == PrimitiveComponent)
		{
			HealthNow -= DamageContext.Damage;
			Result.ActualDamage = DamageContext.Damage;
			if (HealthNow < 0)
			{
				NEON_UE_LOG(this, LogNeonAIDismemberment, Warning, TEXT("ANeonAISceneDestroyable::ReceiveDamage DamageContext=%s"), *DamageContext.ToString());
				Result.bWasFatal = true;
				SetExplosion(true);
				//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "KillMonster2", DamageContext, this);
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
				FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.KillSceneDestroyable"));
				FLyraLocationActorBaseParam ParamData;
				ParamData.DamageContext = DamageContext;
				ParamData.Target = this;
				MessageSubsystem.BroadcastMessage(MyTag, ParamData);
			}
		}
	}
	return Result;
	*/


	FNeonDamageResult Result;

	if (HasAuthority())
	{
		if (ActorHealth > 0.f)
		{
			Result.ActualDamage = DamageContext.Damage;
			//NEON_UE_LOG(this, LogNeonAIDismemberment,Warning,TEXT("Result.ActualDamage: %f"),Result.ActualDamage);
			ActorHealth -= Result.ActualDamage;
		}
		else
		{
			OnActorDestroyed();
		}
		
		
	}

		
	return Result;
}



