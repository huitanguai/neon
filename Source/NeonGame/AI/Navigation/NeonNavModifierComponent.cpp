#include "NeonNavModifierComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "GeometryCollection/GeometryCollectionComponent.h"

void UNeonNavModifierComponent::CalculateBounds() const
{
	// 使用UE原生逻辑，额外过滤掉是否对导航有影响/是否开启碰撞/是否被过滤策略排除
	
	const AActor* MyOwner = GetOwner();
	if (!MyOwner)
	{
		return;
	}

	Bounds = FBox(ForceInit);
    ComponentBounds.Reset();
    for (UActorComponent* Component : MyOwner->GetComponents())
    {
    	UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Component);
    	if (PrimComp
			&& PrimComp->IsRegistered()
			&& (bSkipCollisionCheckWhenCalcBounds || PrimComp->IsCollisionEnabled())
			&& (bSkipCanAffectNavigationCheckWhenCalcBounds || PrimComp->CanEverAffectNavigation())
			&& ShouldIncludeComponent(PrimComp, MyOwner))
    	{
    		UBodySetup* BodySetup = PrimComp->GetBodySetup();
    		if (BodySetup)
    		{
    			Bounds += PrimComp->Bounds.GetBox();
    				
    			const FTransform& ParentTM = PrimComp->GetComponentTransform();
    			PopulateComponentBounds(ParentTM, *BodySetup);
    		}
    		else if (const UGeometryCollectionComponent* GeometryCollection = Cast<UGeometryCollectionComponent>(PrimComp))
    		{
    			// If it's a GC, use the bodySetups from the proxyMeshes.
    			if (const TObjectPtr<const UGeometryCollection> RestCollection = GeometryCollection->RestCollection)
    			{
    				Bounds += GeometryCollection->Bounds.GetBox();

					const FGeometryCollectionProxyMeshData& ProxyMeshData = RestCollection->RootProxyData;
					for (int32 MeshIdx = 0; MeshIdx < ProxyMeshData.ProxyMeshes.Num(); ++MeshIdx)
    				{
						const TObjectPtr<UStaticMesh>& ProxyMesh = ProxyMeshData.ProxyMeshes[MeshIdx];
    					if (ProxyMesh != nullptr)
    					{
    						const UBodySetup* Body = ProxyMesh->GetBodySetup();
    						if (Body)
    						{
    							const FTransform& ParentTM = PrimComp->GetComponentTransform();
								const FTransform LocalMeshTransform(ProxyMeshData.GetMeshTransform(MeshIdx));
    							PopulateComponentBounds(LocalMeshTransform* ParentTM, *Body);
    						}
    					}
    				}
    			}
    		}	
    	}
    }

    if (ComponentBounds.Num() == 0)
    {
    	Bounds = FBox::BuildAABB(MyOwner->GetActorLocation(), FailsafeExtent);
    	ComponentBounds.Add(FRotatedBox(Bounds, MyOwner->GetActorQuat()));
    }

    for (int32 Idx = 0; Idx < ComponentBounds.Num(); Idx++)
    {
    	const FVector BoxOrigin = ComponentBounds[Idx].Box.GetCenter();
    	const FVector BoxExtent = ComponentBounds[Idx].Box.GetExtent();

    	const FVector NavModBoxOrigin = FTransform(ComponentBounds[Idx].Quat).InverseTransformPosition(BoxOrigin);
    	ComponentBounds[Idx].Box = FBox::BuildAABB(NavModBoxOrigin, BoxExtent);
    }
}

bool UNeonNavModifierComponent::ShouldIncludeComponent(const UPrimitiveComponent* PrimComp, const AActor* Owner) const
{
	if (PrimComp == nullptr)
	{
		return false;
	}

	const bool bExcludedByList = ExcludeComponents.Contains(PrimComp) || RuntimeExcludeComponents.Contains(PrimComp);
	const bool bExcludedByTag = (ExcludeComponentTag != NAME_None && PrimComp->ComponentHasTag(ExcludeComponentTag))
		|| (Owner && ExcludeActorTag != NAME_None && Owner->ActorHasTag(ExcludeActorTag));
	if (bExcludedByList || bExcludedByTag)
	{
		return false;
	}

	const bool bIncludedByList = IncludeComponents.Contains(PrimComp) || RuntimeIncludeComponents.Contains(PrimComp);
	const bool bIncludedByTag = (IncludeComponentTag != NAME_None && PrimComp->ComponentHasTag(IncludeComponentTag))
		|| (Owner && IncludeActorTag != NAME_None && Owner->ActorHasTag(IncludeActorTag));

	switch (ComponentFilterMode)
	{
	case ENeonNavModComponentFilterMode::AllComponents:
		return true;
	case ENeonNavModComponentFilterMode::Whitelist:
		return (bIncludedByList || bIncludedByTag);
	case ENeonNavModComponentFilterMode::Blacklist:
		return true;
	case ENeonNavModComponentFilterMode::TagDriven:
		return (bIncludedByTag || bIncludedByList);
	default:
		return true;
	}
}

void UNeonNavModifierComponent::AddRuntimeIncludedComponent(UPrimitiveComponent* Component)
{
	if (Component)
	{
		RuntimeIncludeComponents.Add(Component);
		RefreshNavigationModifiers();
	}
}

void UNeonNavModifierComponent::AddRuntimeExcludedComponent(UPrimitiveComponent* Component)
{
	if (Component)
	{
		RuntimeExcludeComponents.Add(Component);
		RefreshNavigationModifiers();
	}
}

void UNeonNavModifierComponent::ClearRuntimeComponentOverrides()
{
	RuntimeIncludeComponents.Reset();
	RuntimeExcludeComponents.Reset();
	RefreshNavigationModifiers();
}
