// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBuffBase.h"

#include "AkGameplayStatics.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "UI/IndicatorSystem/IActorIndicatorWidget.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"

void UNeonBuffBase::ProcessBuffTick(float DeltaTime)
{
	ReceiveProcessBuffTick(DeltaTime);
}

void UNeonBuffBase::OnBuffApplied(FBuffContext* Context)
{
	if (Context)
	{
		CurrentBuffContext = *Context;
	}

	ReceiveOnBuffApplied(CurrentBuffContext);

	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(Owner.Get()))
	{
		CharacterBase->NotifyCharacterBuffStatusChange(FBuffStatusNotify{
			BuffType, BuffIconPath, BuffIconColor, true, RemainingTime
		});
	}

	if (bIsApplyScreenEffect && CanPlayScreenEffect())
	{
		if (auto PostProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(
			Owner.Get()))
		{
			PostProcessMgrCom->StartCameraPostProcessByTag(ScreenEffectTag);
		}
	}

	if (bIsPostAKEventWhenAddBuff && BuffAkEvent && Owner.Get())
	{
		if (BuffAkEventPlayIDArray.Num() <= 0)
		{
			int32 BuffAkEventPlayID = UAkGameplayStatics::PostEvent(BuffAkEvent, Owner.Get(), 0,
			                                                        FOnAkPostEventCallback(),
			                                                        true);
			if (BuffAkEventPlayID > 0)
			{
				BuffAkEventPlayIDArray.Add(BuffAkEventPlayID);
			}
		}
	}

	// 需要检查UI是不是已经注册到目标上, 而且不在服务器执行
	if (GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer && bAddIndicator && !Indicator->IsValidLowLevel())
	{
		AddIndicatorToOwner(IndicatorWidgetClass);
	}
}

void UNeonBuffBase::OnBuffRemoved(FBuffContext* Context)
{
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(Owner.Get()))
	{
		CharacterBase->NotifyCharacterBuffStatusChange(FBuffStatusNotify{
			BuffType, BuffIconPath, BuffIconColor, false, RemainingTime
		});
	}
	ReceiveOnBuffRemoved(CurrentBuffContext);

	if (bIsApplyScreenEffect && CanPlayScreenEffect())
	{
		if (auto PostProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(
			Owner.Get()))
		{
			PostProcessMgrCom->EndCameraPostProcessByTag(ScreenEffectTag);
		}
	}

	if (bIsPostAKEventWhenAddBuff && BuffAkEvent && BuffAkEventPlayIDArray.Num() > 0)
	{
		for (int32 i = 0; i < BuffAkEventPlayIDArray.Num(); i++)
		{
			UNeonBlueprintFunctionLibrary::StopSoundEvent(BuffAkEventPlayIDArray[i]);
		}
	}

	BuffAkEventPlayIDArray.Empty();

	if (GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer &&bAddIndicator)
	{
		RemoveIndicator();
	}
}

bool UNeonBuffBase::CanPlayScreenEffect() const
{
	AActor* Target = Owner.Get();
	if (IsValid(Target) && Target->IsA(ALyraCharacter::StaticClass()))
	{
		ALyraCharacter* Character = Cast<ALyraCharacter>(Target);
		if (Character && Character->IsLocallyControlled())
		{
			ENetMode NetMode = Target->GetNetMode();
			if (NetMode == NM_Client || NetMode == NM_Standalone)
			{
				return true;
			}
		}
	}
	return false;
}

FBuffReplicationData UNeonBuffBase::ToReplicationData(const UNeonBuffBase* Buff)
{
	FBuffReplicationData RepData;
	if (Buff)
	{
		RepData.Owner = Buff->Owner.Get();
		RepData.Instigator = Buff->Instigator.Get();
		RepData.BuffContext = Buff->CurrentBuffContext;
		RepData.BuffType = Buff->BuffType;
		RepData.BuffClass = Buff->GetClass();
		RepData.CurrentStacks = Buff->CurrentStacks;
		RepData.AddID = Buff->AddID;
		RepData.RemainingTime = Buff->RemainingTime;
		RepData.TeamID = Buff->TeamID;
	}
	return RepData;
}

void UNeonBuffBase::FromReplicationData(UNeonBuffBase* Buff, const FBuffReplicationData& RepData)
{
	if (Buff)
	{
		Buff->Owner = RepData.Owner;
		Buff->Instigator = RepData.Instigator;
		Buff->CurrentBuffContext = RepData.BuffContext;
		Buff->BuffType = RepData.BuffType;
		Buff->CurrentStacks = RepData.CurrentStacks;
		Buff->AddID = RepData.AddID;
		Buff->RemainingTime = RepData.RemainingTime;
		Buff->TeamID = RepData.TeamID;
	}
}

void UNeonBuffBase::AddIndicatorToOwner(TSoftClassPtr<UUserWidget> WidgetClass)
{
	AActor* Target = Owner.Get();
	if (WidgetClass.IsNull() || !Target) return;
	
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;
	
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
	if (!LyraPC) return;
		
	ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
	if (!Manager) return;
		
	Indicator = NewObject<UIndicatorDescriptor>(Manager);
	USceneComponent* TargetComp = Target->GetRootComponent();
	if (auto Character = Cast<ACharacter>(Target))
	{
		if (Character->GetMesh())
		{
			TargetComp = Character->GetMesh();
		}
	}
	
	Indicator->SetSceneComponent(TargetComp);
	Indicator->SetIndicatorClass(WidgetClass);
	Indicator->SetWorldPositionOffset(WorldPositionOffset);
	Indicator->SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
	Indicator->SetBoundingBoxAnchor(BoundingBoxAnchor);
	Indicator->SetVAlign(VerticalAlign);
	Indicator->SetHAlign(HorizontalAlign);
	Indicator->SetAutoRemoveWhenIndicatorComponentIsNull(true);
	Indicator->SetShowClampToScreenArrow(bClampToScreen);


	
	if (AttachSocket != NAME_None)
	{
		Indicator->SetComponentSocketName(AttachSocket);
	}
	
	Manager->AddIndicator(Indicator);
}

void UNeonBuffBase::RemoveIndicator() const
{
	if (IsValid(Indicator))
	{
		if (bDestroyWithAnimation)
		{
			// 需要在UnbindIndicator移除当前的Widget。
			if (Indicator->IndicatorWidget.IsValid() && IndicatorWidgetClass->ImplementsInterface(UIndicatorWidgetInterface::StaticClass()))
			{
				IIndicatorWidgetInterface::Execute_UnbindIndicator(Indicator->IndicatorWidget.Get(), Indicator);
				return;
			}
		}
		Indicator->UnregisterIndicator();
	}
}
