#include "NeonSignificanceComponent.h"

#include "AIController.h"
#include "AkComponent.h"
#include "BrainComponent.h"
#include "DrawDebugHelpers.h"
#include "NeonSignificanceManager.h"
#include "NeonSignificanceProfile.h"
#include "NeonSignificanceSubsystem.h"
#include "NiagaraComponent.h"
#include "SceneView.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

DEFINE_LOG_CATEGORY(LogNeonSignificance);
DEFINE_STAT(STAT_CalcuSiginificace);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
TAutoConsoleVariable<int32> FNeonSignificanceCVars::CVarNeonSignificanceDebug(TEXT("NeonSignificance.Debug"), 0, TEXT("0: Disable, 1: Only Log, 2: Only DrawDebug, 3: Log and DrawDebug"), ECVF_Cheat);
TAutoConsoleVariable<int32> FNeonSignificanceCVars::CVarNeonSignificanceAnim(TEXT("NeonSignificance.Anim.Enable"), 1, TEXT("0: Disable, 1: Enable"), ECVF_Cheat);
TAutoConsoleVariable<int32> FNeonSignificanceCVars::CVarNeonSignificanceTick(TEXT("NeonSignificance.Tick.Enable"), 1, TEXT("0: Disable, 1: Enable"), ECVF_Cheat);
TAutoConsoleVariable<float> FNeonSignificanceCVars::CVarNeonSignificanceSetValue(TEXT("NeonSignificance.SetSig"), -1.f, TEXT("force set significance 0-1"), ECVF_Cheat);
//TAutoConsoleVariable<float> FNeonSignificanceCVars::CVarNeonSignificanceClientGreaterThanServer(TEXT("NeonSignificance.ClientGreaterThanServer"), 0.2f, TEXT("force client significance greater than server, > 0 enable and as ReplicatedUpdateInterval, < 0 disable"), ECVF_Cheat);
#endif

UNeonSignificanceComponent::UNeonSignificanceComponent()
{
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
	PrimaryComponentTick.TickGroup = TG_EndPhysics;
	SignificanceType = ENeonSignificanceType::WorldActor;
	ExcludedCommonSignificanceComponentClasses.Add(UCharacterMovementComponent::StaticClass());
	ExcludedCommonSignificanceComponentClasses.Add(UAkComponent::StaticClass());
	ExcludedCommonSignificanceComponentClasses.Add(USkeletalMeshComponent::StaticClass());
	SetIsReplicatedByDefault(true);
}

void UNeonSignificanceComponent::BeginPlay()
{
	Super::BeginPlay();

	if (DefaultProfileGroup)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(InitializeSignificanceProfile);
		if (!DefaultProfileGroup->InitializeProfile(this, ProfileRuntimeContext))
		{
			UE_LOG(LogNeonSignificance, Error, TEXT("Faile to initialize profile %s for %s"), *DefaultProfileGroup->GetName(), *GetOwner()->GetName());
		}
	}

	if (GetOwner())
	{
		SkeletalMeshComponent = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
		CharacterMovementComponent = GetOwner()->FindComponentByClass<UCharacterMovementComponent>();
		NiagaraComponent = GetOwner()->FindComponentByClass<UNiagaraComponent>();
	}
	
	CurrentSignificanceLevel = ENeonSignificanceLevel::Highest;
	if (bActivateSignificance)
	{
		ActivateSignificance();
	}

	if (bRegisterObject == false ||
		SignificanceDecisionMode != ENeonSignificanceDecisionMode::DistanceAndRender)
	{
		SetComponentTickEnabled(false);
	}
}

void UNeonSignificanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (DefaultProfileGroup)
	{
		DefaultProfileGroup->DeInitializeProfile(ProfileRuntimeContext);
	}
	
	DeactivateSignificance();

	Super::EndPlay(EndPlayReason);
}

void UNeonSignificanceComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bRegisterObject &&
		SignificanceDecisionMode == ENeonSignificanceDecisionMode::DistanceAndRender)
	{
		Owner = TWeakObjectPtr<AActor>(GetOwner());
		if (Owner.IsValid() && WasOwnerActorRendered())
		{
			ActorScreenSize = ComputeBoundsScreenSize(DistToViewOrigin);
		}
		else
		{
			ActorScreenSize = 0.f;
		}
	}
	else
	{
		ActorScreenSize = 0.f;
	}
	
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	const int32 CVarValue = FNeonSignificanceCVars::CVarNeonSignificanceDebug.GetValueOnAnyThread();
	if (CVarValue > 0)
	{
		float TickInternal = PrimaryComponentTick.TickInterval;
		FColor DebugColor = SignificanceLevelDebugColors[(int)CurrentSignificanceLevel];
		FVector DebugLocation = GetOwner()->HasAuthority() ? GetOwner()->GetActorLocation() + FVector(0, 0, 50.f) : GetOwner()->GetActorLocation();
		if (CVarValue > 1)
		{
			DrawDebugString(GetWorld(), DebugLocation, FString::Printf(TEXT("Significance %.2f"), CurrentSignificance), nullptr, DebugColor, TickInternal);
		}
		DrawDebugBox(GetWorld(), DebugLocation, FVector(50, 50, 50), DebugColor, false, TickInternal, SDPG_Foreground);
	}
