// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAIBlueprintLibrary.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "NavigationData.h"
#include "NavigationPath.h"
#include "Engine/Engine.h"
#include "AI/NavigationSystemBase.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "ConvexVolume.h"
#include "IObjectChooser.h"
#include "NeonAILog.h"
#include "NeonAISettings.h"
#include "UnrealClient.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Camera/CameraComponent.h"
#include "Condition/NeonAIConditionTypes.h"
#include "Condition/NeonAIInjuredCondition.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Perception/AIPerceptionComponent.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "AI/Navigation/NavigationTypes.h"
#include "Behavior/NeonAIBehaviorSettings.h"
#include "Chooser.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityBase.h"
#include "Actor/NeonAIMoveTargetInterface.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "RootMotion/VMM_Library.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBlueprintLibrary::UNeonAIBlueprintLibrary(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool UNeonAIBlueprintLibrary::IsInEditor()
{
	return GIsEditor;
}

FString UNeonAIBlueprintLibrary::GetProjectVersion()
{
	FString ProjectVersion;

	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("ProjectVersion"),
		ProjectVersion,
		GGameIni
	);

	return ProjectVersion;
}

bool UNeonAIBlueprintLibrary::IsAIValid(AActor* InAIActor)
{
	if (!IsValid(InAIActor))
	{
		return false;
	}
	if (INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(InAIActor))
	{
		return !PoolInterface->IsPoolObject();
	}
	return true;
}

FNeonAIHandle UNeonAIBlueprintLibrary::GetInvalidAIHandle()
{
	return FNeonAIHandle::InvalidHandle;
}

bool UNeonAIBlueprintLibrary::IsAIHandleValid(const FNeonAIHandle& Handle)
{
	return Handle.IsValid();
}

FNeonAIHandle UNeonAIBlueprintLibrary::GetAIHandleFromActor(const AActor* Actor)
{
	if (const ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Actor))
	{
		return NeonAICharacter->GetAIHandle();
	}
	return FNeonAIHandle::InvalidHandle;
}

int32 UNeonAIBlueprintLibrary::GetAIHandleIndex(const FNeonAIHandle& Handle)
{
	return Handle.GetIndex();
}

int32 UNeonAIBlueprintLibrary::GetAIHandleSerialNumber(const FNeonAIHandle& Handle)
{
	return static_cast<int32>(Handle.GetSerialNumber());
}

FNeonAIHandle UNeonAIBlueprintLibrary::MakeAIHandle(int32 Index, int32 SerialNumber)
{
	return FNeonAIHandle(Index, static_cast<uint32>(SerialNumber));
}

FString UNeonAIBlueprintLibrary::GetAIHandleDescription(const FNeonAIHandle& Handle)
{
	return Handle.ToString();
}

bool UNeonAIBlueprintLibrary::IsNeonAICharacterPtrValid(const FNeonAICharacterPtr& Ptr)
{
	ANeonAICharacter* Character = Ptr.Character.Get();
	if (!IsValid(Character) || Character->IsActorBeingDestroyed())
	{
		return false;
	}

	if (!Ptr.bManagedByPool)
	{
		return Character->IsAICharacterInitialized();
	}

	if (!Character->IsManagedByPool() || Character->IsPoolObject())
	{
		return false;
	}

	const uint32 BusyVersion = Character->GetBusyVersion();
	if (BusyVersion == INeonActorPoolInterface::INVALID_VERSION)
	{
		return false;
	}

	if (Ptr.Version != static_cast<int64>(BusyVersion))
	{
		return false;
	}

	return Character->IsAICharacterInitialized();
}

ANeonAICharacter* UNeonAIBlueprintLibrary::ResolveNeonAICharacterPtr(const FNeonAICharacterPtr& Ptr)
{
	return IsNeonAICharacterPtrValid(Ptr) ? Ptr.Character.Get() : nullptr;
}

ANeonAICharacter* UNeonAIBlueprintLibrary::SpawnAIAtLocation(const UObject* WorldContextObject, TSubclassOf<AAIController> AIController, TSubclassOf<APawn> Pawn, const FTransform& Transform, UBehaviorTree* BehaviorTree/* = nullptr*/, ENeonAISpawnType AISpawnType/* = ENeonAISpawnType::POI*/, bool FindNavPoint/* = false*/, const FVector& NavExtent/* = FVector(100.f, 100.f, 200.f)*/)
{
	FNeonAISpawnResult Result;
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World)
	{
		FTransform TmpTransform = Transform;
		if (FindNavPoint)
		{// 如果选择了使用导航点，需判断一下导航是否可行
			UNavigationSystemBase* NavSys = World->GetNavigationSystem();
			if (NavSys == nullptr)
				return nullptr;
			FNavLocation OutNavLocation;
			ANavigationData* NavData = Cast<ANavigationData>(NavSys->GetMainNavData());
			if (NavData && NavData->ProjectPoint(TmpTransform.GetLocation(), OutNavLocation, NavExtent, NULL))
			{
				TmpTransform.SetLocation(OutNavLocation.Location);
			}
			else
			{// 找不到合适的导航点
				return nullptr;
			}
		}
		UNeonAISpawnSubsystem* AISpawnSubsystem = World->GetSubsystem<UNeonAISpawnSubsystem>();
		if (AISpawnSubsystem)
		{
			FNeonAISpawnParameters SpawnParameters;
			SpawnParameters.PawnClass = Pawn;
			SpawnParameters.RuntimeParameters.SpawnType = AISpawnType;
			SpawnParameters.RuntimeParameters.SpawnTransform = Transform;
			Result = AISpawnSubsystem->SpawnAI(SpawnParameters);
		}
	}
	if (Result.SpawnSuccess && Result.Pawn)
	{
		return Cast<ANeonAICharacter>(Result.Pawn);
	}
	else
		return nullptr;
}

ANeonAICharacter* UNeonAIBlueprintLibrary::NeonCreateAICharacterDev(const UObject* WorldContextObject,
                                                                    const FGameplayTag& AITag, const FTransform& Transform, const FGameplayTag& OverrideBehavior, TArray<UNeonAIPrimaryDataAsset*> OverridePrimaryDataAssets)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (UNeonAISpawnSubsystem* AISpawnSubsystem = World->GetSubsystem<UNeonAISpawnSubsystem>())
		{
			FNeonAISpawnRuntimeParameters RuntimeParameters;
			RuntimeParameters.OverrideConfigAssets = OverridePrimaryDataAssets;
			RuntimeParameters.OverrideBehavior = OverrideBehavior;
			RuntimeParameters.SpawnTransform = Transform;
			RuntimeParameters.SpawnType = ENeonAISpawnType::Dev;
			FNeonAISpawnResult SpawnResult = AISpawnSubsystem->SpawnAIByTag(AITag, RuntimeParameters);
			if (SpawnResult.SpawnSuccess)
			{
				if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(SpawnResult.Pawn))
				{
					return NeonAICharacter;
				}
			}
		}
	}
	return nullptr;
}


#pragma region [Utility]

