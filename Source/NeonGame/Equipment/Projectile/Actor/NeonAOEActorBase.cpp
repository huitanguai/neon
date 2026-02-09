// Shared AOE actor base: manages lifetime, visuals, and tick scheduling.

#include "NeonAOEActorBase.h"

#include "AkGameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "UI/IndicatorSystem/NeonIndicatorDescriptor.h"
#include "Player/LyraPlayerController.h"
#include "AkAudioEvent.h"

ANeonAOEActorBase::ANeonAOEActorBase()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ANeonAOEActorBase::InitAOE(const FNeonAOEInitParamsBase& InitParams)
{
	InstigatorActor = InitParams.InstigatorActor;
	Radius = InitParams.Radius;
	TickInterval = InitParams.TickInterval;
	DurationTime = InitParams.DurationTime;
	AreaColor = InitParams.AreaColor;
	FadeTime = InitParams.FadeTime;
	FadeTick = InitParams.FadeTick;
	FadeCurve = InitParams.FadeCurve;
	StartSound = InitParams.GasSound;
	EndSound = InitParams.GasSoundEnd;
	NiagaraEffect = InitParams.NiagaraEffect;
	bShowDebug = InitParams.bShowDebug;
	IndicatorWidgetClass = InitParams.IndicatorWidgetClass;
}

void ANeonAOEActorBase::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_Client)
	{
		GetWorldTimerManager().SetTimer(TickHandle, this, &ANeonAOEActorBase::ApplyAOEEffect, TickInterval, true);
		ApplyAOEEffect();
	}

	GetWorldTimerManager().SetTimer(DestroyHandle, this, &ANeonAOEActorBase::EndAOE, DurationTime, false);

	if (GetNetMode() != NM_DedicatedServer)
	{
		float DelayTime = FMath::Max(DurationTime - FadeTime, 0.f);
		GetWorldTimerManager().SetTimer(FadeHandle, this, &ANeonAOEActorBase::FadeAOE, FadeTick, true, DelayTime);
		PlayGasSound();
		if (NiagaraEffect)
		{
			FXComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
				NiagaraEffect,
				RootComponent,
				NAME_None,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::KeepRelativeOffset,
				true
			);

			if (FXComponent)
			{
				FXComponent->SetVariableFloat(FName("Radius"), Radius);
				FXComponent->SetVariableFloat(FName("DurationTime"), DurationTime);
				FXComponent->SetVariableLinearColor(FName("Color"), AreaColor);
				FXComponent->Activate();
			}
		}

		CreateIndicator();
	}
}

void ANeonAOEActorBase::ApplyAOEEffect()
{
	// Subclasses implement effect behavior.
}

void ANeonAOEActorBase::DestroyAOEActor()
{
	if (DestroyHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(DestroyHandle);
	}
	if (TickHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(TickHandle);
	}
	if (FadeHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(FadeHandle);
	}

	if (FXComponent)
	{
		FXComponent->Deactivate();
		FXComponent = nullptr;
	}

	DestroyIndicator();
	OnAOEEnded();
	Destroy();
}

void ANeonAOEActorBase::EndAOE()
{
	GetWorldTimerManager().ClearTimer(TickHandle);

	if (FXComponent)
	{
		FXComponent->Deactivate();
		FXComponent = nullptr;
	}

	if (GetNetMode() != NM_DedicatedServer && !EndSound.IsNull())
	{
		UAkGameplayStatics::PostEvent(
			EndSound.LoadSynchronous(),
			this,
			0,
			FOnAkPostEventCallback(),
			true
		);
	}

	DestroyIndicator();
	SetLifeSpan(DelayBeforeDestroy);
}

void ANeonAOEActorBase::FadeAOE()
{
	FadeTotalTime += FadeTick;
	if (FXComponent)
	{
		float Opacity = 1.f;
		if (!FadeCurve.IsNull())
		{
			if (UCurveFloat* LoadedCurve = FadeCurve.LoadSynchronous())
			{
				Opacity = FMath::Max(0.0f, LoadedCurve->GetFloatValue(FadeTotalTime));
			}
		}
		FXComponent->SetVariableFloat(FName("Opacity"), Opacity);
	}

	if (FadeTotalTime >= FadeTime)
	{
		GetWorldTimerManager().ClearTimer(FadeHandle);
	}
}

void ANeonAOEActorBase::PlayGasSound()
{
	if (!StartSound.IsNull())
	{
		UAkGameplayStatics::PostEvent(
			StartSound.LoadSynchronous(),
			this,
			0,
			FOnAkPostEventCallback(),
			true
		);
	}
}

void ANeonAOEActorBase::CreateIndicator()
{
	if (GetNetMode() == NM_DedicatedServer || Indicator.IsValid() || IndicatorWidgetClass.IsNull())
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
	if (!IsValid(LyraPC) || !LyraPC->IsLocalController())
	{
		return;
	}

	ULyraIndicatorManagerComponent* IndicatorManager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
	if (!IsValid(IndicatorManager))
	{
		return;
	}

	UNeonIndicatorDescriptor* NewIndicator = NewObject<UNeonIndicatorDescriptor>();
	if (!NewIndicator)
	{
		return;
	}

	NewIndicator->SetIndicatorClass(IndicatorWidgetClass);
	NewIndicator->SetSceneComponent(RootComponent);
	NewIndicator->SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
	NewIndicator->SetBoundingBoxAnchor(FVector(0.5f, 0.5f, 1.0f));
	NewIndicator->SetDataObject(this);
	NewIndicator->SetVAlign(EVerticalAlignment::VAlign_Bottom);
	NewIndicator->SetAutoRemoveWhenIndicatorComponentIsNull(true);
	NewIndicator->SetClampToScreen(true);
	NewIndicator->SetScreenSpaceOffset(IndicatorScreenSpaceOffset);
	NewIndicator->SetIndicatorRange(Radius);

	if (const APawn* InstigatorPawn = Cast<APawn>(InstigatorActor.Get()))
	{
		NewIndicator->SetOwningPlayerState(InstigatorPawn->GetPlayerState());
	}

	IndicatorManager->AddIndicator(NewIndicator);
	Indicator = NewIndicator;
}

void ANeonAOEActorBase::DestroyIndicator()
{
	if (Indicator.IsValid())
	{
		Indicator->UnregisterIndicator();
		Indicator = nullptr;
	}
}