#endif
}

void UNeonSignificanceComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams PushParams;
	PushParams.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonSignificanceComponent, bActivateSignificance, PushParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonSignificanceComponent, bAllowStopTickOnHighInterval, PushParams);
	// FDoRepLifetimeParams SharedParams;
	// SharedParams.bIsPushBased = true;
	// DOREPLIFETIME_WITH_PARAMS_FAST(UNeonSignificanceComponent, ReplicatedSignificance, SharedParams);
}

void UNeonSignificanceComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	if (bActivateSignificance)
	{
		ActivateSignificance();
		NeonPool_ResetTickFromCDO(this, false);
		SetComponentTickEnabled(true);
	}
}

void UNeonSignificanceComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	DeactivateSignificance();
	SetComponentTickEnabled(false);
}

bool UNeonSignificanceComponent::InitializeParameters()
{
	switch (SignificanceDecisionMode)
	{
	case ENeonSignificanceDecisionMode::Render:
		return InitializeRenderParameters();

	case ENeonSignificanceDecisionMode::Distance:
		return InitializeDistanceParameters();

	case ENeonSignificanceDecisionMode::DistanceAndRender:
		return InitializeDistanceAndRenderParameters();

	default:
		return false;
	}
}

bool UNeonSignificanceComponent::InitializeRenderParameters()
{
	return true;
}

bool UNeonSignificanceComponent::InitializeDistanceParameters()
{
	if (DistanceModeParameters.Num() == 0)
	{
		return false;
	}

	if (DistanceModeParameters.Num() == 1)
	{
		BroadcastNewSignificanceLevel(DistanceModeParameters[0].SignificanceLevel);
		return false;
	}

	if (bWasDistanceParameterArrayInitialized)
	{
		return true;
	}

	DistanceModeParameters.Sort([&](FNeonSignificanceDistanceDMPs A, FNeonSignificanceDistanceDMPs B) { return A.Distance <= B.Distance; });

	TArray<ENeonSignificanceLevel> SignificanceLevels;
	SignificanceLevels.Empty(DistanceModeParameters.Num());

	for (int i = 0; i < DistanceModeParameters.Num(); i++)
	{
		SignificanceLevels.Emplace(DistanceModeParameters[i].SignificanceLevel);
	}

	SignificanceLevels.Sort([&](ENeonSignificanceLevel A, ENeonSignificanceLevel B) { return A <= B; });
	DistanceModeParameters.Last().Distance = DistanceModeParameters[DistanceModeParameters.Num() - 2].Distance;

	for (int i = 0; i < DistanceModeParameters.Num(); i++)
	{
		DistanceModeParameters[i].SignificanceLevel = SignificanceLevels[i];
		DistanceModeParameters[i].Distance = FMath::Pow(DistanceModeParameters[i].Distance, 2);
	}

	for (int i = 0; i < DistanceModeParameters.Num() - 2; i++)
	{
		if (DistanceModeParameters[i].SignificanceLevel == DistanceModeParameters[i + 1].SignificanceLevel)
		{
			if (DistanceModeParameters[i].Distance < DistanceModeParameters[i + 1].Distance)
			{
				DistanceModeParameters.RemoveAt(i, 1, EAllowShrinking::Yes);
			}
			else
			{
				DistanceModeParameters.RemoveAt(i + 1, 1, EAllowShrinking::Yes);
			}

			i = -1;
			continue;
		}

		if (DistanceModeParameters[i].Distance == DistanceModeParameters[i + 1].Distance)
		{
			if (DistanceModeParameters[i].SignificanceLevel < DistanceModeParameters[i + 1].SignificanceLevel)
			{
				DistanceModeParameters.RemoveAt(i + 1, 1, EAllowShrinking::Yes);
			}
			else
			{
				DistanceModeParameters.RemoveAt(i, 1, EAllowShrinking::Yes);
			}

			i = -1;
		}
	}

	bWasDistanceParameterArrayInitialized = true;
	return true;
}