float UNeonAIBlueprintLibrary::CalculateDistanceToAICharacter(const ANeonAICharacter* AICharacter,
	const AActor* TargetActor, ENeonAIDistanceCalculateMethod CalculateMethod, bool bIgnoreZ)
{
	if (!IsValid(AICharacter) || !IsValid(TargetActor))
	{
		return 0.f;
	}

	if (AICharacter == TargetActor)
	{
		return 0.f;
	}

	// 读取原始位置
	FVector ALoc = AICharacter->GetActorLocation();
	FVector BLoc = TargetActor->GetActorLocation();
	// 如果是INeonAIMoveTargetInterface则使用MoveTargetLocation
	if (const INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(TargetActor))
	{
		BLoc = MoveTargetInterface->GetMoveTargetDestinationForActor(AICharacter);
	}

	// 导航投影方法
	auto ProjectActorLocationToNav = [](const AActor* InActor, const FVector& InLocation, FVector& OutProjected) -> bool
	{
		if (!IsValid(InActor)) return false;
		UWorld* World = InActor->GetWorld();
		if (!World) return false;
		UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
		if (!NavSys) return false;

		// 默认投影体积，必要时根据导航代理调整
		FVector QueryExtent(100.f, 100.f, 200.f);
		ANavigationData* SpecifyNavData = nullptr;
		if (const ACharacter* Character = Cast<ACharacter>(InActor))
		{
			if (const UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement())
			{
				const FNavAgentProperties& AgentProps = MoveComp->GetNavAgentPropertiesRef();
				if (AgentProps.AgentRadius > 0.f && AgentProps.AgentHeight > 0.f)
				{
					QueryExtent = FVector(AgentProps.AgentRadius * 2.f, AgentProps.AgentRadius * 2.f, AgentProps.AgentHeight * 2.f);
					SpecifyNavData = NavSys->GetNavDataForProps(AgentProps);
				}
			}
		}

		FNavLocation OutNavLoc;
		if (SpecifyNavData)
		{
			if (SpecifyNavData->ProjectPoint(InLocation, OutNavLoc, QueryExtent, NULL))
			{
				OutProjected = OutNavLoc.Location;
				return true;
			}
		}
		else if (NavSys->ProjectPointToNavigation(InLocation, OutNavLoc, QueryExtent))
		{
			OutProjected = OutNavLoc.Location;
			return true;
		}
		return false;
	};

	// 胶囊半径获取
	auto GetActorCapsuleRadius = [](const AActor* InActor) -> float
	{
		if (!IsValid(InActor)) return 0.f;

		// 单独处理项目角色
		if (const ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(InActor))
		{
			const FNeonCharacterState& CharacterState = NeonCharacterBase->GetNeonCharacterState();
			if (CharacterState.bProne && NeonCharacterBase->ProneCapsule)
			{
				return NeonCharacterBase->ProneCapsule->GetScaledCapsuleRadius();
			}
		}
		
		if (const ACharacter* Character = Cast<ACharacter>(InActor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleRadius();
			}
		}
		if (const UCapsuleComponent* Capsule = InActor->FindComponentByClass<UCapsuleComponent>())
		{
			return Capsule->GetScaledCapsuleRadius();
		}
		return 0.f;
	};

	bool bAdjustedForProneCapsule = false;
	auto AdjustLocationForProneCapsule = [bIgnoreZ](const AActor* InTarget, const FVector& FromLocation, FVector& InOutTargetLocation) -> bool
	{
		// 针对横置的 ProneCapsule：沿 AI 朝向目标的方向，取胶囊轴线前/后端点并回退半径，得到真实可能被碰撞的接触点
		const ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(InTarget);
		if (!IsValid(NeonCharacter))
		{
			return false;
		}

		const FNeonCharacterState& CharacterState = NeonCharacter->GetNeonCharacterState();
		ANeonCharacterBase* NeonCharacterMutable = const_cast<ANeonCharacterBase*>(NeonCharacter);
		const UCapsuleComponent* ProneCapsule = NeonCharacterMutable->GetProneCapsuleCollisionComponent();
		if (!CharacterState.bProne || !IsValid(ProneCapsule) || !ProneCapsule->IsActive())
		{
			return false;
		}

		FVector DirectionToTarget = InOutTargetLocation - FromLocation;
		if (bIgnoreZ)
		{
			DirectionToTarget.Z = 0.f;
		}

		const FVector MoveDir = DirectionToTarget.GetSafeNormal();
		if (MoveDir.IsNearlyZero())
		{
			return false;
		}

		// 胶囊轴向（卧倒姿态）用 AxisZ，SegmentHalfLength 近似横置胶囊的半长
		const float CapsuleRadius = ProneCapsule->GetScaledCapsuleRadius();
		const float CapsuleHalfHeight = ProneCapsule->GetScaledCapsuleHalfHeight();
		const float SegmentHalfLength = FMath::Max(0.f, CapsuleHalfHeight - CapsuleRadius);

		const FVector CapsuleCenter = ProneCapsule->GetComponentLocation();
		const FVector CapsuleAxis = ProneCapsule->GetComponentQuat().GetAxisZ();
		const float AxisDot = FVector::DotProduct(CapsuleAxis, MoveDir);
		const float AxisSign = FMath::IsNearlyZero(AxisDot) ? 0.f : FMath::Sign(AxisDot);
		const FVector SegmentPoint = CapsuleCenter - CapsuleAxis * SegmentHalfLength * AxisSign;

		// 交点 = 胶囊端点沿反向退回一个胶囊半径，匹配 AI 运动方向的实际接触位置
		InOutTargetLocation = SegmentPoint - MoveDir * CapsuleRadius;
		return true;
	};

	// 处理导航投影
	switch (CalculateMethod)
	{
	case ENeonAIDistanceCalculateMethod::Default:
		break;
	case ENeonAIDistanceCalculateMethod::IgnoreCapsuleRadius:
		break; // 距离先按原始位置算，之后再减半径
	case ENeonAIDistanceCalculateMethod::ProjectedToNav:
	case ENeonAIDistanceCalculateMethod::ProjectedToNavAndIgnoreCapsule:
	{
		FVector ProjectedA = ALoc;
		FVector ProjectedB = BLoc;
		bool bA = ProjectActorLocationToNav(AICharacter, ALoc, ProjectedA);
		bool bB = ProjectActorLocationToNav(TargetActor, BLoc, ProjectedB);
		if (bA) ALoc = ProjectedA;
		if (bB) BLoc = ProjectedB;
		break;
	}
	default:
		break;
	}

	// 匍匐胶囊距离修正，使用AI朝向玩家的方向计算交点
	bAdjustedForProneCapsule = AdjustLocationForProneCapsule(TargetActor, ALoc, BLoc);

	// 计算距离
	float Distance = bIgnoreZ ? FVector::Dist2D(ALoc, BLoc) : FVector::Dist(ALoc, BLoc);

	// 胶囊半径修正
	if (CalculateMethod == ENeonAIDistanceCalculateMethod::IgnoreCapsuleRadius ||
		CalculateMethod == ENeonAIDistanceCalculateMethod::ProjectedToNavAndIgnoreCapsule)
	{
		const float RadiusA = GetActorCapsuleRadius(AICharacter);
		float RadiusB = GetActorCapsuleRadius(TargetActor);
		if (bAdjustedForProneCapsule)
		{
			RadiusB = 0.f;
		}
		Distance = FMath::Max(0.f, Distance - (RadiusA + RadiusB));
	}

	return Distance;
}

ULyraAbilitySystemComponent* UNeonAIBlueprintLibrary::GetLyraAbilitySystemComponent(const AActor* Actor)
{
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	return Cast<ULyraAbilitySystemComponent>(ASC);
}

FVector UNeonAIBlueprintLibrary::TryGetTargetControllerDirection(AActor* Actor, bool bOnlyYaw)
{
	if (Actor == nullptr)
	{
		return FAISystem::InvalidDirection;
	}
	FVector Result = Actor->GetActorForwardVector();
	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		if (AController* Controller = Character->GetController())
		{
			if (bOnlyYaw)
			{
				return FRotator(0, Controller->GetControlRotation().Yaw, 0).Vector();
			}
			else
			{
				return Controller->GetControlRotation().Vector();
			}
		}
	}
	return Result;
}

float UNeonAIBlueprintLibrary::GetAngleDifferenceBetweenTwoVector(FVector A, FVector B, bool bProjectToXY)
{
	if (bProjectToXY)
	{
		A = A.GetSafeNormal2D();
		B = B.GetSafeNormal2D();
	}
	if (A.IsNearlyZero() || B.IsNearlyZero())
	{
		return 0.f;
	}
	float DotProduct = FVector::DotProduct(A, B);
	FVector CrossProduct = FVector::CrossProduct(A, B);
	float AngleRadians = FMath::Atan2(CrossProduct.Z, DotProduct);
	float AngleDegrees = FMath::RadiansToDegrees(AngleRadians);
	return AngleDegrees;
}

FVector UNeonAIBlueprintLibrary::ClampDirection(FVector Direction, FVector ForwardDir, FProjectileAimClampParams Params)
{
	FRotator DirectionRot = Direction.Rotation();
	
	float ClampPitch = FMath::Clamp(DirectionRot.Pitch, Params.MinPitch, Params.MaxPitch);

	// calculate yaw
	FRotator ForwardRot = ForwardDir.Rotation();
	float DeltaYaw = FMath::FindDeltaAngleDegrees(ForwardRot.Yaw, DirectionRot.Yaw);
	DeltaYaw = FMath::Clamp(DeltaYaw, -Params.MaxYaw, Params.MaxYaw);
	float FinalYaw = ForwardRot.Yaw + DeltaYaw;
	FinalYaw = FMath::UnwindDegrees(FinalYaw);
	
	DirectionRot.Pitch = ClampPitch;
	DirectionRot.Yaw = FinalYaw;
	
	return DirectionRot.Vector();
}

void UNeonAIBlueprintLibrary::CalculateAimingDirection(FVector& CurrentAimingDirection, FVector StartLocation, FVector TargetLocation,
                                                       FVector ForwardDirection, float DeltaTime, FProjectileAimClampParams Params)
{
	FVector ToTarget = (TargetLocation - StartLocation).GetSafeNormal();
	FVector ClampedDirection = ClampDirection(ToTarget, ForwardDirection, Params);
	FVector NewDirection = FMath::VInterpNormalRotationTo(CurrentAimingDirection, ClampedDirection, DeltaTime, Params.TurnSpeed);
	/*GEngine->AddOnScreenDebugMessage(
	-1,          
	5.0f,  
	FColor::Green, 
	FString::Printf(TEXT("CurrentAimingDirection: %s, DesiredDirection: %s, NewDirection: %s"),
		*CurrentAimingDirection.ToString(), *ToTarget.ToString(), *NewDirection.ToString())
	);*/

	CurrentAimingDirection = NewDirection.GetSafeNormal();
}

AActor* UNeonAIBlueprintLibrary::GetTargetActor(AActor* Actor)
{
	if (auto BBComponent = UAIBlueprintHelperLibrary::GetBlackboard(Actor))
	{
		if (UObject* TargetObject = BBComponent->GetValueAsObject(UNeonAIBehaviorSettings::Get()->TargetKeyName))
		{
			return Cast<AActor>(TargetObject);
		}
	}
	return nullptr;
}

UObject* UNeonAIBlueprintLibrary::GetDuplicatedObject(UObject* Source, UObject* Outer, const FName& Name)
{
	if (!Source)
	{
		return nullptr;
	}
	if (!Outer)
	{
		Outer = GetTransientPackage();
	}
	UObject* LocalDuplicated = DuplicateObject(Source, Outer, Name);
	if (!LocalDuplicated)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Log, TEXT("[lvzx] UNeonAIBlueprintLibrary::GetDuplicated Failed!"));
	}
	return LocalDuplicated;
}

bool UNeonAIBlueprintLibrary::IsHostile(AActor* Origin, AActor* Target)
{
	if (Origin == Target)
		return false;

	if (ILyraTeamAgentInterface* TeamAgent = Cast<ILyraTeamAgentInterface>(Origin))
	{
		return TeamAgent->GetTeamAttitudeTowards(*Target) == ETeamAttitude::Hostile;
	}
	return false;
}

