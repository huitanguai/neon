// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonInteractDeviceBase.h"

#include "NeonInteractInputPreProcessor.h"
#include "Character/LyraCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/SphereComponent.h"
#include "Input/LyraInputComponent.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Net/UnrealNetwork.h"
#include "EnhancedInputSubsystems.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "InputMappingContext.h"
#include "AbilitySystemComponent.h"
#include "Tools/NeonLogSetting.h"

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;

// Sets default values
ANeonInteractDeviceBase::ANeonInteractDeviceBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	ENetMode AcNetMode = GetNetMode();
	ENetRole AcLocalRole = GetLocalRole();
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultRoot"));

	//if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	InteractCollisionVolume = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionCollisionVolume"));
	InteractCollisionVolume->SetupAttachment(RootComponent);
	InteractCollisionVolume->InitSphereRadius(100.f);
	InteractCollisionVolume->OnComponentBeginOverlap.AddDynamic(this, &ANeonInteractDeviceBase::OnInteractOverlapBegin);
	InteractCollisionVolume->OnComponentEndOverlap.AddDynamic(this, &ANeonInteractDeviceBase::OnInteractOverlapEnd);

	InteractWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractWidget"));
	InteractWidget->SetupAttachment(RootComponent);

	InteractMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteractMesh"));
	InteractMesh->SetupAttachment(RootComponent);
	DeviceWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("DeviceWidget"));
	DeviceWidget->SetupAttachment(InteractMesh);

	ChildActor = CreateDefaultSubobject<UChildActorComponent>(TEXT("CameraChildActor"));
	ChildActor->SetupAttachment(InteractMesh);

	LocationBox = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlayerLocationBox"));
	LocationBox->SetupAttachment(InteractMesh);

	this->SetActorTickEnabled(false);
	bReplicates = true;
}

// Called when the game starts or when spawned
void ANeonInteractDeviceBase::BeginPlay()
{
	Super::BeginPlay();
	
}

void ANeonInteractDeviceBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void ANeonInteractDeviceBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CurTime += DeltaTime;
}

void ANeonInteractDeviceBase::OnInteractOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult)
{
	if (!bAvailable) return;
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC)) return;
	if (!LC->IsLocallyControlled()) return;
	if (!CanInteract(LC))
	{
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("NeonInteractBase 玩家不可以进行设备交互"))
			return;
	}
	ShowInteractUI();
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	if (!IsValid(IC))
	{
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("NeonInteractBase 未获取到玩家输入组件"))
			return;
	}
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State))
	{
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("NeonInteractBase 未获取到PlayerState"))
			return;
	}
	int64 UID = State->GetPlayerUID();
	if (IC && !IABindHandles.Contains(UID))
	{
		IABindHandles.Add(UID, IC->BindAction(InteractInputAction, ETriggerEvent::Triggered, this, &ThisClass::OnInteractInput, LC, UID).GetHandle());
	}

}

void ANeonInteractDeviceBase::OnInteractOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return;
	if (!OtherActor->IsA<ALyraCharacter>()) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC))  return;
	if (!LC->IsLocallyControlled()) return;
	HideInteractUI();
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	if (!IsValid(IC))  return;
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State))  return;
	int64 UID = State->GetPlayerUID();

	if (IC && IABindHandles.Contains(UID))
	{
		IC->RemoveBindingByHandle(IABindHandles[UID]);
		IABindHandles.Remove(UID);
	}
}

void ANeonInteractDeviceBase::OnInteractInput(ALyraCharacter* Interacter, int64 PUID)
{
	NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("ANeonInteractDeviceBase::OnInteractInput"));
	if (!IsValid(Interacter)) return;
	if (!CanInteract(Interacter)) return;
	if (CurTime < InteractEventGap)
	{
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("ANeonInteractDeviceBase::OnInteractInput CurTime < InteractEventGap CurTime=%f InteractEventGap=%f"), CurTime, InteractEventGap);
		return;
	}
	CurTime = 0.f;
	UNeonInteractionComponent* InteractionComp = GetInteractionComponent(Interacter);
	if (!IsValid(InteractionComp))
	{
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("ANeonInteractDeviceBase::OnInteractInput InteractionComp Is InValid"));
		return;
	}

	if (bAvailable)
	{
		InteractCharacter = Interacter;
		OnInteractInputEvent(Interacter, bAvailable);
		InteractionComp->StartInteract(this);
		StartInteract();
		NEON_UE_LOG(this, LogNeonInteract, Display, TEXT("ANeonInteractDeviceBase::OnInteractInput OnInteractInputEvent bAvailable=true"));
	}
}

void ANeonInteractDeviceBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ANeonInteractDeviceBase, bAvailable);
	DOREPLIFETIME(ANeonInteractDeviceBase, InteractCharacter);

}

void ANeonInteractDeviceBase::EndInteract()
{
	if (!IsValid(InteractCharacter)) 
		return;
	
	UNeonInteractionComponent* InteractionComp = GetInteractionComponent();
	if (!IsValid(InteractionComp))
		return;
	
	InteractionComp->EndInteract(this);
	InteractCharacter = nullptr;
}