bool UNeonSignificanceComponent::InitializeDistanceAndRenderParameters()
{
	if (DistanceAndRenderModeParameters.Num() == 0)
	{
		return false;
	}

	if (bWasDistanceAndRenderParameterArrayInitialized)
	{
		return true;
	}

	if (DistanceAndRenderModeParameters.Num() == 1)
	{
		DistanceAndRenderModeParameters.Add(
			FNeonWeightedSignificanceDistanceAndRenderDMPs(DistanceAndRenderModeParameters[0].SignificanceLevelWhenRendered,
			DistanceAndRenderModeParameters[0].SignificanceLevelWhenNotRendered, DistanceAndRenderModeParameters[0].DistanceToViewport, 1.0f));
	}

	DistanceAndRenderModeParameters.Sort([&](FNeonWeightedSignificanceDistanceAndRenderDMPs A, FNeonWeightedSignificanceDistanceAndRenderDMPs B) { return A.DistanceToViewport <= B.DistanceToViewport; });
	DistanceAndRenderModeParameters.Last().DistanceToViewport = DistanceAndRenderModeParameters[DistanceAndRenderModeParameters.Num() - 2].DistanceToViewport;

	for (int i = 0; i < DistanceAndRenderModeParameters.Num() - 2; i++)
	{
		if (DistanceAndRenderModeParameters[i].DistanceToViewport == DistanceAndRenderModeParameters[i + 1].DistanceToViewport)
		{
			if (DistanceAndRenderModeParameters[i].SignificanceLevelWhenRendered < DistanceAndRenderModeParameters[i + 1].SignificanceLevelWhenRendered)
			{
				DistanceAndRenderModeParameters.RemoveAt(i + 1, 1, EAllowShrinking::Yes);
			}
			else
			{
				DistanceAndRenderModeParameters.RemoveAt(i, 1, EAllowShrinking::Yes);
			}
			i = -1;
		}
	}

	for (int i = 0; i < DistanceAndRenderModeParameters.Num(); i++)
	{
		DistanceAndRenderModeParameters[i].DistanceToViewport = FMath::Pow(DistanceAndRenderModeParameters[i].DistanceToViewport, 2);
	}

	bWasDistanceAndRenderParameterArrayInitialized = true;
	return true;
}

ENeonSignificanceLevel UNeonSignificanceComponent::GetActorSignificanceLevel(AActor* Actor)
{
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;
	if (IsValid(Actor))
	{
		if (USignificanceManager* SignificanceManager = USignificanceManager::Get(Actor->GetWorld()))
		{
			SignificanceLevel = (ENeonSignificanceLevel)(GetIntIndexBasedOnSignificanceFloatValue(SignificanceManager->GetSignificance(Actor)));
		}
	}
	return SignificanceLevel;
}

float UNeonSignificanceComponent::GetSignificance() const
{
	if (USignificanceManager* SignificanceManager = USignificanceManager::Get(GetOwner()->GetWorld()))
	{
		return SignificanceManager->GetSignificance(GetOwner());
	}
	return 1.0f;
}

ENeonSignificanceLevel UNeonSignificanceComponent::GetComponentOwnerSignificanceLevel() const
{
	return CurrentSignificanceLevel;
}

void UNeonSignificanceComponent::ActivateSignificance()
{
	if (!bRegisterObject && InitializeParameters() && GetWorld() && IsValid(GetOwner()))
	{
		UNeonSignificanceManager* SignificanceManager = Cast<UNeonSignificanceManager>(USignificanceManager::Get(GetWorld()));
		if (SignificanceManager && !SignificanceManager->bEnabled)
		{
			return;
		}

		Owner = TWeakObjectPtr<AActor>(GetOwner());

		if (SignificanceManager && Owner.IsValid() && Owner.Get()->GetClass())
		{
			TryUnregisterComponentOwner(SignificanceManager);

			auto Significance = [&](USignificanceManager::FManagedObjectInfo* ObjectInfo, const FTransform& Viewpoint) -> float
			{
				return SignificanceFunction(ObjectInfo, Viewpoint);
			};

			auto PostSignificance = [&](USignificanceManager::FManagedObjectInfo* ObjectInfo, float OldSignificance, float NewSignificance, bool bFinal)
			{
				PostSignificanceFunction(ObjectInfo, OldSignificance, NewSignificance, bFinal);
			};

			SetSkeletalMeshComponentUROParams(UROFrameSkipTable);

			FString SignificanceEnumTypeName = StaticEnum<ENeonSignificanceType>()->GetNameStringByIndex(static_cast<int32>(SignificanceType));
			SignificanceManager->RegisterObject(Owner.Get(), FName(SignificanceEnumTypeName), Significance, (USignificanceManager::EPostSignificanceType)PostSignificanceType, PostSignificance);
			bRegisterObject = true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (FNeonSignificanceCVars::CVarNeonSignificanceDebug.GetValueOnAnyThread() > 1)
			{
				UE_LOG(LogNeonSignificance, Log, TEXT("Activate significance component %s"), *SignificanceEnumTypeName);
			}
#endif
		}
	}
}

void UNeonSignificanceComponent::DeactivateSignificance()
{
	if (GetWorld())
	{
		TryUnregisterComponentOwner();
	}
}

bool UNeonSignificanceComponent::IsSignificanceActive() const
{
	return bActivateSignificance;
}