EAngleDirection UNeonAIBlueprintLibrary::GetAIDesiredInputDirection(const UNeonAIAbilityBase* AIAbility, FRotator* OutRotation)
{
	// Define the default foot direction type
	EAngleDirection theFootDirection = EAngleDirection::MAX;

	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(AIAbility->GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return theFootDirection;
	}

	// Check the avatar actor is valid
	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
	if (theAvatarCharacter == nullptr)
	{
		return theFootDirection;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	theAvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = theAvatarCharacter->GetActorRotation();

	// Get the input rotation
	//FRotator theInputRotation = FRotator::ZeroRotator;
	// if (theAvatarCharacter && theAvatarCharacter->IsPivotalRotationMode4GameplayTag())
	// {
	// 	if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(theAvatarCharacter->GetMovementComponent()))
	// 	{
	// 		theInputRotation = theMovementComp->GetAdjustMovementRotation();
	// 	}
	// }

	FRotator theLocalViewRotation = theEyeRot - theAvatarRotation;
	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theLocalViewRotation;

	// Calculate the start direction type
	theFootDirection = UVMM_Library::GetAngleDirectionType(theDesiredInputRotation.Yaw);
#if ENABLE_VISUAL_LOG
	UE_VLOG_UELOG(theAvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs: , 转身参数：ActorRotation:%s,theEyeRot: %s, theLocalViewRotation: %s,DeltaRotation: %s,theFootDirection:%s"),
		GFrameCounter,
		__FUNCTION__,
		*theAvatarRotation.ToString(),
		*theEyeRot.ToString(),
		*theLocalViewRotation.ToString(),
		*theDesiredInputRotation.ToString(),
		*UEnum::GetDisplayValueAsText(theFootDirection).ToString()
		/*,
		*GetTargetActor()->GetName()*/
	);
#endif
	// Output the rotation value
	if (OutRotation != nullptr)
	{
		*OutRotation = theDesiredInputRotation;
	}

	// Return the result
	return theFootDirection;
}

#pragma endregion

#pragma region [Focus]
void UNeonAIBlueprintLibrary::NeonSetFocus(AAIController* AIController, AActor* Actor, ENeonAIFocusPriority InPriority, bool bUpdateControllerLocationImmediately)
{
	if (AIController)
	{
		AIController->SetFocus(Actor, (uint8)InPriority);
		if (bUpdateControllerLocationImmediately)
		{
			AIController->UpdateControlRotation(0.f, false);
		}
	}
}

void UNeonAIBlueprintLibrary::NeonSetFocalPoint(AAIController* AIController, FVector FocalPoint,
                                                ENeonAIFocusPriority InPriority, bool bUpdateControllerLocationImmediately)
{
	if (AIController)
	{
		AIController->SetFocalPoint(FocalPoint, (uint8)InPriority);
		if (bUpdateControllerLocationImmediately)
		{
			AIController->UpdateControlRotation(0.f, false);
		}
	}
}

void UNeonAIBlueprintLibrary::NeonClearFocus(AAIController* AIController, ENeonAIFocusPriority InPriority)
{
	if (AIController)
	{
		AIController->ClearFocus(uint8(InPriority));
	}
}
#pragma endregion

#pragma region [Frustum]

bool UNeonAIBlueprintLibrary::ConeCheck(const FVector Origin, const FVector Direction, const FVector Target, const float ConeHalfAngle,
                                        const float Range)
{
	if (Range > 0.f && FVector::Dist2D(Origin, Target) > Range)
	{
		return false;
	}
	const FVector ToTarget = (Target - Origin).GetSafeNormal2D();
	return Direction.CosineAngle2D(ToTarget) > FMath::Cos(FMath::DegreesToRadians(ConeHalfAngle));
}

void UNeonAIBlueprintLibrary::DrawDebugCone(UWorld* World, const FVector Origin, const FVector Direction, const FVector Target, const float ConeHalfAngle,
                                            const float Range, const FColor Color, float Duration, float Thickness)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	// 1. 画出视野的中心线
	DrawDebugLine(World, Origin, Origin + Direction * Range, Color, false, Duration, 0, Thickness);

	// 2. 计算并画出圆锥边界线
	const int32 NumLines = 12; // 圆周分段数
	const float AngleStep = 360.0f / NumLines;
    
	// 计算圆锥底面的半径
	float ConeRadius = Range * FMath::Tan(FMath::DegreesToRadians(ConeHalfAngle));
    
	// 创建圆锥底面的点
	TArray<FVector> CirclePoints;
	for (int32 i = 0; i < NumLines; ++i)
	{
		float Angle = FMath::DegreesToRadians(i * AngleStep);
        
		// 创建一个向上的向量作为参考
		FVector UpVector = FVector::UpVector;
		// 如果Direction接近垂直向上或向下，使用前向量作为参考
		if (FMath::Abs(FVector::DotProduct(Direction, UpVector)) > 0.9f)
		{
			UpVector = FVector::ForwardVector;
		}
        
		// 计算圆锥底面的点
		FVector Right = FVector::CrossProduct(Direction, UpVector).GetSafeNormal();
		FVector Up = FVector::CrossProduct(Right, Direction).GetSafeNormal();
        
		FVector CirclePoint = Origin + Direction * Range + 
			(Right * FMath::Cos(Angle) + Up * FMath::Sin(Angle)) * ConeRadius;
		CirclePoints.Add(CirclePoint);
	}

	// 3. 画出圆锥的边界线
	for (int32 i = 0; i < NumLines; ++i)
	{
		// 画出从原点到圆周点的线
		DrawDebugLine(World, Origin, CirclePoints[i], Color, false, Duration, 0, Thickness);
        
		// 画出圆周线
		DrawDebugLine(World, CirclePoints[i], 
			CirclePoints[(i + 1) % NumLines], Color, false, Duration, 0, Thickness);
	}

	// 4. TargetDebug
	if (FAISystem::IsValidLocation(Target))
	{
		DrawDebugCapsule(World, Target, 90.f, 50.f, FQuat::Identity, FColor::Red, false, Duration, 0, Thickness);
	}
#endif
}

float UNeonAIBlueprintLibrary::IsPointOnLeftSide3D(const FVector& LineStart, const FVector& LineEnd,
	const FVector& Point, const FVector& Direction)
{
	FVector LineDirection = (LineEnd - LineStart).GetSafeNormal();
	FVector ToPoint = (Point - LineStart).GetSafeNormal();
    
	// 计算叉积
	FVector CrossProduct = FVector::CrossProduct(LineDirection, ToPoint);
    
	// 点积来确定方向
	return -FVector::DotProduct(CrossProduct, Direction);
}

FConvexVolume UNeonAIBlueprintLibrary::CreateFrustumVolume(FVector ViewerLocation, const FRotator& ViewerRotation,
                                                           float FOV, float AspectRatio)
{
	const float HalfHorizontalFOVAngle = FOV * 0.5f;
	const float HalfVerticalFOVAngle = FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(HalfHorizontalFOVAngle)) * AspectRatio));

	const FVector RightPlaneNormal = ViewerRotation.RotateVector(FRotator(0.0f, HalfHorizontalFOVAngle, 0.0f).RotateVector(FVector::RightVector));
	const FVector LeftPlaneNormal = ViewerRotation.RotateVector(FRotator(0.0f, -HalfHorizontalFOVAngle, 0.0f).RotateVector(FVector::LeftVector));
	const FVector TopPlaneNormal = ViewerRotation.RotateVector(FRotator(HalfVerticalFOVAngle, 0.0f, 0.0f).RotateVector(FVector::UpVector));
	const FVector BottomPlaneNormal = ViewerRotation.RotateVector(FRotator(-HalfVerticalFOVAngle, 0.0f, 0.0f).RotateVector(FVector::DownVector));

	TArray<FPlane, TInlineAllocator<6>> Planes;
	Planes.Emplace(ViewerLocation, RightPlaneNormal);
	Planes.Emplace(ViewerLocation, LeftPlaneNormal);
	Planes.Emplace(ViewerLocation, TopPlaneNormal);
	Planes.Emplace(ViewerLocation, BottomPlaneNormal);

	return FConvexVolume(Planes);
}

FConvexVolume UNeonAIBlueprintLibrary::CreateFrustumVolumeForActor(class AActor* Actor, float OverrideFOV)
{
	if (!IsValid(Actor))
	{
		return FConvexVolume();
	}
	
	FVector ViewerLocation = Actor->GetActorLocation();
	FRotator ViewerRotation = Actor->GetActorRotation();
	float FOV = 60.f;

	if (const AController* Controller1 = Cast<AController>(Actor))
	{
		Controller1->GetPlayerViewPoint(ViewerLocation, ViewerRotation);
		if (const APlayerController* PlayerController1 = Cast<APlayerController>(Actor))
		{
			if (PlayerController1->PlayerCameraManager)
			{
				FOV = PlayerController1->PlayerCameraManager->GetCameraCacheView().FOV;
			}
		}
	}
	else if (const ACharacter* Character = Cast<ACharacter>(Actor))
	{
		ViewerLocation = Character->GetPawnViewLocation();
		if (const AController* Controller2 = Cast<AController>(Actor))
		{
			Controller2->GetPlayerViewPoint(ViewerLocation, ViewerRotation);
			if (const APlayerController* PlayerController2 = Cast<APlayerController>(Controller2))
			{
				if (PlayerController2->PlayerCameraManager)
				{
					FOV = PlayerController2->PlayerCameraManager->GetCameraCacheView().FOV;
				}
			}
		}
	}

	if (OverrideFOV > 0.f)
	{
		FOV = OverrideFOV;
	}
	
	return CreateFrustumVolume(ViewerLocation, ViewerRotation, FOV);
}

