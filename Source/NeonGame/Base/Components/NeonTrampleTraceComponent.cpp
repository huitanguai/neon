// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonTrampleTraceComponent.h"


//#include "AbilitySystem/LyraAbilitySystemComponent.h"
//#include <string>

#include "AI/Character/NeonAICharacter.h"
#include "Character/LyraCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/Core/Connection/NetResult.h"
#include "Shader/ShaderTypes.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/NeonPlayerController.h"
//#include "ThirdParty/Lua/lua-5.4.4/src/llimits.h"


UNeonTrampleTraceComponent::UNeonTrampleTraceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}



void UNeonTrampleTraceComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	ANeonAICharacter* Character = Cast<ANeonAICharacter>(Owner);
	if (!Owner || !Owner->FindComponentByClass<USkeletalMeshComponent>())
	{
		return;
	}
	for (const FName& Socked : SockedNames)
	{
		UCapsuleComponent* Capsule = NewObject<UCapsuleComponent>(Owner,UCapsuleComponent::StaticClass(),*FString::Printf(TEXT("Capsule_%s"),*Socked.ToString()));
		if (Capsule)
		{
			Capsule->RegisterComponent();
			Capsule->AttachToComponent(Character->GetMesh(),FAttachmentTransformRules::KeepRelativeTransform,Socked);
			Capsule->SetRelativeRotation(CapsuleParams.InRotate);
			Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Capsule->SetCollisionObjectType(ECC_WorldDynamic);
			Capsule->SetCollisionResponseToAllChannels(ECR_Overlap);
			Capsule->IgnoreActorWhenMoving(Owner,true);
			Capsule->OnComponentBeginOverlap.AddDynamic(this,&UNeonTrampleTraceComponent::OnCapsuleComponentBeginOverlap);
			SockedToCapsuleMap.Add(Socked,Capsule);
		}
	}
}

TArray<ACharacter*> UNeonTrampleTraceComponent::GetAllControlledPlayer()
{
	UWorld* World = GEngine->GetWorldFromContextObject(GetWorld(), EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return TArray<ACharacter*>(nullptr,0);
	}
	TArray<ACharacter*> Players;
	/*
	UGameInstance* GameInstance = World->GetGameInstance();
	
	const bool bUseGameInstance = GameInstance && GameInstance->GetWorld() == World;
	if (bUseGameInstance)
	{		
		const TArray<ULocalPlayer*>& LocalPlayers = GameInstance->GetLocalPlayers();
		for (ULocalPlayer* LocalPlayer : LocalPlayers)
		{
			Players.AddUnique(Cast<ANeonCharacterBase>(LocalPlayer));
		}
		return Players;
	}
	*/
	AGameStateBase* GameState = World->GetGameState();
	if (GameState)
	{
		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			if (PlayerState->GetPawn())
			{
				Players.AddUnique(Cast<ANeonCharacterBase>(PlayerState->GetPawn())); 
			}
			
		}
		return Players;
	}
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PC = Cast<APlayerController>(*Iterator);
		if (PC->GetPawn())
		{
			Players.AddUnique(Cast<ANeonCharacterBase>(PC->GetPawn()));
		}
	}
	return Players;
}

void UNeonTrampleTraceComponent::SetPlayerCameraShake(const TArray<ACharacter*>& Players,const TSubclassOf<UCameraShakeBase>& CameraShake,float DefaultDistance)
{
	for (auto Player : Players)
	{
		if (Player)
		{
			FVector PlayerLoc = Player->GetActorLocation();
			FVector OwnerLoc =  GetOwner()->GetActorLocation();
			double Distance = FVector::Distance(PlayerLoc,OwnerLoc);
			double Scale = 1 - (Distance / DefaultDistance);
			UE_LOG(LogTemp,Warning,TEXT("Distance = %f ; DefaultDistance = %f ; Scale = %f"),Distance,DefaultDistance,Scale);
			if (Distance > DefaultDistance) continue;
			
			if (ANeonPlayerController* PC = Cast<ANeonPlayerController>(Player->GetController()))
			{
				PC->ClientStartCameraShake(CameraShake,FMath::Clamp(Scale,0.f,1.f),ECameraShakePlaySpace::CameraLocal);	
			}
		}
	}
}