void UNeonSignificanceComponent::SetSignificanceActive(bool bInActivate)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		UE_LOG(LogNeonSignificance, Warning, TEXT("SetSignificanceActive rejected: %s has no authority"), *GetNameSafe(OwnerActor));
		return;
	}

	if (bActivateSignificance == bInActivate)
	{
		return;
	}

	bActivateSignificance = bInActivate;
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonSignificanceComponent, bActivateSignificance, this);
	UE_LOG(LogNeonSignificance, Log, TEXT("SetSignificanceActive %s -> %s"), *GetNameSafe(OwnerActor), bActivateSignificance ? TEXT("true") : TEXT("false"));

	if (bActivateSignificance)
	{
		SetComponentTickEnabled(true);
		ActivateSignificance();
	}
	else
	{
		SetComponentTickEnabled(false);
		DeactivateSignificance();
	}
}

bool UNeonSignificanceComponent::IsStopTickOnHighIntervalEnabled() const
{
	return bAllowStopTickOnHighInterval;
}

void UNeonSignificanceComponent::SetStopTickOnHighIntervalEnabled(bool bInEnable)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		UE_LOG(LogNeonSignificance, Warning, TEXT("SetStopTickOnHighIntervalEnabled rejected: %s has no authority"), *GetNameSafe(OwnerActor));
		return;
	}

	if (bAllowStopTickOnHighInterval == bInEnable)
	{
		return;
	}

	bAllowStopTickOnHighInterval = bInEnable;
	MARK_PROPERTY_DIRTY_FROM_NAME(UNeonSignificanceComponent, bAllowStopTickOnHighInterval, this);
	UE_LOG(LogNeonSignificance, Log, TEXT("SetStopTickOnHighIntervalEnabled %s -> %s"), *GetNameSafe(OwnerActor), bAllowStopTickOnHighInterval ? TEXT("true") : TEXT("false"));
}

float UNeonSignificanceComponent::QuerySignificanceTickInterval()
{
	const float TickInterval = CommonOptimizedTickParameters[(int)CurrentSignificanceLevel].TickInterval;
	return TickInterval;
}

float UNeonSignificanceComponent::ComputeBoundsScreenSize(float InDistToViewOrigin)
{
	//There is no need to calculate very long distances, saving calculations
	if (InDistToViewOrigin >= ComputeBoundsScreenSizeMaxDist)
	{
		return 0.f;
	}
	else if (InDistToViewOrigin <= 0)
	{
		return 1.0f;
	}

	const float SqrtDistToViewOrigin = FMath::Sqrt(InDistToViewOrigin);
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerController)
	{
		ULocalPlayer* const LP = PlayerController->GetLocalPlayer();
		if (LP && LP->ViewportClient)
		{
			// get the projection data
			FSceneViewProjectionData ProjectionData;
			if (LP->GetProjectionData(LP->ViewportClient->Viewport, /*out*/ ProjectionData))
			{
				const FMatrix& ProjMatrix = ProjectionData.ProjectionMatrix;
				// Get projection multiple accounting for view scaling.
				const float ScreenMultiple = FMath::Max(0.5f * ProjMatrix.M[0][0], 0.5f * ProjMatrix.M[1][1]);

				// Calculate screen-space projected radius
				const float ScreenRadius = ScreenMultiple * SphereRadius / FMath::Max(1.0f, SqrtDistToViewOrigin);

				// For clarity, we end up comparing the diameter
				return ScreenRadius * 2.0f;
			}
		}
		else
		{
			// DS的特殊处理
			if (UNeonSignificanceSubsystem* SignificanceSubsystem = GetWorld()->GetSubsystem<UNeonSignificanceSubsystem>() )
			{
				if (auto VisibilityData = SignificanceSubsystem->GetActorVisibilityData(GetOwner()))
				{
					const float RawApproximateAreaRatio = UNeonAIBlueprintLibrary::CalculateApproximateVisualAreaRatio(GetWorld(), VisibilityData->ClosestPlayerController.Get(), GetOwner(), SphereRadius);
					return RawApproximateAreaRatio * 3;
				}
				else
				{
					return 0.f;
				}
			}
			return FMath::IsNearlyZero(SqrtDistToViewOrigin, 1) ? 10.f : FMath::Clamp(1.f / SqrtDistToViewOrigin * SphereRadius, 0, 10.f);
		}
	}
	return 0.f;
}

bool UNeonSignificanceComponent::WasOwnerActorRendered() const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		// 使用视锥代替？ 需要维护一个特殊的系统用于统计DS上各物体在玩家侧的可视性
		if (UNeonSignificanceSubsystem* SignificanceSubsystem = GetWorld()->GetSubsystem<UNeonSignificanceSubsystem>())
		{
			return SignificanceSubsystem->WasActorInPlayerFrustum(Owner.Get(), TimeToForgetRenderedActor);
		}
		return Owner.Get()->WasRecentlyRendered(TimeToForgetRenderedActor);
	}
	else
	{
		return Owner.Get()->WasRecentlyRendered(TimeToForgetRenderedActor);
	}
}