FVector UNeonAIBlueprintLibrary::FindEscapeDirectionInFrustum(const FConvexVolume& Frustum, const FVector& Location,
	bool bRandomChoose)
{
	// 默认认为视锥的前两个平面为左右平面
	if (bRandomChoose)
	{
		int RandomNum = FMath::RandRange(0, 1);
		return -Frustum.Planes[RandomNum].GetNormal().GetSafeNormal2D();
	}
	float MinDistance = TNumericLimits<float>::Max();
	FVector BestDirection = FVector::ZeroVector;
	// 非随机状态下选择最近平面
	for (int i = 0; i < 2; ++i)
	{
		float Distance = Frustum.Planes[i].PlaneDot(Location);
		if (Distance < MinDistance)
		{
			MinDistance = Distance;
			BestDirection = -Frustum.Planes[i].GetNormal();
		}
	}
	return BestDirection.GetSafeNormal2D();
}

void UNeonAIBlueprintLibrary::DrawDebugFrustum(class UWorld* World, const FConvexVolume& Frustum, const FVector Origin, const float Range, const FColor Color,
	float Duration, float Thickness)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	for (const FPlane& Plane : Frustum.Planes) {
		// 定义平面的四个角（需根据平面法向量生成）
		FVector PlaneNormal = Plane.GetNormal();
		FVector Tangent = FVector::CrossProduct(PlaneNormal, FVector::UpVector).GetSafeNormal();
		FVector Bitangent = FVector::CrossProduct(PlaneNormal, Tangent).GetSafeNormal();
		
		FVector Center = FAISystem::IsValidLocation(Origin) ? Origin : Plane.GetOrigin(); // 假设平面中心为原点
		const float DebugRange = Range > 0.f ? Range : 1000.f;
		FVector V1 = Center + Tangent * DebugRange + Bitangent * DebugRange;
		FVector V2 = Center - Tangent * DebugRange + Bitangent * DebugRange;
		FVector V3 = Center - Tangent * DebugRange - Bitangent * DebugRange;
		FVector V4 = Center + Tangent * DebugRange - Bitangent * DebugRange;
		
		// 绘制四边形边框
		DrawDebugLine(World, V1, V2, Color, false, Duration, 0, Thickness);
		DrawDebugLine(World, V2, V3, Color, false, Duration, 0, Thickness);
		DrawDebugLine(World, V3, V4, Color, false, Duration, 0, Thickness);
		DrawDebugLine(World, V4, V1, Color, false, Duration, 0, Thickness);
	}
#endif
}

float UNeonAIBlueprintLibrary::CalculateApproximateVisualAreaRatio(const UObject* WorldContextObject,
	const AActor* ObserverActor, const AActor* TargetActor, float TargetRadius)
{
	if (!WorldContextObject || !ObserverActor || !TargetActor || TargetRadius <= 0.0f)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatio: Invalid input. Observer: %s, Target: %s, Radius: %f"),
			ObserverActor ? *ObserverActor->GetName() : TEXT("None"),
			TargetActor ? *TargetActor->GetName() : TEXT("None"),
			TargetRadius);
		return 0.0f;
	}

	APlayerCameraManager* CameraManager = GetPlayerCameraManagerFromObserver(WorldContextObject, ObserverActor);
	if (!CameraManager)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatio: Could not retrieve PlayerCameraManager for Observer: %s."), *ObserverActor->GetName());
		return 0.0f;
	}
    
	FVector CameraLocation = CameraManager->GetCameraLocation();
	FVector TargetLocation = TargetActor->GetActorLocation();
	float Distance = FVector::Dist(CameraLocation, TargetLocation);

	return CalculateApproximateVisualAreaRatioFromDistance(CameraManager, Distance, TargetRadius);
}

float UNeonAIBlueprintLibrary::CalculateApproximateVisualAreaRatioFromDistance(
	const APlayerCameraManager* PlayerCameraManager, float DistanceToTarget, float TargetObjectRadius)
{
	if (!PlayerCameraManager)
    {
        NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: PlayerCameraManager is null."));
        return 0.0f;
    }
    if (TargetObjectRadius <= 0.0f)
    {
        NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: TargetObjectRadius must be positive. Value: %f"), TargetObjectRadius);
        return 0.0f;
    }

    // 如果摄像机在球体内或非常接近，我们认为它占据了整个视野。
    if (DistanceToTarget <= TargetObjectRadius) // Handles D < R and D approx 0
    {
        // KINDA_SMALL_NUMBER check for DistanceToTarget itself is not strictly needed here
        // because if DistanceToTarget is very small, it will also be <= TargetObjectRadius (which is >0).
        NEON_UE_LOG(nullptr, LogNeonAI, Log, TEXT("CalculateApproximateVisualAreaRatioFromDistance: Target is inside or touching camera (Distance: %f, Radius: %f). Returning 1.0 area ratio."), DistanceToTarget, TargetObjectRadius);
        return 1.0f; 
    }

    // 1. 获取水平FOV (HFOV)
    float HFOV_degrees = PlayerCameraManager->GetFOVAngle();
    float HFOV_radians = FMath::DegreesToRadians(HFOV_degrees);
    if (HFOV_radians <= KINDA_SMALL_NUMBER) {
        NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: HFOV is too small. HFOV_deg: %f"), HFOV_degrees);
        return 0.0f;
    }
    float TanHalfHFOV = FMath::Tan(HFOV_radians / 2.0f);
    if (TanHalfHFOV < KINDA_SMALL_NUMBER) // 通常不会发生，除非HFOV_radians本身很小
    {
         NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: TanHalfHFOV is too small. HFOV_rad: %f"), HFOV_radians);
        return 0.0f;
    }


    // 2. 获取视口宽高比 (Aspect Ratio)
	FMinimalViewInfo ViewInfo = PlayerCameraManager->GetCameraCacheView();
    float AspectRatio = ViewInfo.AspectRatio;

    if (AspectRatio <= KINDA_SMALL_NUMBER)
    {
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
        {
            FIntPoint ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
            if (ViewportSize.Y > 0 && ViewportSize.X > 0)
            {
                AspectRatio = static_cast<float>(ViewportSize.X) / static_cast<float>(ViewportSize.Y);
            }
            else { AspectRatio = 16.0f / 9.0f; } // Fallback
        }
        else { AspectRatio = 16.0f / 9.0f; } // Fallback
        
        if (AspectRatio <= KINDA_SMALL_NUMBER) // Final check
        {
             NEON_UE_LOG(nullptr, LogNeonAI, Error, TEXT("CalculateApproximateVisualAreaRatioFromDistance: AspectRatio is invalid after all checks. HFOV: %f"), HFOV_degrees);
             return 0.0f;
        }
    }
    
    // 3. 计算垂直FOV (VFOV) 的半角正切值
    // TanHalfVFOV = TanHalfHFOV / AspectRatio
    float TanHalfVFOV = TanHalfHFOV / AspectRatio;
     if (TanHalfVFOV < KINDA_SMALL_NUMBER)
    {
        NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: TanHalfVFOV is too small. TanHalfHFOV: %f, AspectRatio: %f"), TanHalfHFOV, AspectRatio);
        return 0.0f;
    }

    // 4. 计算面积比例
    // AreaRatio = (PI * (R/D)^2) / (4 * TanHalfVFOV * TanHalfHFOV)
    // R/D
    float R_div_D = TargetObjectRadius / DistanceToTarget;
    float R_div_D_sq = R_div_D * R_div_D; // (R/D)^2

    float Denominator = 4.0f * TanHalfVFOV * TanHalfHFOV;
    if (Denominator < KINDA_SMALL_NUMBER)
    {
        NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("CalculateApproximateVisualAreaRatioFromDistance: Denominator for area ratio is too small. TanHalfVFOV: %f, TanHalfHFOV: %f"), TanHalfVFOV, TanHalfHFOV);
        return 0.0f; // 避免除以零
    }

    float AreaRatio = (UE_PI * R_div_D_sq) / Denominator;
    
    // 返回的 AreaRatio 值是一个比例，通常在0到1之间（如果目标在视野内且未完全覆盖）。
    // 如果目标非常大或非常近（但在 D > R 的情况下），此值可能超过1.0。
    // 我们已经在 D <= R 时返回1.0f。对于 D > R 但结果仍 > 1的情况，
    // 这表示球体的投影“角面积”大于摄像头的“角面积”。
    // 根据需求，可以考虑将结果 FMath::Min(AreaRatio, 1.0f) 来确保不超过100%的覆盖率。
    // 但当前实现允许它超过1，以反映其潜在的视觉主导性。

    return AreaRatio;
}

APlayerCameraManager* UNeonAIBlueprintLibrary::GetPlayerCameraManagerFromObserver(const UObject* WorldContextObject,
	const AActor* ObserverActor)
{
	if (!ObserverActor) return nullptr;
	const APawn* ObserverPawn = Cast<APawn>(ObserverActor);
	if (ObserverPawn)
	{
		const AController* Controller = ObserverPawn->GetController();
		const APlayerController* PlayerController = Cast<APlayerController>(Controller);
		if (PlayerController)
		{
			return PlayerController->PlayerCameraManager;
		}
	}
	const APlayerController* DirectPlayerController = Cast<APlayerController>(ObserverActor);
	if (DirectPlayerController)
	{
		return DirectPlayerController->PlayerCameraManager;
	}
	return nullptr;
}
#pragma endregion 

