// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/ScanWidgetManagerComponent.h"

#include "GameplayCueNotifyTypes.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "EntitySystem/MovieSceneEntitySystemRunner.h"
#include "GameFramework/Character.h"


UScanWidgetManagerComponent::UScanWidgetManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UScanWidgetManagerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UScanWidgetManagerComponent::AddWidgetsToTargets(const TSet<AActor*>& TargetActors, EScanType ScanType,
	TSubclassOf<UUserWidget> WidgetClass, FName BoneName)
{
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("WidgetClass is not valid in %s"), *GetName());
		return;
	}
	
	for (auto Target : TargetActors)
	{
		if (!Target) continue;
		auto& WidgetMap = GetWidgetMap(ScanType);
		UUserWidget* Widget = CreateWidgetEvent(Target, WidgetClass);
		if (Widget)
		{
			// 创建这一帧更新
			SetWidgetPositionFromTarget(Target, Widget); 
			WidgetMap.Add(Target, Widget);
		}
	}
}

void UScanWidgetManagerComponent::RemoveTargetFromMap(AActor* Target, TMap<TObjectPtr<AActor>, TWeakObjectPtr<UUserWidget>>& SocketMap)
{
	if (TWeakObjectPtr<UUserWidget>* WidgetPtr = SocketMap.Find(Target))
	{
		if (WidgetPtr->IsValid())
		{
			WidgetPtr->Get()->RemoveFromParent();
		}
		SocketMap.Remove(Target);
	}
}

void UScanWidgetManagerComponent::RemoveWidgetsFromTargets(const TSet<AActor*>& TargetActors, EScanType ScanType)
{
	for (auto Target : TargetActors)
	{
		if (!Target)
		{
			return;
		}

		auto& WidgetMap = GetWidgetMap(ScanType);
		if (WidgetMap.Contains(Target))
		{
			TWeakObjectPtr<UUserWidget>* Widget =  WidgetMap.Find(Target);
			if (Widget->IsValid())
			{
				Widget->Get()->RemoveFromParent();
			}
			WidgetMap.Remove(Target);
		}
	}
}

void UScanWidgetManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	/*UpdateWidgets(EScanType::WeakScan);
	UpdateWidgets(EScanType::HomingMissile);*/
}

// TODO
void UScanWidgetManagerComponent::AttachWidgetComponentToTarget(TSubclassOf<UUserWidget> WidgetClass,
	AActor* TargetActor, EScanType ScanType, FName BoneName)
{
	UWidgetComponent* WidgetComp = NewObject<UWidgetComponent>(this);
	WidgetComp->RegisterComponent();
	WidgetComp->SetWidgetClass(WidgetClass);
	WidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	WidgetComp->SetDrawSize(FVector2D(200, 200));
	
}

bool UScanWidgetManagerComponent::GetScreenPositions(AActor* TargetActor, FVector2D& OutCenter, FVector2D& OutSocket)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !TargetActor) return false;

	ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor);
	if (!TargetCharacter || !TargetCharacter->GetMesh()) return false;
	if (!AbilityConfig) return false;

	FVector CenterLocation;
	if (TargetCharacter->GetMesh()->DoesSocketExist(AbilityConfig->HomingConfig.CenterOverrideSocket))
	{
		CenterLocation = TargetCharacter->GetMesh()->GetSocketLocation(AbilityConfig->HomingConfig.CenterOverrideSocket);
	}
	else
	{
		FVector BoxExtent;
		TargetCharacter->GetActorBounds(true, CenterLocation, BoxExtent);
	}
	
	if (!PC->ProjectWorldLocationToScreen(CenterLocation, OutCenter, true))
	{
		return false;
	}
	
	FVector SocketLocation = TargetCharacter->GetMesh()->GetSocketLocation(AbilityConfig->WeaknessSocket);
	PC->ProjectWorldLocationToScreen(SocketLocation, OutSocket, true);

	return true;
}

void UScanWidgetManagerComponent::UpdateWidgetScreenPosition(AActor* TargetActor, EScanType ScanType)
{
	auto& WidgetMap = GetWidgetMap(ScanType);
	
	TWeakObjectPtr<UUserWidget>* Widget = WidgetMap.Find(TargetActor);
	if (!Widget || !Widget->IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Scan Widget is empty for actor: %s"), *TargetActor->GetName());
		WidgetMap.Remove(TargetActor);
		return;
	}
	
	SetWidgetPositionFromTarget(TargetActor, Widget->Get());
}

void UScanWidgetManagerComponent::SetWidgetPositionFromTarget(AActor* TargetActor, UUserWidget* Widget)
{
	if (!TargetActor || !Widget)
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	// 尝试转换为ACharacter以便获取骨骼Mesh位置
	ACharacter* TargetCharacter = Cast<ACharacter>(TargetActor);
	if (!TargetCharacter || !TargetCharacter->GetMesh())
	{
		return;
	}
	if (!AbilityConfig)
	{
		UE_LOG(LogTemp, Error, TEXT("AbilityConfig is not valid in %s"), *GetName());
		return;
	}
	
	FVector Origin;
	FVector BoxExtent;
	TargetCharacter->GetActorBounds(true, Origin, BoxExtent);
	FVector CenterLocation = Origin;
	
	// bNormalScanActive is a flag demonstrate intro and outro of the widget
	FVector2D CenterScreenPosition;
	if (PC->ProjectWorldLocationToScreen(CenterLocation, CenterScreenPosition, true))
	{
		if (bNormalScanActive)
		{
			FVector SocketLocation = TargetCharacter->GetMesh()->GetSocketLocation(AbilityConfig->WeaknessSocket);
			FVector2D SocketScreenPosition;
			PC->ProjectWorldLocationToScreen(SocketLocation, SocketScreenPosition, true);
			UpdateWidgetScreenPosition_AS(SocketScreenPosition, CenterScreenPosition - SocketScreenPosition, Widget, bNormalScanActive);
		}
		else
		{
			UpdateWidgetScreenPosition_AS(FVector2D::Zero(), CenterScreenPosition, Widget, bNormalScanActive);
		}
		
	}
}


void UScanWidgetManagerComponent::UpdateWidgets(EScanType Type)
{
	auto& WidgetMap = GetWidgetMap(Type);
	for (auto& [Target, WeakWidget] : WidgetMap)
	{
		if (Target && WeakWidget.IsValid())
		{
			UpdateWidgetScreenPosition(Target.Get(), Type);
		}
	}
}

// TODO Remove
void UScanWidgetManagerComponent::SetNormalScanActive(bool bIsNormalScanActive)
{	
	bNormalScanActive = bIsNormalScanActive;
	// Let tick UpdateWidgetScreenPosition_AS do the socket location change
}