void UNeonSignificanceComponent::OptimizeComponentTick(UActorComponent* InSceneComponent, float InTickInterval, bool bApplyImmediately) const
{
	if (InSceneComponent)
	{
		if (bAllowStopTickOnHighInterval && InTickInterval >= PauseTickThreshold)
		{
			InSceneComponent->SetComponentTickEnabled(false);
		}
		else
		{
			if (bApplyImmediately)
			{
				SetComponentTickIntervalAndApplyImmediately(InSceneComponent, InTickInterval);
			}
			else
			{
				InSceneComponent->SetComponentTickInterval(InTickInterval);
			}
			InSceneComponent->SetComponentTickEnabled(true);
		}
	}
}

void UNeonSignificanceComponent::OnRep_ActivateSignificance()
{
	if (bActivateSignificance)
	{
		ActivateSignificance();
	}
	else
	{
		DeactivateSignificance();
	}
}

void UNeonSignificanceComponent::OnRep_AllowStopTickOnHighInterval()
{
	UE_LOG(LogNeonSignificance, Log, TEXT("OnRep_AllowStopTickOnHighInterval %s -> %s"), *GetNameSafe(GetOwner()), bAllowStopTickOnHighInterval ? TEXT("true") : TEXT("false"));
}

void UNeonSignificanceComponent::SetComponentTickIntervalAndApplyImmediately(UActorComponent* ActorComponent, float NewTickInterval) const
{
	if (ActorComponent)
	{
		// 1. 设置新的间隔值
		ActorComponent->SetComponentTickInterval(NewTickInterval);

		// 2. 检查Tick当前是否已启用
		const bool bWasTickEnabled = ActorComponent->IsComponentTickEnabled();
		if (bWasTickEnabled)
		{
			// 3. 禁用Tick，强制从Tick管理器注销
			ActorComponent->SetComponentTickEnabled(false);

			// 4. 立即重新启用Tick，强制重新注册，此时会使用新的TickInterval
			ActorComponent->SetComponentTickEnabled(true);
		}
		// 如果Tick原本就是禁用的，那么SetComponentTickInterval已经设置了值，
		// 下次启用时就会使用新值，所以无需做任何事。
	}
}

void UNeonSignificanceComponent::OptimizeAkComponent(UAkComponent* AkComponent) const
{
	if (AkComponent)
	{
		const float SignificanceLevel = static_cast<int>(CurrentSignificanceLevel);
		if (SignificanceLevel < OptimizedAkOcclusionIntervals.Num())
		{
			if (OptimizedAkOcclusionIntervals[SignificanceLevel].Params.Num() > 0)
			{
				const float OcclusionIntervals = OptimizedAkOcclusionIntervals[SignificanceLevel].Params[0];
				AkComponent->OcclusionRefreshInterval = OcclusionIntervals;
			}

			if (OptimizedAkOcclusionIntervals[SignificanceLevel].Params.Num() > 1)
			{
				// TODO: 
				const float UpdateGameObjectPositionThreshold = OptimizedAkOcclusionIntervals[SignificanceLevel].Params[1];
				//AkComponent->UpdateGameObjectPositionThreshold = UpdateGameObjectPositionThreshold;
			}
		}
		else
		{
			AkComponent->OcclusionRefreshInterval = 0.2f;
			//AkComponent->UpdateGameObjectPositionThreshold = 0.f;
		}

		switch (CurrentSignificanceLevel)
		{
		case ENeonSignificanceLevel::Highest:
			AkComponent->bUseReverbVolumes = true;
			break;
		case ENeonSignificanceLevel::High:
		case ENeonSignificanceLevel::Medium:
		case ENeonSignificanceLevel::Low:
		case ENeonSignificanceLevel::Lowest:
			AkComponent->bUseReverbVolumes = false;
			break;
		default: ;
		}
	}
}

void UNeonSignificanceComponent::OptimizeMovementComponent(ENeonSignificanceLevel SignificanceLevel) const
{
	if (IsValid(CharacterMovementComponent))
	{
		const int SignificanceLevelInt = (int)SignificanceLevel;
		const float MovementTickInterval = OptimizedMovementParameters[SignificanceLevelInt].TickInterval;
		OptimizeComponentTick(CharacterMovementComponent, MovementTickInterval);
		if (GetNetMode() == NM_DedicatedServer)
		{
			GetOwner()->SetReplicatingMovement(CharacterMovementComponent->PrimaryComponentTick.IsTickFunctionEnabled());
		}
	}
}

void UNeonSignificanceComponent::OptimizeSkeletalMeshComponent(ENeonSignificanceLevel SignificanceLevel) const
{
	if (IsValid(SkeletalMeshComponent))
	{
		const int SignificanceLevelInt = (int)SignificanceLevel;
		const float MovementTickInterval = OptimizedSkeletalMeshParameters[SignificanceLevelInt].TickInterval;
		OptimizeComponentTick(SkeletalMeshComponent, MovementTickInterval);
	}
}