#pragma region [Condition]
bool UNeonAIBlueprintLibrary::CheckNeonAICondition(ANeonAICharacter* NeonAI,
                                                   const AActor* TargetActor, const FNeonAIConditionQueryDefinition& ConditionQuery, bool bPassTargetCheck)
{
	if (NeonAI == nullptr)
	{
		return false;
	}
	const UNeonAIConditionSchema* DefaultSchemaObj = GetDefault<UNeonAIConditionSchema>();
	FNeonAIConditionInjuredData InjuredData;
	FNeonAIConditionTargetData TargetData;
	FNeonAIConditionAITransformData TransformData;
	
	FWorldConditionContextData ContextData(*DefaultSchemaObj);
	InjuredData.InjuredFlags = NeonAI->GetInjuredFlags();
	ContextData.SetContextData(DefaultSchemaObj->GetInjuredDataRef(), &InjuredData);

	TargetData.TargetActor = TargetActor;
	if (IsValid(TargetActor))
	{
		TargetData.TargetLocation = TargetActor->GetActorLocation();
		TargetData.TargetRotation = TargetActor->GetActorRotation();
	}
	TargetData.bPassTargetCheck = bPassTargetCheck;
	ContextData.SetContextData(DefaultSchemaObj->GetTargetDataRef(), &TargetData);

	TransformData.AILocation = NeonAI->GetActorLocation();
	TransformData.AIRotation = NeonAI->GetActorRotation();
	ContextData.SetContextData(DefaultSchemaObj->GetAITransformDataRef(), &TransformData);
	FWorldConditionQueryState QueryState;
	QueryState.Initialize(*NeonAI, ConditionQuery.Condition);
	const FWorldConditionContext Context(QueryState, ContextData);
	if (!Context.Activate())
	{
		return false;
	}
	auto Result = Context.IsTrue();
	Context.Deactivate();
	return Result;
}

// TODO 引入Condition Cache机制
bool UNeonAIBlueprintLibrary::CheckNeonAIInjuredCondition(ANeonAICharacter* NeonAI,
	const FNeonAIInjuredConditionQueryDefinition& ConditionQuery)
{
	if (NeonAI == nullptr)
	{
		return false;
	}

	static const UNeonAIInjuredConditionSchema* DefaultSchemaObj = GetDefault<UNeonAIInjuredConditionSchema>();
	static FNeonAIConditionInjuredData InjuredData;

	FWorldConditionContextData ContextData(*DefaultSchemaObj);
	InjuredData.InjuredFlags = NeonAI->GetInjuredFlags();
	ContextData.SetContextData(DefaultSchemaObj->GetInjuredDataRef(), &InjuredData);
	FWorldConditionQueryState QueryState;
	QueryState.Initialize(*NeonAI, ConditionQuery.Condition);
	const FWorldConditionContext Context(QueryState, ContextData);
	if (!Context.Activate())
	{
		return false;
	}
	auto Result = Context.IsTrue();
	Context.Deactivate();
	return Result;
}

UAnimMontage* UNeonAIBlueprintLibrary::CheckNeonAIConditionMontages(ANeonAICharacter* NeonAI,
                                                                    const TArray<FNeonAIConditionMontageConfig>& ConditionMontageConfigs, int32 StartCheckIndex)
{
	if (NeonAI == nullptr || ConditionMontageConfigs.IsEmpty())
	{
		return nullptr;
	}
	const UNeonAIConditionSchema* DefaultSchemaObj = GetDefault<UNeonAIConditionSchema>();
	FNeonAIConditionInjuredData InjuredData;
	FNeonAIConditionTargetData TargetData;
	FNeonAIConditionAITransformData TransformData;
	
	FWorldConditionContextData ContextData(*DefaultSchemaObj);
	InjuredData.InjuredFlags = NeonAI->GetInjuredFlags();
	ContextData.SetContextData(DefaultSchemaObj->GetInjuredDataRef(), &InjuredData);

	TargetData.TargetActor = GetTargetActor(NeonAI);
	if (TargetData.TargetActor.IsValid())
	{
		TargetData.TargetLocation = TargetData.TargetActor->GetActorLocation();
		TargetData.TargetRotation = TargetData.TargetActor->GetActorRotation();
	}
	ContextData.SetContextData(DefaultSchemaObj->GetTargetDataRef(), &TargetData);

	TransformData.AILocation = NeonAI->GetActorLocation();
	TransformData.AIRotation = NeonAI->GetActorRotation();
	ContextData.SetContextData(DefaultSchemaObj->GetAITransformDataRef(), &TransformData);

	StartCheckIndex = FMath::Clamp(StartCheckIndex, 0, ConditionMontageConfigs.Num() - 1);
	for (int32 IndexOffset = 0; IndexOffset < ConditionMontageConfigs.Num(); IndexOffset++)
	{
		const int32 Index = (IndexOffset + StartCheckIndex) % ConditionMontageConfigs.Num();
		const FNeonAIConditionMontageConfig& ConditionMontageConfig = ConditionMontageConfigs[Index];
		if (ConditionMontageConfig.Montage.IsNull())
		{
			continue;
		}
		FWorldConditionQueryState QueryState;
		QueryState.Initialize(*NeonAI, ConditionMontageConfig.Condition);
		const FWorldConditionContext Context(QueryState, ContextData);
		if (!Context.Activate())
		{
			continue;
		}
		const bool Result = Context.IsTrue();
		Context.Deactivate();
		if (Result)
		{
			return ConditionMontageConfig.Montage.LoadSynchronous();
		}
	}
	return nullptr;
}

#pragma endregion 

#pragma region [Injured]
bool UNeonAIBlueprintLibrary::IsNeonAIInjured(ANeonAICharacter* Character,
                                              const FNeonAILimbInjuredCheckData& InjuredCheckData)
{
	if (Character)
	{
		return IsInjured(Character->GetInjuredFlags(), InjuredCheckData);
	}
	return false;
}


bool UNeonAIBlueprintLibrary::IsInjured(const ENeonAILimbInjuredFlags InjuredFlags,
                                        const FNeonAILimbInjuredCheckData& CheckData)
{
	return FNeonAIInjuredCondition::IsInjured(InjuredFlags, CheckData);
}

int UNeonAIBlueprintLibrary::GetLimbInjuredFlagCount(const ENeonAILimbInjuredFlags InFlags)
{
	return FMath::CountBits(static_cast<int>(InFlags));
}
#pragma endregion 

#pragma region [Predict]
FVector UNeonAIBlueprintLibrary::PredictActorLocation(const AActor* Actor, float PredictTime, bool bPredictZ, bool bUseAcceleration)
{
	FVector Result = FAISystem::InvalidLocation;
	if (IsValid(Actor))
	{
		FVector Velocity = Actor->GetVelocity();
		// if (ACharacter* Character = Cast<ACharacter>(Actor))
		// {
		// 	if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
		// 	{
		// 		Velocity = MovementComponent->Velocity;
		// 		if (bUseAcceleration && MovementComponent->IsMovingOnGround())
		// 		{
		// 			const FVector Acceleration = MovementComponent->GetCurrentAcceleration();
		// 			const bool bZeroAcceleration = MovementComponent->GetCurrentAcceleration().IsZero();
		// 			const bool bVelocityOverMax = MovementComponent->IsExceedingMaxSpeed(MovementComponent->GetMaxSpeed());
		//
		// 			// TODO 补充完整
		// 			//MovementComponent->CalcVelocity(PredictTime, MovementComponent->GroundFriction, false, MovementComponent->GetMaxBrakingDeceleration());
		// 		}
		// 	}
		// }
		if (!bPredictZ) Velocity.Z = 0.f;

		Result = Velocity * PredictTime + Actor->GetActorLocation();
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Error, TEXT("UNeonAIBlueprintLibrary::PredictActorLocation, Actor is not valid"));
	}
	return Result;
}

FVector UNeonAIBlueprintLibrary::PredictTargetActorLocation(const AActor* Origin, const AActor* Target, float MaxPredictTime, bool bPredictTargetZ, bool bPredictTargetAcc, bool bEnableBackwardPredictLocation)
{
	FVector Result = FAISystem::InvalidLocation;
	if (IsValid(Origin) && IsValid(Target))
	{
		const FVector Delta = Target->GetActorLocation() - Origin->GetActorLocation();
		FVector OriginVelocity = Origin->GetVelocity();
		float Speed = OriginVelocity.Size2D();
		if (const ACharacter* Character = Cast<ACharacter>(Origin))
		{
			if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
			{
				OriginVelocity = MovementComponent->Velocity;
				Speed = OriginVelocity.Size2D();
			}
		}
		float PredictTime = Speed <= 0.f ? 0.f : FMath::Clamp(Delta.Size2D() / Speed, 0.f, MaxPredictTime);
		FVector TargetVelocity = Target->GetVelocity();
		if (UMovementComponent* TargetMovementComponent = Target->FindComponentByClass<UMovementComponent>())
		{
			TargetVelocity = TargetMovementComponent->Velocity;
			if (bPredictTargetAcc)
			{
				// TODO 补充完整
			}
		}
		if (!bPredictTargetZ) TargetVelocity.Z = 0.f;
		Result = TargetVelocity * PredictTime + Target->GetActorLocation();

		if (!bEnableBackwardPredictLocation)
		{
			FVector ToPredictLocation = (Result - Origin->GetActorLocation()).GetSafeNormal2D();
			FVector OriginForwardDirection = Origin->GetActorForwardVector().GetSafeNormal2D();
			if (FVector::DotProduct(ToPredictLocation, OriginForwardDirection) < 0.f)
			{
				Result = Target->GetActorLocation();
			}
		}
	}
	return Result;
}