void ANeonInteractDeviceBase::OnStartInteract(ALyraCharacter* Interacter)
{
	bAvailable = false;
	InteractCharacter = Interacter;
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		OnRep_Available();
	}
}

void ANeonInteractDeviceBase::OnEndInteract(ALyraCharacter* Interacter)
{
	bAvailable = true;
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		OnRep_Available();
	}
	InteractCharacter = nullptr;
}

void ANeonInteractDeviceBase::OnRep_Available()
{
}

#pragma region 弃用
void ANeonInteractDeviceBase::RegisterPreProcessor()
{
}

void ANeonInteractDeviceBase::UnregisterPreProcessor()
{
}

void ANeonInteractDeviceBase::HandAnyKeyPressed(FKey InKey)
{
}

void ANeonInteractDeviceBase::HandAnyKeyReleased(FKey InKey)
{
}

void ANeonInteractDeviceBase::HandKeyCancled()
{
}
#pragma endregion

void ANeonInteractDeviceBase::RegisterInteractInput()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
		return;

	for (TArray<ULocalPlayer*>::TConstIterator LocalPlayerIterator = GameInstance->GetLocalPlayerIterator(); LocalPlayerIterator; ++LocalPlayerIterator)
	{
		ULocalPlayer* LocalPlayer = *LocalPlayerIterator;
		if (ensure(LocalPlayer))
		{
			if (UEnhancedInputLocalPlayerSubsystem* EISubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				TMap< UInputMappingContext*, int32> IMCData;
				EISubsystem->GetCurrentAppliedMappings(IMCData);
				if (IsValid(InputMapping) && IMCData.Contains(InputMapping))
				{
					EISubsystem->RemoveMappingContext(InputMapping);
				}

				int32 HightestPriority = 100;
				EISubsystem->GetCurrentAppliedMappings(IMCData);
				for (auto& Tmp : IMCData)
				{
					if (Tmp.Value > HightestPriority)
						HightestPriority = Tmp.Value + 10;
				}

				if (IsValid(InputMapping))
				{
					FModifyContextOptions Options = {};
					Options.bIgnoreAllPressedKeysUntilRelease = false;
					EISubsystem->AddMappingContext(InputMapping, HightestPriority, Options);
					break;
				}
			}
		}
	}
}

void ANeonInteractDeviceBase::UnregisterInteractInput()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
		return;

	for (TArray<ULocalPlayer*>::TConstIterator LocalPlayerIterator = GameInstance->GetLocalPlayerIterator(); LocalPlayerIterator; ++LocalPlayerIterator)
	{
		ULocalPlayer* LocalPlayer = *LocalPlayerIterator;
		if (ensure(LocalPlayer))
		{
			if (UEnhancedInputLocalPlayerSubsystem* EISubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				EISubsystem->RemoveMappingContext(InputMapping);
			}
		}
	}
}

void ANeonInteractDeviceBase::AddGameplayMessageLister(FGameplayTag Channel)
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	HealthChangeEventHandle = MessageSubsystem.RegisterListener(Channel, this, &ThisClass::OnHealthChangeEventMessage);
	NEON_UE_LOG(this, LogNeonInteract,Display,TEXT("ANeonInteractDeviceBase::AddGameplayMessageLister"));
}

void ANeonInteractDeviceBase::RemoveGameplayMessageLister()
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(HealthChangeEventHandle);
	NEON_UE_LOG(this, LogNeonInteract,Display,TEXT("ANeonInteractDeviceBase::RemoveGameplayMessageLister"));
}

void ANeonInteractDeviceBase::OnHealthChangeEventMessage(FGameplayTag Channel,const FLyraVerbMessage& Message)
{
	NEON_UE_LOG(this, LogNeonInteract,Display,TEXT("ANeonInteractDeviceBase::OnHealthChangeEventMessage")); 
	ALyraCharacter* Player = Cast<ALyraCharacter>(Message.Target);
	if (IsValid(Player))
	{
		NEON_UE_LOG(this, LogNeonInteract,Display,TEXT("ANeonInteractDeviceBase::OnPlayerAttacked"));
		OnPlayerAttacked(Player);
	}
}

void ANeonInteractDeviceBase::SendGameplayEvent(ALyraCharacter* InCharacter, FGameplayTag InTag, FGameplayEventData InPayload)
{
	if (!IsValid(InCharacter))
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("ANeonInteractDeviceBase::SendGameplayEvent InCharacter Is Null"));
		return;
	}
	UAbilitySystemComponent* AbilitySystem = InCharacter->GetAbilitySystemComponent();
	if (!IsValid(AbilitySystem))
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("ANeonInteractDeviceBase::SendGameplayEvent AbilitySystem Is Null"));
		return;
	}

	FGameplayEventData NewEventData;
	AbilitySystem->HandleGameplayEvent(InTag, &InPayload);
}

void ANeonInteractDeviceBase::OnPlayerAttacked_Implementation(ALyraCharacter* InCharacter)
{
	
}

UNeonInteractionComponent* ANeonInteractDeviceBase::GetInteractionComponent(ALyraCharacter* InCharacter)
{
	return UNeonBlueprintFunctionLibrary::GetInteractionComponent(GetWorld());
}