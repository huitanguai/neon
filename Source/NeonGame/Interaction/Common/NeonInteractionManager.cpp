
#include "NeonInteractionManager.h"

#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "NeonInteractorInterface.h"
#include "SceneView.h"
#include "Subsystems/SubsystemBlueprintLibrary.h"
#include "Tools/NeonLogSetting.h"


static float AngleBetweenTwoVectors2D(FVector VectorA, FVector VectorB)
{
	float Angle = 0;
	float DotProduct = VectorA.X * VectorB.X + VectorA.Y * VectorB.Y;
	float LengthProduct = VectorA.Size2D() * VectorB.Size2D();
	Angle = FMath::Acos(DotProduct / LengthProduct);
	return Angle;
}

static float AngleBetweenTwoVectors(FVector VectorA, FVector VectorB)
{
	float Angle = 0;
	float DotProduct = FVector::DotProduct(VectorA, VectorB);
	float LengthProduct = VectorA.Size() * VectorB.Size();
	Angle = FMath::Acos(DotProduct / LengthProduct);
	return Angle;
}


UNeonInteractionManager* UNeonInteractionManager::Get(const UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		return World->GetSubsystem<UNeonInteractionManager>();
	}
	return nullptr;
}

void UNeonInteractionManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (!SpatialQueryGrid.IsValid())
	{
		SpatialQueryGrid = MakeUnique<FNeonInteractionHashGrid>();
	}
}

void UNeonInteractionManager::Deinitialize()
{
	Super::Deinitialize();

	if (SpatialQueryGrid)
	{
		SpatialQueryGrid->Clear();
		SpatialQueryGrid.Reset();
	}

	PendingUpdates.Empty();
}

void UNeonInteractionManager::AddToMovingList(UNeonInteractionComponent* InteractionComp)
{
	PendingUpdates.Add(InteractionComp);
}

TStatId UNeonInteractionManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonInteractionManager, STATGROUP_Tickables);
}

void UNeonInteractionManager::Tick(float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonInteractionManager::Tick);
	
	for (auto &It: QuerySources)
	{
		if (IsValid(It.Get())) 
		{
			if (auto NeonInteractorInterface = Cast<INeonInteractorInterface>(It.Get())) 
			{
				// 刷新交互信息
				NeonInteractorInterface->UpdateInteractionInfo(DeltaTime);
			}
		}
	}
}

void UNeonInteractionManager::RegisterInteractionComp(UNeonInteractionComponent* InteractionComp)
{
	if (InteractionComp)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(RegisterInteractionComp);
		
		// 空间搜索树
		SpatialQueryGrid->Insert(InteractionComp);
	}
}

void UNeonInteractionManager::UnRegisterInteractionComp(UNeonInteractionComponent* InteractionComp)
{
	if (InteractionComp)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UnRegisterInteractionComp);
		
		PendingUpdates.Remove(InteractionComp);
		SpatialQueryGrid->Remove(InteractionComp);
	}
}

void UNeonInteractionManager::RegisterInteractor(const TScriptInterface<INeonInteractorInterface>& QuerySource)
{
	// 记录交互者
	if (!QuerySources.Contains(QuerySource.GetObject()))
	{
		QuerySources.Add(QuerySource.GetObject());
	}
}

void UNeonInteractionManager::UnRegisterInteractor(const TScriptInterface<INeonInteractorInterface>& QuerySource)
{
	// 移除交互者
	QuerySources.Remove(QuerySource.GetObject());
}


template <typename ContainerType>
bool UNeonInteractionManager::GetAvailableInteractions(const FNeonInteractorQueryParams& Params, ContainerType& OutInteractions, bool CheckCanInteract)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(QueryInteractions);

	// 刷新列表内的交互组件
	if (PendingUpdates.Num() > 0)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(HandlePendingUpdates);
		TSet<TObjectPtr<UNeonInteractionComponent>> Updates = PendingUpdates;
		PendingUpdates.Empty();
		
		for (UNeonInteractionComponent* InteractionComponent : Updates)
		{
			SpatialQueryGrid->Update(InteractionComponent);
		}
	}
	
	OutInteractions.Empty();

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
	{
		DrawDebugCircle(GetWorld(), Params.QueryLocation, Params.QueryExtent, 15, FColor::Cyan, false, Params.QueryInternal, 0, 5, FVector(1,0,0), FVector(0,1,0));
	}