float UNeonAIBlueprintLibrary::CalcVelocityDirectionToTargetPredictLocation(ACharacter* SelfCharacter, ACharacter* TargetCharacter,
	bool bPredictTargetZ, FVector& OutMoveDir, FVector& OutInterceptPoint)
{
	// --- 输入有效性检查 ---
    if (!SelfCharacter || !TargetCharacter)
    {
        // 如果追击者或目标无效，无法计算
        return 0.f;
    }

    // --- 获取初始状态 ---
    FVector TargetLocation = TargetCharacter->GetActorLocation(); // 获取目标当前位置
    FVector MyLocation = SelfCharacter->GetActorLocation();       // 获取追击者当前位置
    FVector RelativePosition = TargetLocation - MyLocation;      // 计算从追击者到目标的相对位置向量

    // --- 处理 Z 轴 ---
    if (!bPredictTargetZ)
    {
        // 如果不考虑 Z 轴，将相对位置投影到 XY 平面
        RelativePosition.Z = 0.f;
    }

    // --- 处理距离过近的情况 ---
    // 使用 Size2D 检查，即使 bPredictTargetZ 为 true，也基于 2D 距离判断是否过近
    if (RelativePosition.SizeSquared2D() < SMALL_NUMBER * SMALL_NUMBER) // 使用平方比较避免开方运算
    {
        // 如果距离非常近，视为已接触或无法预测，返回0时间
        // 可以考虑设置 OutMoveDir 为前方，OutInterceptPoint 为当前位置
        OutMoveDir = SelfCharacter->GetActorForwardVector(); // 或保持不变
        OutInterceptPoint = MyLocation;
        return 0.f;
    }

    // --- 获取速度和速率 ---
    FVector TargetVelocity = TargetCharacter->GetVelocity(); // 获取目标当前速度向量
    FVector MyVelocity = SelfCharacter->GetVelocity();       // 获取追击者当前速度向量

    // 根据 bPredictTargetZ 决定使用 3D 速率还是 2D 速率
    float TargetSpeed = bPredictTargetZ ? TargetVelocity.Size() : TargetVelocity.Size2D();
    float MySpeed = bPredictTargetZ ? MyVelocity.Size() : MyVelocity.Size2D();

    // --- 处理追击者静止的情况 ---
    // 如果追击者当前速度很小（视为静止），则假设它能以最大行走速度移动
    // 同样使用 Size2D 判断是否静止
    if (MyVelocity.SizeSquared2D() < SMALL_NUMBER * SMALL_NUMBER)
    {
        if (UCharacterMovementComponent* MovementComponent = SelfCharacter->GetCharacterMovement())
        {
            // 使用配置的最大行走速度作为预测速度
            MySpeed = MovementComponent->GetMaxSpeed(); // 使用 GetMaxSpeed() 更通用
            // 注意：如果 bPredictTargetZ 为 true，这里可能仍只获取了水平最大速度，取决于 MovementComponent 的设置
        }
        else
        {
            // 如果没有移动组件，无法获取最大速度，可能需要设定一个默认值或报错
            // 为避免除零，至少给一个很小的速度
             MySpeed = SMALL_NUMBER;
        }
    }
    // 防止 MySpeed 为 0 导致后续除零错误
    if (MySpeed < SMALL_NUMBER) MySpeed = SMALL_NUMBER;


    // --- 处理目标静止的情况 ---
    // 如果目标速度很小（视为静止）
    if (TargetSpeed <= SMALL_NUMBER)
    {
        // 拦截点就是目标当前位置
        OutInterceptPoint = TargetLocation;
        // 移动方向就是从追击者指向目标的归一化向量
        FVector DirectionToTarget = TargetLocation - MyLocation;
        // 根据 bPredictTargetZ 决定是否归一化 Z 轴
        if (!bPredictTargetZ) DirectionToTarget.Z = 0.f;
        OutMoveDir = DirectionToTarget.GetSafeNormal();
        // 时间 = 距离 / 速度
        float Distance = bPredictTargetZ ? DirectionToTarget.Size() : DirectionToTarget.Size2D();
        return Distance / MySpeed;
    }

    // --- 构建并求解一元二次方程 At^2 + Bt + C = 0 ---
    // A = TargetSpeed^2 - MySpeed^2
    // B = 2 * DotProduct(RelativePosition, TargetVelocity)
    // C = RelativePosition.SizeSquared()
    // 代码中使用 a = -A, b = B, c = -C 来解 -at^2 + bt - c = 0

    // 注意：这里的 RelativePosition 和 TargetVelocity 在 bPredictTargetZ 为 false 时 Z 轴已被处理或需要被处理
    FVector EffectiveRelativePos = RelativePosition; // 已经处理过 Z
    FVector EffectiveTargetVel = TargetVelocity;
    if (!bPredictTargetZ)
    {
        EffectiveTargetVel.Z = 0.f; // 确保速度向量也投影到 XY 平面
    }

    // a = 追击者速率平方 - 目标速率平方
    float a = FMath::Square(MySpeed) - FMath::Square(TargetSpeed);
    // b = 2 * (相对位置 点乘 目标速度)
    float b = 2.0f * FVector::DotProduct(EffectiveRelativePos, EffectiveTargetVel);
    // c = - (相对位置向量长度的平方)
    float c = -EffectiveRelativePos.SizeSquared(); // 使用处理 Z 轴后的相对位置

    // 特殊情况：如果 a 接近于 0 (MySpeed ≈ TargetSpeed)
    if (FMath::IsNearlyZero(a))
    {
        // 方程退化为线性方程 bt + c = 0
        if (FMath::IsNearlyZero(b))
        {
            // 如果 b 也接近 0，则无解或有无限解，视为无法拦截
            return 0.f;
        }
        // t = -c / b
        float InterceptTime = -c / b;
        if (InterceptTime > SMALL_NUMBER) // 需要正数时间
        {
            // 计算拦截点和方向
            OutInterceptPoint = TargetLocation + TargetVelocity * InterceptTime; // 使用原始 TargetVelocity 计算拦截点
            FVector Direction = OutInterceptPoint - MyLocation;
            if (!bPredictTargetZ) Direction.Z = 0.f; // 确保方向的 Z 轴正确
            OutMoveDir = Direction.GetSafeNormal();
            return InterceptTime;
        }
        else
        {
            // 时间为负或零，无法拦截
            return 0.f;
        }
    }

    // 计算判别式 delta = b^2 - 4ac
    float Discriminant = b * b - 4.0f * a * c;

    // 如果判别式小于 0，方程无实数解，无法拦截
    if (Discriminant < 0.f)
    {
        return 0.f;
    }

    // --- 计算时间解 ---
    float SqrtDiscriminant = FMath::Sqrt(Discriminant);
    // 计算两个可能的解 t1, t2
    // 注意：由于 a 可能为负，需要小心除法
    float t1 = (-b + SqrtDiscriminant) / (2.0f * a);
    float t2 = (-b - SqrtDiscriminant) / (2.0f * a);

    // --- 选择最小的正数解作为拦截时间 ---
    // 如果解 t <= 0，则视为无效解 (用 MAX_FLT 代替)
    float ValidT1 = (t1 > SMALL_NUMBER) ? t1 : MAX_FLT;
    float ValidT2 = (t2 > SMALL_NUMBER) ? t2 : MAX_FLT;
    float InterceptTime = FMath::Min(ValidT1, ValidT2);

    // 如果最小有效时间仍然是 MAX_FLT，说明没有正数解，无法拦截
    if (InterceptTime == MAX_FLT)
    {
        return 0.f;
    }

    // --- 计算最终结果 ---
    // 拦截点 = 目标初始位置 + 目标速度 * 拦截时间
    OutInterceptPoint = TargetLocation + TargetVelocity * InterceptTime; // 使用原始 TargetLocation 和 TargetVelocity
    // 移动方向 = (拦截点 - 追击者初始位置) 的单位向量
    FVector MoveDirRaw = (OutInterceptPoint - MyLocation);
    if (!bPredictTargetZ)
    {
        MoveDirRaw.Z = 0.f; // 如果是 2D 预测，确保最终方向也在 XY 平面
    }
    OutMoveDir = MoveDirRaw.GetSafeNormal();

    // 返回计算出的拦截时间
    return InterceptTime;
}