void UNeonSignificanceComponent::TryUnregisterComponentOwner(class USignificanceManager* InManager)
{
	if (!bRegisterObject)
		return;
	
	if (InManager)
	{
		if (Owner.IsValid())
		{
			UnregisterComponentOwner(Owner.Get(), InManager);
		}
		else if (GetOwner())
		{
			UnregisterComponentOwner(GetOwner(), InManager);
		}
	}
	else if (USignificanceManager* SignificanceManager = USignificanceManager::Get(GetWorld()))
	{
		TryUnregisterComponentOwner(SignificanceManager);
	}

	bRegisterObject = false;
}

void UNeonSignificanceComponent::UnregisterComponentOwner(UObject* InObject, class USignificanceManager* InManager)
{
	if (IsValid(InObject))
	{
		if (InManager)
		{
			if (InManager->GetManagedObject(InObject))
			{
				InManager->UnregisterObject(InObject);
			}
		}
		else if (USignificanceManager* SignificanceManager = USignificanceManager::Get(GetWorld()))
		{
			UnregisterComponentOwner(InObject, SignificanceManager);
		}
	}
}

float UNeonSignificanceComponent::GetSignificanceLevelByRender(const bool bIsRendered)
{
	if (bIsRendered)
	{
		return SignificanceEnumToFloats[(uint8)RenderModeParameters.SignificanceLevelWhenRendered];
	}
	return SignificanceEnumToFloats[(uint8)RenderModeParameters.SignificanceLevelWhenNotRendered];
}

float UNeonSignificanceComponent::GetSignificanceLevelByDistance(const float Distance)
{
	if (Distance > DistanceModeParameters.Last().Distance)
	{
		return SignificanceEnumToFloats[(uint8)DistanceModeParameters.Last().SignificanceLevel];
	}

	for (int i = 0; i < DistanceModeParameters.Num() - 1; i++)
	{
		if (Distance <= DistanceModeParameters[i].Distance)
		{
			return SignificanceEnumToFloats[(uint8)DistanceModeParameters[i].SignificanceLevel];
		}
	}

	return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
}

float UNeonSignificanceComponent::GetSignificanceLevelByScreenSize(float ScreenSize)
{
	if (ScreenSize <= 0.f)
	{
		return 0.f;
	}
	if (ScreenSize < ScreenSizeModeParameters.Last().ScreenSize)
	{
		return SignificanceEnumToFloats[(uint8)ScreenSizeModeParameters.Last().SignificanceLevel];
	}

	for (int i = 0; i < ScreenSizeModeParameters.Num() - 1; i++)
	{
		if (ScreenSize >= ScreenSizeModeParameters[i].ScreenSize)
		{
			return SignificanceEnumToFloats[(uint8)ScreenSizeModeParameters[i].SignificanceLevel];
		}
	}

	return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
}

float UNeonSignificanceComponent::GetSignificanceLevelByDistanceAndRender(const float Distance, const bool bIsRendered)
{
	if (Distance > DistanceAndRenderModeParameters.Last().DistanceToViewport)
	{
		if (bIsRendered)
		{
			return SignificanceEnumToFloats[(uint8)DistanceAndRenderModeParameters.Last().SignificanceLevelWhenRendered];
		}
		else
		{
			return SignificanceEnumToFloats[(uint8)DistanceAndRenderModeParameters.Last().SignificanceLevelWhenNotRendered];
		}
	}

	for (int i = 0; i < DistanceAndRenderModeParameters.Num() - 1; i++)
	{
		if (Distance <= DistanceAndRenderModeParameters[i].DistanceToViewport)
		{
			if (bIsRendered)
			{
				const float DistanceAndRenderSignificance = SignificanceEnumToFloats[(uint8)DistanceAndRenderModeParameters[i].SignificanceLevelWhenRendered];
				const float BoundsScreenSize = ActorScreenSize;
				const float BoundsScreenSizeSignificance = GetSignificanceLevelByScreenSize(BoundsScreenSize);
				const float BlendWeight = DistanceAndRenderModeParameters[i].BlendWeight;
				const float TotalSignificance = DistanceAndRenderSignificance + BoundsScreenSizeSignificance * BlendWeight;
				const float RetSignificance = ConvertWeightBasedSignificanceFloatValueToRecognizableSignificanceFloatValue(TotalSignificance);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
				if (FNeonSignificanceCVars::CVarNeonSignificanceDebug.GetValueOnAnyThread() > 1)
				{
					UE_LOG(LogNeonSignificance, Log, TEXT("SignificanceLevelByDistanceAndRender BoundsScreenSize %f BoundsScreenSizeSignificance %f DistanceAndRenderSignificance %f BlendWeight %f TotalSignificance %f "),
						   BoundsScreenSize, BoundsScreenSizeSignificance, DistanceAndRenderSignificance, BlendWeight, TotalSignificance);
				}
#endif
				return RetSignificance;
			}
			else
			{
				return SignificanceEnumToFloats[(uint8)DistanceAndRenderModeParameters[i].SignificanceLevelWhenNotRendered];
			}
		}
	}
	return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
}