#endif
	
	// 碰撞检测Lambada表达式
	auto CollisionTest = [&](UNeonInteractionComponent*& InteractionComponent)-> bool
	{
		// 不需要射线检测
		if (!InteractionComponent->GetInteractionConfig().bRequireLineTrace)
		{
			return true;
		}
		
		FCollisionQueryParams CollisionQueryParams(SCENE_QUERY_STAT(ECC_Visibility), false);
		CollisionQueryParams.AddIgnoredActor(Params.NeonInteractorInterface->GetInterface()->GetInteractingPawn());
		CollisionQueryParams.AddIgnoredActor(InteractionComponent->GetOwner());
		// 交互物件位置
		FVector InteractorLocation = InteractionComponent->GetOwnerInteractLocation();
		
		// 判定交互物件是否被其他东西阻挡
		FHitResult Hit;
		for (auto& TraceStartLocation : Params.CollisionTestStartLocations)
		{
			bool bCollideWithSomething = false;
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
			{
				// 绘制阻碍交互的碰撞
				bCollideWithSomething = UKismetSystemLibrary::LineTraceSingle(this, TraceStartLocation, InteractorLocation, 
					UEngineTypes::ConvertToTraceType(ECollisionChannel::ECC_Visibility), false, 
					{Params.NeonInteractorInterface->GetInterface()->GetInteractingPawn(), InteractionComponent->GetOwner()}, 
					EDrawDebugTrace::ForDuration, Hit, true);
			}
			else
#endif
			{
				bCollideWithSomething = InteractionComponent->GetWorld()->LineTraceSingleByChannel(Hit, TraceStartLocation, InteractorLocation, ECC_Visibility, CollisionQueryParams);
			}

			if (bCollideWithSomething)
			{
				return false;
			}
		}
		
		return true;
	};

	// 构造查询参数, 查询当前位置附近的可交互物件, 位置+范围
	TArray<UNeonInteractionComponent*> QueryResult;
	SpatialQueryGrid->QueryRect(Params.QueryLocation, Params.QueryExtent, QueryResult);
	
	for (auto& InteractionComponent : QueryResult)
	{
		const auto& InteractionConfig = InteractionComponent->GetInteractionConfig();
		if (IsValid(InteractionComponent) && IsValid(InteractionComponent->GetOwner()))
		{
			// 检查该物件是否可交互
			if (CheckCanInteract)
			{
				bool CanInteractWith = InteractionComponent->CanInteractWith(*Params.NeonInteractorInterface, false);
				if (!CanInteractWith)
				{
					continue;
				}
			}
			
			// 最大交互距离 与 最小交互距离
			const float MaxInteractionDistSq = InteractionConfig.MaxRadius * InteractionConfig.MaxRadius;
			const float MinInteractionDistSq = InteractionConfig.MinRadius * InteractionConfig.MinRadius;
			// 交互物件位置
			FVector InteractionLocation = InteractionComponent->GetOwnerInteractLocation();

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
			{
				// 绘制交互物件调试信息
				DrawDebugLine(GetWorld(), InteractionLocation+FVector(0.0f, 0.0f, 100.0f), 
					InteractionLocation+FVector(0.0f, 0.0f, -100.0f), FColor::Orange, false, 0.5f);
				DrawDebugSphere(GetWorld(), InteractionLocation, 80.0f, 16, FColor::Orange, false, 0.5f);
			}
#endif
			
			auto& QueryType = InteractionConfig.QueryType;
			// 投影到2D平面
			if (QueryType == ENeonInteractionQueryType::EProject2XY)
			{
				// 角度过滤
				if (InteractionConfig.Angle<=0 || AngleBetweenTwoVectors2D(Params.QueryDirection, InteractionLocation-Params.QueryLocation) < InteractionConfig.Angle)
				{
					const float DistSq = FVector::DistSquaredXY(Params.QueryLocation, InteractionLocation);
					// 距离满足条件
					if (DistSq >= MinInteractionDistSq && DistSq <= MaxInteractionDistSq)
					{
						if (!InteractionConfig.bRequireLineTrace || CollisionTest(InteractionComponent))
						{
							OutInteractions.Add(InteractionComponent);
						}
					}
				}
			}
		}
	}

	return true;
}

void UNeonInteractionManager::OnTargetInteracting(const UNeonInteractionComponent* InteractionComp, bool bActive) const
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
	{
		FVector InteractionLocation = InteractionComp->GetOwnerInteractLocation();
		FColor DrawColor = bActive? FColor::Green: FColor::Blue;
		// 绘制交互物件调试信息
		DrawDebugSphere(GetWorld(), InteractionLocation, 150.0f, 16, DrawColor, false, 5.0f);
	}
#endif
}

template bool UNeonInteractionManager::GetAvailableInteractions<TArray<UNeonInteractionComponent*>>(const FNeonInteractorQueryParams& Params, TArray<UNeonInteractionComponent*>& OutInteractions, bool CheckCanInteract);
template bool UNeonInteractionManager::GetAvailableInteractions<TSet<UNeonInteractionComponent*>>(const FNeonInteractorQueryParams& Params, TSet<UNeonInteractionComponent*>& OutInteractions, bool CheckCanInteract);


bool FNeonInteractionConfig::InScreenRegion(const FVector& WorldPosition, APlayerController* PlayerController) const
{
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (!LocalPlayer)
	{
		return false;
	}
	
	if (UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient)
	{
		FVector2D ScreenPosition;
		FSceneViewProjectionData ProjectionData;
		FViewport* Viewport = ViewportClient->Viewport;
		
		if (LocalPlayer->GetProjectionData(Viewport, ProjectionData))
		{
			FMatrix const ViewProjectionMatrix = ProjectionData.ComputeViewProjectionMatrix();
			FIntRect ViewRect = ProjectionData.GetConstrainedViewRect();
			bool bResult = FSceneView::ProjectWorldToScreen(WorldPosition, ViewRect, ViewProjectionMatrix, ScreenPosition);
			ScreenPosition -= FVector2D(ProjectionData.GetConstrainedViewRect().Min);
			bResult = bResult && PlayerController->PostProcessWorldToScreen(WorldPosition, ScreenPosition, true);
			if (bResult)
			{
				// Normalize
				ScreenPosition = ScreenPosition / FVector2D(ViewRect.Width(), ViewRect.Height());
				return ScreenRegion.IsInside(ScreenPosition);
			}
		}
	}
	return false;
}