void UNeonTrampleTraceComponent::TrampleTrace_Start(const FName& BindSockedName,const bool& bIsVisiable)
{
	if (!BindSockedName.ToString().IsEmpty())
	{
		if (SockedToCapsuleMap.IsEmpty())
		{
			UE_LOG(LogTemp,Error,TEXT("SockedToCapsuleMap is Empty !"));
			return;
		}
		if (TObjectPtr<UCapsuleComponent> cc = *SockedToCapsuleMap.Find(BindSockedName))
		{
			cc->SetCapsuleSize(CapsuleParams.InRadius,CapsuleParams.InHalfHeight);
			cc->SetRelativeLocation(CapsuleParams.InLocOffset);
			cc->SetRelativeRotation(CapsuleParams.InRotate);
			cc->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			if (bIsVisiable)
			{
				//UE_LOG(LogTemp,Warning,TEXT("%f"),CapsuleParams.InHalfHeight);
				//测试逻辑
				cc->SetVisibility(true);
				cc->SetHiddenInGame(false);
			}
		}
	}
}

void UNeonTrampleTraceComponent::TrampleTrace_Stop(const FName& BindSockedName,const bool& bIsVisiable)
{
	if (!BindSockedName.ToString().IsEmpty() && !SockedToCapsuleMap.IsEmpty())
	{
		if (TObjectPtr<UCapsuleComponent> cc = *SockedToCapsuleMap.Find(BindSockedName))
		{
			cc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			//GEngine->AddOnScreenDebugMessage(0,5.f,FColor::White,(TEXT("---------------%s"),*cc->GetName()));
			if (bIsVisiable)
			{
				//测试逻辑
				cc->SetVisibility(false);
				cc->SetHiddenInGame(true);
			}
		}
	}
}


void UNeonTrampleTraceComponent::NetMulticast_StartTrampleEffect_Implementation(ACharacter* Player,FName SockedName,UMeshComponent* MeshComponent)
{
	if (Player)
	{
		FVector LaunchVelocity = FVector((Player->GetActorLocation() - MeshComponent->GetSocketLocation(SockedName)).X,
										(Player->GetActorLocation() - MeshComponent->GetSocketLocation(SockedName)).Y,
										0);
		Player->LaunchCharacter(LaunchVelocity * RepelIntensity,true,false);
	}
}
	
void UNeonTrampleTraceComponent::OnCapsuleComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                                                AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                                                const FHitResult& SweepResult)
{
	if (!Cast<UNeonTrampleTraceComponent>(OverlappedComponent) && Cast<IAbilitySystemInterface>(OtherActor))
	{
		TArray<AActor*> DamagedActors;
		FNeonDamageContext DamageContext;
		DamageContext.Damage = TrampleDamage;
		DamageContext.Instigator = GetOwner();
		DamagedActors.AddUnique(OtherActor);
		for (const auto& actor : DamagedActors)
		{
			if (!actor) return;;
			UNeonHitCommon::ApplyDamage(actor,DamageContext);
			UE_LOG(LogTemp,Warning,TEXT("TrampleTrace ApplyDamage to %s , Damage = %f"),*actor->GetName(),TrampleDamage);
			if (bIsRepel)
			{
				FName SockedName = FName(OverlappedComponent->GetName().Mid(8));
				
				UMeshComponent* aa = Cast<UMeshComponent>(GetOwner()->FindComponentByClass(USkeletalMeshComponent::StaticClass()));
				NetMulticast_StartTrampleEffect(Cast<ACharacter>(actor),SockedName,aa);
			
				//UKismetSystemLibrary::DrawDebugString(this,aa->GetSocketLocation(SockedName),aa->GetSocketLocation(SockedName).ToString(),0,FLinearColor::White,10.f);
				UE_LOG(LogTemp,Warning,TEXT("TrampleTrace SockedName = %s"),*aa->GetSocketLocation(SockedName).ToString());
			}
		}
	}
}