float UNeonAIBlueprintLibrary::CalcLaunchVelocity(ACharacter* Character, FVector EndLocation,
                                                  FVector& OutLaunchVelocity,
                                                  float ExpectJumpHorizontalSpeed, float HeightThreshold, float MaxJumpHeight,
                                                  bool bCanModifyHorizontalSpeed, float MinModifyRatio, float MaxModifyRatio,
                                                  bool bEnablePathCheck, TEnumAsByte<ECollisionChannel> PathCheckChannel, 
                                                  bool bCheckSecondHalfPath, bool bDebug)
{
	if (Character == nullptr)
	{
		OutLaunchVelocity = FVector::ZeroVector;
		return 0.f;
	}
	
	// 水平速度过小会导致时间/方向计算失真，提前失败
	if (ExpectJumpHorizontalSpeed <= KINDA_SMALL_NUMBER)
	{
		OutLaunchVelocity = FVector::ZeroVector;
		return 0.f;
	}
	
	FVector StartLocation = Character->GetActorLocation();
	const FVector Delta = EndLocation - StartLocation;
	float GravityZ = -980.f;
	if (Character->GetCharacterMovement())
	{
		GravityZ = Character->GetCharacterMovement()->GetGravityZ();
	}
	// 无重力场景无法计算标准抛物线
	if (FMath::IsNearlyZero(GravityZ))
	{
		OutLaunchVelocity = FVector::ZeroVector;
		return 0.f;
	}
	
	// 检查目标点是否超过最大跳跃高度限制
	if (Delta.Z > MaxJumpHeight)
	{
		OutLaunchVelocity = FVector::ZeroVector;
		return 0.f;
	}
	
	// 计算跳跃参数
	const float MaxHorizontalSpeed = FMath::Max(0.f, ExpectJumpHorizontalSpeed * MaxModifyRatio);
	const float MinHorizontalSpeed = FMath::Max(0.f, ExpectJumpHorizontalSpeed * MinModifyRatio);
	float JumpTime = Delta.Size2D() / ExpectJumpHorizontalSpeed;
	
	// 跳跃起始速度和最高点
	FVector JumpVelocity;
	FVector PeakLocation;
	float AscendTime = 0.f;
	float PeakHeight = 0.f;
	
	// 根据高度差计算不同的跳跃参数
	if (FMath::Abs(Delta.Z) > HeightThreshold)
	{
		if (Delta.Z > 0.f) // 目标点高于起始点
		{
			float DeltaZOffset = 50.f;
			bool bExpectSpeedCanReachEnd = -0.5f * GravityZ * FMath::Square(JumpTime) >= Delta.Z + DeltaZOffset;
			if (!bExpectSpeedCanReachEnd && bCanModifyHorizontalSpeed)
			{
				JumpTime = FMath::Sqrt((Delta.Z + DeltaZOffset) * 2.f / -GravityZ);
				// 计算期望水平速度
				float ModifyExpectJumpHorizontalSpeed = Delta.Size2D() / JumpTime;
				// 校验速度限制
				if (ModifyExpectJumpHorizontalSpeed <= MaxHorizontalSpeed && ModifyExpectJumpHorizontalSpeed >= MinHorizontalSpeed)
				{
					ExpectJumpHorizontalSpeed = ModifyExpectJumpHorizontalSpeed;
				}
				else
				{
					// 超过阈值重新计算跳跃时间
					ExpectJumpHorizontalSpeed = FMath::Clamp(ModifyExpectJumpHorizontalSpeed, MinHorizontalSpeed, MaxHorizontalSpeed);
					JumpTime = Delta.Size2D() / ExpectJumpHorizontalSpeed;
				}
			}
			
			// 设置峰值高度为目标点上方一定距离
			AscendTime = JumpTime / 2.f + (Delta.Z / (-GravityZ * JumpTime));
			float JumpVerticalSpeed = -GravityZ * AscendTime;
			
			JumpVelocity = Delta.GetSafeNormal2D() * ExpectJumpHorizontalSpeed;
			JumpVelocity.Z = JumpVerticalSpeed;
			
			// 计算最高点位置
			// Apex时间必须在[0, JumpTime]区间内，避免负时间或超过落地时刻
			float TimeToHighestPoint = FMath::Clamp(JumpVerticalSpeed / (-GravityZ), 0.f, JumpTime);
			FVector HorizontalVelocity = JumpVelocity;
			HorizontalVelocity.Z = 0.f;
			PeakLocation = StartLocation + HorizontalVelocity * TimeToHighestPoint;
			PeakLocation.Z = StartLocation.Z + JumpVerticalSpeed * TimeToHighestPoint + 0.5f * GravityZ * FMath::Square(TimeToHighestPoint);
			
			// 计算跳跃的最大高度相对于起点的差值
			PeakHeight = PeakLocation.Z - StartLocation.Z;
			
			// 检查是否超过最大跳跃高度限制
			if (PeakHeight > MaxJumpHeight)
			{
				OutLaunchVelocity = FVector::ZeroVector;
				return 0.f;
			}
		}
		else // 目标点低于起始点
		{
			bool bExpectSpeedCanReachEnd = FMath::Sqrt(2.f * -Delta.Z / (-GravityZ)) >= JumpTime;
			if (!bExpectSpeedCanReachEnd && bCanModifyHorizontalSpeed)
			{
				JumpTime = FMath::Sqrt(2.f * -Delta.Z / -GravityZ);
				float ModifyExpectJumpHorizontalSpeed = Delta.Size2D() / JumpTime;
				if (ModifyExpectJumpHorizontalSpeed <= MaxHorizontalSpeed && ModifyExpectJumpHorizontalSpeed >= MinHorizontalSpeed)
				{
					ExpectJumpHorizontalSpeed = ModifyExpectJumpHorizontalSpeed;
				}
				else
				{
					ExpectJumpHorizontalSpeed = FMath::Clamp(ModifyExpectJumpHorizontalSpeed, MinHorizontalSpeed, MaxHorizontalSpeed);
					JumpTime = Delta.Size2D() / ExpectJumpHorizontalSpeed;
				}
			}
			
			AscendTime = JumpTime - (JumpTime / 2.f + (-Delta.Z / (-GravityZ * JumpTime)));
			float JumpVerticalSpeed = -GravityZ * AscendTime;
			
			JumpVelocity = Delta.GetSafeNormal2D() * ExpectJumpHorizontalSpeed;
			JumpVelocity.Z = JumpVerticalSpeed;
			
			// 计算最高点位置
			float TimeToHighestPoint = FMath::Clamp(JumpVerticalSpeed / (-GravityZ), 0.f, JumpTime);
			FVector HorizontalVelocity = JumpVelocity;
			HorizontalVelocity.Z = 0.f;
			PeakLocation = StartLocation + HorizontalVelocity * TimeToHighestPoint;
			PeakLocation.Z = StartLocation.Z + JumpVerticalSpeed * TimeToHighestPoint + 0.5f * GravityZ * FMath::Square(TimeToHighestPoint);
			
			// 计算跳跃的最大高度相对于起点的差值
			PeakHeight = PeakLocation.Z - StartLocation.Z;
			
			// 检查是否超过最大跳跃高度限制
			if (PeakHeight > MaxJumpHeight)
			{
				OutLaunchVelocity = FVector::ZeroVector;
				return 0.f;
			}
		}
	}
	else // 高度差较小
	{
		float JumpVerticalSpeed = -0.5f * GravityZ * JumpTime;
		
		JumpVelocity = Delta.GetSafeNormal2D() * ExpectJumpHorizontalSpeed;
		JumpVelocity.Z = JumpVerticalSpeed;
		
		// 计算最高点位置 - 对于平坦跳跃，最高点约在中间
		float TimeToHighestPoint = FMath::Clamp(JumpVerticalSpeed / (-GravityZ), 0.f, JumpTime);
		FVector HorizontalVelocity = JumpVelocity;
		HorizontalVelocity.Z = 0.f;
		PeakLocation = StartLocation + HorizontalVelocity * TimeToHighestPoint;
		PeakLocation.Z = StartLocation.Z + JumpVerticalSpeed * TimeToHighestPoint + 0.5f * GravityZ * FMath::Square(TimeToHighestPoint);
		
		// 计算跳跃的最大高度相对于起点的差值
		PeakHeight = PeakLocation.Z - StartLocation.Z;
		
		// 检查是否超过最大跳跃高度限制
		if (PeakHeight > MaxJumpHeight)
		{
			OutLaunchVelocity = FVector::ZeroVector;
			return 0.f;
		}
	}
	
	// 如果启用了路径检测
	if (bEnablePathCheck && Character->GetWorld())
	{
		UWorld* World = Character->GetWorld();
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(Character); // 忽略自身
		
		bool bPathClear = true;
		
		// 检查第一段路径 (起点到最高点)
		{
			FHitResult HitResult;
			bool bHit = World->LineTraceSingleByChannel(
				HitResult,
				StartLocation,
				PeakLocation,
				PathCheckChannel,
				QueryParams
			);
			
			bPathClear = !bHit;
			
			// Debug绘制
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (bDebug)
			{
				DrawDebugLine(World, StartLocation, PeakLocation, bHit ? FColor::Red : FColor::Green, false, 3.0f, 0, 2.0f);
				if (bHit)
				{
					DrawDebugSphere(World, HitResult.ImpactPoint, 20.0f, 8, FColor::Red, false, 3.0f);
					AActor* HitActor = HitResult.GetActor();
					UActorComponent* HitComponent = HitResult.GetComponent();
					FString DebugString = Character->GetName() + TEXT(" Jump Blocked by: ") + (HitActor ? HitActor->GetName() : TEXT("nullptr")) + TEXT(" - ") + (HitComponent ? HitComponent->GetName() : TEXT("nullptr"));
					GEngine->AddOnScreenDebugMessage(0, 5.f, FColor::Red, DebugString);
				}
			}
#endif
		}
		
		// 检查第二段路径 (最高点到终点)
		if (bPathClear && bCheckSecondHalfPath)
		{
			FHitResult HitResult;
			bool bHit = World->LineTraceSingleByChannel(
				HitResult,
				PeakLocation,
				EndLocation,
				PathCheckChannel,
				QueryParams
			);
			
			bPathClear = !bHit;
			
			// Debug绘制
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (bDebug)
			{
				DrawDebugLine(World, PeakLocation, EndLocation, bHit ? FColor::Red : FColor::Green, false, 3.0f, 0, 2.0f);
				if (bHit)
				{
					DrawDebugSphere(World, HitResult.ImpactPoint, 20.0f, 8, FColor::Red, false, 3.0f);
				}
			}
#endif
		}
		
		// 如果路径不通，返回无效结果
		if (!bPathClear)
		{
			OutLaunchVelocity = FVector::ZeroVector;
			return 0.f;
		}
	}
	
	// 路径检测通过或未启用检测，返回有效结果
	OutLaunchVelocity = JumpVelocity;
	return JumpTime;
}
#pragma endregion 

#pragma region [Behavior State]

ACharacter* UNeonAIBlueprintLibrary::GetClosestPlayerCharacterInRange(const UObject* WorldContextObject,
	const FVector& MyLocation, float Range, bool bIgnoreDead, bool bIgnoreAI)
{
	if (IsValid(WorldContextObject) && FAISystem::IsValidLocation(MyLocation))
	{
		float ClosestDistance = FLT_MAX;
		ACharacter* ClosestCharacter = nullptr;
		if (Range < 0.f)
		{
			Range = FLT_MAX;
		}
		for (auto PlayerIt = WorldContextObject->GetWorld()->GetPlayerControllerIterator(); PlayerIt; ++PlayerIt)
		{
			if (PlayerIt->IsValid())
			{
				if (ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerIt->Get()->GetCharacter()))
				{
					FVector PlayerLocation = PlayerCharacter->GetActorLocation();
					float ToPlayerDistance = FVector::Dist2D(PlayerLocation, MyLocation);
					if (ToPlayerDistance < Range && ToPlayerDistance < ClosestDistance)
					{
						ClosestDistance = ToPlayerDistance;
						ClosestCharacter = PlayerCharacter;
					}
				}
			}
		}
		return ClosestCharacter;
	}
	return nullptr;
}
#pragma endregion