float UNeonSignificanceComponent::GetSignificanceLevelByDistanceAndRenderIgnoreScreenSize(const float Distance,
	const bool bIsRendered)
{
	// TODO: 补充完整
	return GetSignificanceLevelByDistanceAndRender(Distance, bIsRendered);
}

float UNeonSignificanceComponent::ConvertWeightBasedSignificanceFloatValueToRecognizableSignificanceFloatValue(
	const float Significance)
{
	if (bFuzzyRangeSignificance)
	{
		if (Significance <= 0.1f)
		{
			return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Lowest];
		}
		if (Significance >= 0.9f)
		{
			return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
		}
		if (Significance >= 0.65f)
		{
			return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::High];
		}
		if (Significance >= 0.4f)
		{
			return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Medium];
		}
		return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Low];
	}
	return FMath::Clamp(Significance, 0, 1.0f);
}

float UNeonSignificanceComponent::SignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo,
	const FTransform& Viewpoint)
{
	SCOPE_CYCLE_COUNTER(STAT_CalcuSiginificace);
	if (ObjectInfo && IsValid(ObjectInfo->GetObject()))
	{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (FNeonSignificanceCVars::CVarNeonSignificanceSetValue.GetValueOnAnyThread() >= 0)
		{
			return FNeonSignificanceCVars::CVarNeonSignificanceSetValue.GetValueOnAnyThread();
		}
#endif

		if (!Owner.IsValid())
		{
			Owner = TWeakObjectPtr<AActor>(Cast<AActor>(ObjectInfo->GetObject()));
		}

		if (Owner.IsValid())
		{
			float Significance = 0.f;
			DistToViewOrigin = FVector::DistSquared(Owner.Get()->GetActorLocation(), Viewpoint.GetLocation());
			switch (SignificanceDecisionMode)
			{
			case ENeonSignificanceDecisionMode::Render:
				Significance = GetSignificanceLevelByRender(WasOwnerActorRendered());
				break;
			case ENeonSignificanceDecisionMode::Distance:
				Significance = GetSignificanceLevelByDistance(DistToViewOrigin);
				break;
			case ENeonSignificanceDecisionMode::DistanceAndRender:
				Significance = GetSignificanceLevelByDistanceAndRender(DistToViewOrigin, WasOwnerActorRendered());
				break;
			default:
				Significance = 1.0f;
				break;
			}

			if (Significance < 1.0f)
			{
				//hard code TODO state based new significance algorithm
				if (IsOwnerStill() && Significance < 1.0f)
				{
					Significance = FMath::Max(0, Significance - 0.5f);
				}
			}

// 			if (GetNetMode() == NM_Client)
// 			{
// #if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
// 				// 限制客户端重要度一定要大于等于服务器重要度
// 				if (FNeonSignificanceCVars::CVarNeonSignificanceClientGreaterThanServer.GetValueOnAnyThread() > 0)
// #endif
// 				{
// 					if (Significance < ReplicatedSignificance)
// 					{
// 						Significance = ReplicatedSignificance;
// 					}
// 				}
// 			}

			return Significance;
		}
	}

	return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
}

void UNeonSignificanceComponent::PostSignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo,
	float OldSignificance, float Significance, bool bFinal)
{
	if (Significance != OldSignificance)
	{
		BroadcastNewSignificanceLevel(Significance);
	}
}

bool UNeonSignificanceComponent::IsOwnerStill() const
{
	if (CharacterMovementComponent && CharacterMovementComponent->Velocity.Size() <= 0.1f)
	{
		return true;
	}
	return false;
}

void UNeonSignificanceComponent::OptimizeTickSignificance(float TickInterval, float StrongTickInterval)
{
	GetOwner()->SetActorTickInterval(TickInterval);

	if (Owner.IsValid())
	{
		TArray<UActorComponent*> AllComponents;
		GetOwner()->GetComponents(AllComponents);
		for (UActorComponent* Component : AllComponents)
		{
			if (IsValid(Component) && Component != this)
			{
				UClass* ComponentClass = Component->GetClass();
				if (ExcludedCommonSignificanceComponentClasses.Contains(ComponentClass))
				{
					continue;
				}
				else
				{
					bool bIsExcluded = false;
					for (UClass* ExcludedClass : ExcludedCommonSignificanceComponentClasses)
					{
						if (ComponentClass->IsChildOf(ExcludedClass))
						{
							bIsExcluded = true;
							break;
						}
					}
					if (bIsExcluded)
					{
						continue;
					}
				}
				OptimizeComponentTick(Component, TickInterval);
			}
		}
	}

	// Do not optimize movement component tick rate if we are playing root motion, as it will speed up the root motion
	const bool CanOptimizeMovementComponentTickRate = SkeletalMeshComponent ? !SkeletalMeshComponent->IsPlayingRootMotion() : true;
	OptimizeMovementComponent(CanOptimizeMovementComponentTickRate ? CurrentSignificanceLevel : ENeonSignificanceLevel::Highest);

	OptimizeSkeletalMeshComponent(CurrentSignificanceLevel);

	TArray<UAkComponent*> AkComponents;
	GetOwner()->GetComponents<UAkComponent>(AkComponents);
	for (UAkComponent* AkComponent : AkComponents)
	{
		OptimizeComponentTick(AkComponent, StrongTickInterval);
		OptimizeAkComponent(AkComponent);
	}
}

void UNeonSignificanceComponent::BroadcastNewSignificanceLevel(float Significance)
{
	CurrentSignificance = Significance;
// 	if (GetNetMode() != NM_Client)
// 	{
// #if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
// 		float ReplicateUpdateInterval = FNeonSignificanceCVars::CVarNeonSignificanceClientGreaterThanServer.GetValueOnAnyThread();
// 		if (ReplicateUpdateInterval > 0)
// #endif
// 		{
// 			//if (LastReplicatedSignificanceUpdateTimeStamp < 0.f || GetWorld()->TimeSince(LastReplicatedSignificanceUpdateTimeStamp) > ReplicateUpdateInterval)
// 			{
// 				ReplicatedSignificance = CurrentSignificance;
// 				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedSignificance, this);
// 				LastReplicatedSignificanceUpdateTimeStamp = GetWorld()->GetTimeSeconds();
// 			}
// 		}
// 	}
	const int Index = GetIntIndexBasedOnSignificanceFloatValue(Significance);
	BroadcastNewSignificanceLevel((ENeonSignificanceLevel)Index);
}

void UNeonSignificanceComponent::BroadcastNewSignificanceLevel(ENeonSignificanceLevel SignificanceLevel)
{
	if (CurrentSignificanceLevel != SignificanceLevel)
	{
		CurrentSignificanceLevel = SignificanceLevel;
		const int SignificanceLevelInt = (int)SignificanceLevel;
		const float TickInterval = CommonOptimizedTickParameters[SignificanceLevelInt].TickInterval;
		const float TickInterval2 = StrongOptimizedTickParameters[SignificanceLevelInt].TickInterval;
		OnSignificanceChanged.Broadcast(CurrentSignificanceLevel, CurrentSignificance);
		bool bEnableTickOptimized = true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		bEnableTickOptimized = FNeonSignificanceCVars::CVarNeonSignificanceTick.GetValueOnAnyThread() > 0;
#endif
		if (bEnableTickOptimized)
		{
			OptimizeTickSignificance(TickInterval, TickInterval2);
		}

		//TODO FNiagaraScalabilityManager
		if (NiagaraComponent)
		{
			// TODO: 奶瓜优化
			//NiagaraComponent->SetAndCacheSystemSignificanceIndex((int)SignificanceLevel);
		}

		bool bEnableAnimOptimized = true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		bEnableAnimOptimized = FNeonSignificanceCVars::CVarNeonSignificanceAnim.GetValueOnAnyThread() > 0;
#endif

		if (bEnableAnimOptimized)
		{
			UpdateSkinnedComponentSignificance();
		}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (FNeonSignificanceCVars::CVarNeonSignificanceDebug.GetValueOnAnyThread() > 1)
		{
			UE_LOG(LogNeonSignificance, Log, TEXT("Broadcast significance level %d TickInterval %f "), (int)CurrentSignificanceLevel, TickInterval);
		}
#endif
	}
}

void UNeonSignificanceComponent::UpdateSkinnedComponentSignificance()
{
	// TODO: 实现
}

void UNeonSignificanceComponent::SetSkeletalMeshComponentUROParams(const TArray<int32>& FrameSkipTable) const
{
	if (SkeletalMeshComponent && bEnableSkeletalMeshURO)
	{
		if (FAnimUpdateRateParameters* AnimUpdateRateParams = SkeletalMeshComponent->AnimUpdateRateParams)
		{
			SkeletalMeshComponent->bEnableUpdateRateOptimizations = true;
			AnimUpdateRateParams->bShouldUseLodMap = true;
			AnimUpdateRateParams->bShouldUseMinLod = false;
			
			const int32 TableNum = FrameSkipTable.Num();
			TMap<int32, int32>& LODToFrameSkipMap = AnimUpdateRateParams->LODToFrameSkipMap;
			LODToFrameSkipMap.Empty(TableNum);
			for (int32 Index = 0; Index < TableNum; ++Index)
			{
				LODToFrameSkipMap.Add(Index, FrameSkipTable[Index]);
			}
		}
	}
}