#pragma region [Navigation]

UNavigationSystemV1* UNeonAIBlueprintLibrary::GetCurrentNavigationSystem(UWorld* LocalWorld)
{
	return UNavigationSystemV1::GetCurrent(LocalWorld);
}

ANavigationData* UNeonAIBlueprintLibrary::GetNavDataForProps(UNavigationSystemV1* NavigationSystem, const FNavAgentProperties& NavAgentProperties)
{
	if (NavigationSystem)
	{
		ANavigationData* LocalData = NavigationSystem->GetNavDataForProps(NavAgentProperties);
		if (!LocalData)
		{
			LocalData = NavigationSystem->GetDefaultNavDataInstance();
		}
		return LocalData;
	}
	return nullptr;
}

bool UNeonAIBlueprintLibrary::QueryNavPathSync(AActor* PathOwner, const FVector& StartLocation, const FVector& EndLocation, UNavigationPath*& OutPath)
{
	OutPath = nullptr;

	if (!IsValid(PathOwner))
	{
		return false;
	}

	UWorld* World = PathOwner->GetWorld();
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (NavSys == nullptr)
	{
		return false;
	}

	const ANavigationData* NavData = nullptr;
	TSubclassOf<UNavigationQueryFilter> FilterClass = nullptr;
	FNavAgentProperties AgentProps;

	if (const ANeonAIController* NeonController = Cast<ANeonAIController>(PathOwner))
	{
		AgentProps = NeonController->GetNavAgentPropertiesRef();
		FilterClass = NeonController->GetDefaultNavigationFilterClass();
		NavData = NavSys->GetNavDataForProps(AgentProps, StartLocation);
	}
	else if (const AAIController* AIController = Cast<AAIController>(PathOwner))
	{
		AgentProps = AIController->GetNavAgentPropertiesRef();
		FilterClass = AIController->GetDefaultNavigationFilterClass();
		NavData = NavSys->GetNavDataForProps(AgentProps, StartLocation);
	}
	else if (const APawn* Pawn = Cast<APawn>(PathOwner))
	{
		AgentProps = Pawn->GetNavAgentPropertiesRef();
		NavData = NavSys->GetNavDataForProps(AgentProps, StartLocation);
		if (const AAIController* AIController2 = Cast<AAIController>(Pawn->GetController()))
		{
			FilterClass = AIController2->GetDefaultNavigationFilterClass();
		}
	}
	else
	{
		NavData = NavSys->GetDefaultNavDataInstance();
	}

	if (NavData == nullptr)
	{
		NavData = NavSys->GetDefaultNavDataInstance();
		if (NavData == nullptr)
		{
			return false;
		}
	}

	UNeonAIPathFollowingComponent* NeonPathComp = nullptr;
	if (ANeonAIController* NeonController = UE::NeonAI::GetNeonAIController(PathOwner))
	{
		NeonPathComp = Cast<UNeonAIPathFollowingComponent>(NeonController->GetPathFollowingComponent());
	}

	FPathFindingResult CachedResult;
	if (NeonPathComp && NeonPathComp->TryGetCachedPathResult(StartLocation, EndLocation, NavData, FilterClass, CachedResult))
	{
		if (CachedResult.Path.IsValid())
		{
			OutPath = NewObject<UNavigationPath>(NavSys);
			OutPath->SetPath(CachedResult.Path);
		}
		return CachedResult.IsSuccessful();
	}

	const FSharedConstNavQueryFilter QueryFilter = UNavigationQueryFilter::GetQueryFilter(*NavData, PathOwner, FilterClass);
	FPathFindingQuery Query(PathOwner, *NavData, StartLocation, EndLocation, QueryFilter);
	FPathFindingResult Result = NavSys->FindPathSync(Query, EPathFindingMode::Regular);

	if (Result.Path.IsValid())
	{
		OutPath = NewObject<UNavigationPath>(NavSys);
		OutPath->SetPath(Result.Path);
	}

	if (NeonPathComp)
	{
		NeonPathComp->StoreCachedPathResult(StartLocation, EndLocation, NavData, FilterClass, Result);
	}

	return Result.IsSuccessful();
}

bool UNeonAIBlueprintLibrary::QueryNavPathSyncWithDefaultNavData(const UObject* WorldContextObject, const FVector& StartLocation, const FVector& EndLocation, UNavigationPath*& OutPath)
{
	OutPath = nullptr;

	if (!IsValid(WorldContextObject))
	{
		return false;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (NavSys == nullptr)
	{
		return false;
	}

	const ANavigationData* NavData = NavSys->GetDefaultNavDataInstance();
	if (NavData == nullptr)
	{
		return false;
	}
	
	FPathFindingQuery Query(WorldContextObject, *NavData, StartLocation, EndLocation);
	FPathFindingResult Result = NavSys->FindPathSync(Query, EPathFindingMode::Regular);

	if (Result.Path.IsValid())
	{
		OutPath = NewObject<UNavigationPath>(NavSys);
		OutPath->SetPath(Result.Path);
	}

	return Result.IsSuccessful();
}

ANavigationData* UNeonAIBlueprintLibrary::GetNavDataForActor(const UObject* WorldContextObject, const AActor* Actor)
{
	if (!IsValid(WorldContextObject) || !IsValid(Actor))
	{
		return nullptr;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (NavSys == nullptr)
	{
		return nullptr;
	}

	const FVector AgentLocation = Actor->GetActorLocation();
	const INavAgentInterface* NavAgentInterface = Cast<INavAgentInterface>(Actor);
	if (NavAgentInterface)
	{
		return NavSys->GetNavDataForProps(NavAgentInterface->GetNavAgentPropertiesRef(), AgentLocation);
	}

	if (const AAIController* AIController = Cast<AAIController>(Actor))
	{
		return NavSys->GetNavDataForProps(AIController->GetNavAgentPropertiesRef(), AgentLocation);
	}

	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		return NavSys->GetNavDataForProps(Pawn->GetNavAgentPropertiesRef(), AgentLocation);
	}

	return NavSys->GetDefaultNavDataInstance();
}


#pragma endregion

#pragma region [Perception]
bool UNeonAIBlueprintLibrary::IsTargetInAISightSense(AAIController* AIController, AActor* TargetActor)
{
	if (AIController && TargetActor)
	{
		if (UAIPerceptionComponent* PerceptionComponent = AIController->GetPerceptionComponent())
		{
			if (const FActorPerceptionInfo* PerceptionInfo = PerceptionComponent->GetActorInfo(*TargetActor))
			{
				for (const FAIStimulus& Stimulus : PerceptionInfo->LastSensedStimuli)
				{
					if (Stimulus.IsValid() && Stimulus.WasSuccessfullySensed() && Stimulus.StimulusModifyTag != UNeonAISettings::Get().AIPerceptionModify_BlockTag.GetTagName())
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

bool UNeonAIBlueprintLibrary::WasTargetInAISightSense(AAIController* AIController, AActor* TargetActor, float TimeWindow, bool bUseStimulusTime)
{
	if (AIController && TargetActor)
	{
		if (UAIPerceptionComponent* PerceptionComponent = AIController->GetPerceptionComponent())
		{
			if (const FActorPerceptionInfo* PerceptionInfo = PerceptionComponent->GetActorInfo(*TargetActor))
			{
				for (const FAIStimulus& Stimulus : PerceptionInfo->LastSensedStimuli)
				{
					if (Stimulus.IsValid() && Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
					{
						if (Stimulus.StimulusModifyTag != UNeonAISettings::Get().AIPerceptionModify_BlockTag.GetTagName())
						{
							if (bUseStimulusTime)
							{
								return Stimulus.GetAge() <= TimeWindow;
							}
							else
							{
								if (Stimulus.WasSuccessfullySensed() || (Stimulus.GetAge() - Stimulus.GetExpirationAge() < TimeWindow))
								{
									return true;
								}
							}
						}
					}
				}
			}
		}
	}
	return false;
}

#pragma endregion

#pragma region [Anim]

UAnimMontage* UNeonAIBlueprintLibrary::EvaluateAnimMontageChooser(const UChooserTable* AnimChooserTable,
                                                                  FNeonAIAnimMontageChooserFilterParams& FilterParams, FNeonAIAnimMontagePlaybackParams& OutPlaybackParams)
{
	if (AnimChooserTable == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("[CHT] %s UNeonAIPawnData::EvaluateAnimMontageChooser AnimChooserTable is nullptr"), *GetNameSafe(FilterParams.Owner));
		return nullptr;
	}

	OutPlaybackParams.Reset();

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructViewParam(FStructView::Make(FilterParams));
	EvaluationContext.AddStructParam(OutPlaybackParams);

	if (FilterParams.Owner != nullptr)
	{
		EvaluationContext.AddObjectParam(FilterParams.Owner);
	}

	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, AnimChooserTable,
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
		{
			if (InResult && InResult->IsA(UAnimMontage::StaticClass()))
			{
				Result = InResult;
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		}));

	UAnimMontage* SelectedMontage = Cast<UAnimMontage>(Result);
	if (SelectedMontage)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Log, TEXT("[CHT] Selected AnimMontage %s, PlayRate: %.2f, Section: %s"), *GetNameSafe(SelectedMontage),
			OutPlaybackParams.PlayRate, *OutPlaybackParams.StartSectionName.ToString());
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Warning, TEXT("[CHT] No valid AnimMontage selected"));
	}
	
	return SelectedMontage;
}

#pragma endregion 
