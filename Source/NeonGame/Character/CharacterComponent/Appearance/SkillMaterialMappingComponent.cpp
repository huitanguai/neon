// Fill out your copyright notice in the Description page of Project Settings.


#include "SkillMaterialMappingComponent.h"

#include "CharacterAppearanceComponent.h"
#include "GroomComponent.h"
#include "LyraLogChannels.h"
#include "AbilitySystem/Abilities/Hero/Hero1003/Bait/InvisibleSkillOverrideMaterialData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StaticMesh.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "Tools/NeonLogSetting.h"

// Sets default values for this component's properties
USkillMaterialMappingComponent::USkillMaterialMappingComponent()
    :SkillMaterialDataAssetPath(TEXT("/Game/Gameplay/GAS/Hero1003/DA_Recharge_Invisibile.DA_Recharge_Invisibile"))
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    bWantsInitializeComponent = true;

    ConstructorHelpers::FObjectFinder<UInvisibleSkillOverrideMaterialData> AssetFinder(*SkillMaterialDataAssetPath);
    if (AssetFinder.Succeeded())
    {
        SkillMaterialDataAsset = AssetFinder.Object;
    }
}

void USkillMaterialMappingComponent::RegisterOriginalMaterialInCache(const UObject* MidOuter, UMeshComponent* MeshComponent, int32 MaterialIndex, UMaterialInterface* OriginalMat)
{
    if (OriginalMat == nullptr)
        return;
    
    // 原材质
    UMaterialInstance* OriginalMaterial = Cast<UMaterialInstance>(OriginalMat);
    if (OriginalMaterial == nullptr)
        return;

    // 原母材质
    UMaterialInterface* OriginalParentMaterial = OriginalMaterial->Parent;
    if (OriginalParentMaterial == nullptr)
        return;
        
    if (MidOuter == nullptr)
    {
        OriginalMaterial->SetFlags(RF_Transient);
        OriginalParentMaterial->SetFlags(RF_Transient);
    }
        
    if (!MaterialIndexCacheMap.Contains(MeshComponent))
    {
        MaterialIndexCacheMap.Emplace(MeshComponent);
    }
    if (!MaterialIndexCacheMap[MeshComponent].ParentMaterialInstanceIndexMap.Contains(OriginalParentMaterial))
    {
        MaterialIndexCacheMap[MeshComponent].ParentMaterialInstanceIndexMap.Emplace(OriginalParentMaterial);
    }
    if (!MaterialIndexCacheMap[MeshComponent].OriginalMaterialInstanceIndexMap.Contains(MaterialIndex))
    {
        MaterialIndexCacheMap[MeshComponent].OriginalMaterialInstanceIndexMap.Emplace(MaterialIndex);
    }
            
    MaterialIndexCacheMap[MeshComponent].ParentMaterialInstanceIndexMap[OriginalParentMaterial].MaterialIndices.Emplace(MaterialIndex);
    MaterialIndexCacheMap[MeshComponent].OriginalMaterialInstanceIndexMap[MaterialIndex] = OriginalMaterial;
}

void USkillMaterialMappingComponent::UnRegisterOriginalMaterialInCache(UMeshComponent* MeshComponent)
{
    RestoreOriginalMaterials(MeshComponent);
    if (MaterialIndexCacheMap.Contains(MeshComponent))
    {
        MaterialIndexCacheMap.Remove(MeshComponent);
    }
}

void USkillMaterialMappingComponent::CacheMaterialIndicesForMeshComponents(TArray<UMeshComponent*> MeshComponents)
{
    if (MeshComponents.IsEmpty())
        return;

    const UWorld* World = GEngine->GetWorldFromContextObject(this, EGetWorldErrorMode::ReturnNull);
    const UObject* MidOuter = !EnumHasAnyFlags(EMIDCreationFlags::None, EMIDCreationFlags::Transient) && World && !World->IsGameWorld() ? this : nullptr;
    
    for (UMeshComponent* MeshComponent : MeshComponents)
    {
        TArray<UMaterialInterface*> Materials = MeshComponent->GetMaterials();

        USkeletalMeshComponent* SKMeshComp = Cast<USkeletalMeshComponent>(MeshComponent);
        if (SKMeshComp && SKMeshComp->GetSkinnedAsset() != nullptr)
        {
            // 从AssetUtils获取原始材质引用，而非动态材质
            TArray<FSkeletalMaterial> SkeletalMaterials = SKMeshComp->GetSkinnedAsset()->GetMaterials();
            CacheMaterialIndicesForSkeletalMesh(MidOuter, MeshComponent, SkeletalMaterials);
        }

        UStaticMeshComponent* StaticMeshComp = Cast<UStaticMeshComponent>(MeshComponent);
        if(StaticMeshComp && StaticMeshComp->GetStaticMesh() != nullptr)
        {
            TArray<FStaticMaterial> StaticMaterials = StaticMeshComp->GetStaticMesh()->GetStaticMaterials();
            CacheMaterialIndicesForStaticMesh(MidOuter, MeshComponent, StaticMaterials);
        }

        UGroomComponent* GroomComp = Cast<UGroomComponent>(MeshComponent);
        if (GroomComp && Materials.Num() > 0 && GroomComp->GroomGroupsDesc.Num() > 0)
        {
            int32 NumMaterials = Materials.Num();
            TArray<UMaterialInterface*> MaterialsRaw;
            for (int32 MaterialIndex = 0; MaterialIndex < NumMaterials; ++MaterialIndex)
            {
                UMaterialInterface* Material = GroomComp->GetMaterial(MaterialIndex);
                UMaterialInterface* OriginalMaterial = GetGroomOriginalMaterial(Material);
                RegisterOriginalMaterialInCache(MidOuter, MeshComponent, MaterialIndex, OriginalMaterial);
            }
        }
    }
}

void USkillMaterialMappingComponent::ReplaceMaterialAndCopyOverrideParams(
    UMeshComponent* InMeshComponent,
    const ESkillEffectStatus SkillEffectStatus
)
{
    if (MaterialIndexCacheMap.IsEmpty() || !MaterialIndexCacheMap.Contains(InMeshComponent) || !MaterialIndexCacheMap[InMeshComponent].IsValid())
        return;
    
    DynamicMaterialInstanceMap.Emplace(InMeshComponent);
    
    TArray<FSkillMaterialOverrideEntry> SkillMaterialOverrideArray;
    const bool bGetSkillMaterialOverrideArray = GetSkillMaterialOverrideArray(SkillEffectStatus, SkillMaterialOverrideArray);
    if (!bGetSkillMaterialOverrideArray)
        return;

    // 一些组件每次替换材质前需要特殊处理, 比如GroomComponent
    HandleSpecialComponent(InMeshComponent);
    
    for (auto [SourceMaterialInstance, SkillEffectOverrideMaterial] : SkillMaterialOverrideArray)
    {
        TArray<TObjectPtr<UMaterialInterface>> AncestorMaterialInterfaceArr;

        // 检查该MeshComp身上所有的材质, 如果祖先材质是SourceMaterialInstance, 则替换该材质
        if (FindMaterialsByAncestor(InMeshComponent, SourceMaterialInstance, AncestorMaterialInterfaceArr))
        {
            for (TObjectPtr<UMaterialInterface>& ParentMaterialInterface : AncestorMaterialInterfaceArr)
            {
                // 材质下标
                for (const int32 MaterialIndex : MaterialIndexCacheMap[InMeshComponent].ParentMaterialInstanceIndexMap[ParentMaterialInterface].MaterialIndices)
                {
                    ReplaceMaterialAndCopyOverrideParamsInternal(InMeshComponent, MaterialIndex, SkillEffectOverrideMaterial.Get());
                }
            }
        }
    }
}

void USkillMaterialMappingComponent::ReplaceMaterialAndCopyOverrideParamsInternal(
    UMeshComponent* InMeshComponent,
    const int32 MaterialIndex,
    UMaterialInterface* SkillOverrideMaterial
)
{
    if (!SkillOverrideMaterial->IsValidLowLevel())
        return;

    if (!MaterialIndexCacheMap[InMeshComponent].OriginalMaterialInstanceIndexMap.Contains(MaterialIndex))
        return;

    UMaterialInterface* OldMaterial = MaterialIndexCacheMap[InMeshComponent].OriginalMaterialInstanceIndexMap[MaterialIndex];
    UMaterialInstance* OldMaterialInstance = Cast<UMaterialInstance>(OldMaterial);

    //创建新的Dynamic Material实例
    UMaterialInstanceDynamic* NewMID = UMaterialInstanceDynamic::Create(SkillOverrideMaterial, InMeshComponent);

    if (OldMaterialInstance)
    {
        NewMID->CopyParameterOverrides(OldMaterialInstance);
    }
    
    InMeshComponent->SetMaterial(MaterialIndex, NewMID);
    DynamicMaterialInstanceMap[InMeshComponent].MaterialInstanceDynamics.Emplace(NewMID);
}

void USkillMaterialMappingComponent::RestoreOriginalMaterials(UMeshComponent* InMeshComponent)
{
    if (!MaterialIndexCacheMap.Contains(InMeshComponent))
    {
        NEON_UE_LOG(this, LogNeonBase, Error, TEXT("MaterialIndexCacheMap does not contain %s!"), *InMeshComponent->GetName());
        return;
    }

    // hxy: 局内关Groom
    UGroomComponent* GroomComp = Cast<UGroomComponent>(InMeshComponent);
    if (GroomComp && GroomComp->GroomGroupsDesc.Num() > 0)
    {
        // 还原LOD
        GroomComp->SetForcedLOD(0);
        for (auto& GroupDesc : GroomComp->GroomGroupsDesc)
        {
            GroupDesc.LODBias = 0;
        }
        GroomComp->MarkRenderStateDirty();
    }

    FMaterialIndexCache MaterialIndexCache = GetMaterialIndexCache(InMeshComponent);
    if (!MaterialIndexCache.IsValid())
        return;
    
    TArray<UMaterialInterface*> Materials = InMeshComponent->GetMaterials();
    for (int MaterialIndex = 0; MaterialIndex < Materials.Num(); MaterialIndex++)
    {
        if (MaterialIndexCache.OriginalMaterialInstanceIndexMap.Contains(MaterialIndex) && MaterialIndexCache.OriginalMaterialInstanceIndexMap[MaterialIndex]->IsValidLowLevel())
        {
            InMeshComponent->SetMaterial(MaterialIndex, MaterialIndexCache.OriginalMaterialInstanceIndexMap[MaterialIndex]);
        }
    }
}

void USkillMaterialMappingComponent::SetScalarParameterOnMaterials(const UMeshComponent* InMeshComponent, FName ParameterName, float ParamValue)
{
    if (!DynamicMaterialInstanceMap.Contains(InMeshComponent))
    {
        if (InMeshComponent)
        {
            NEON_UE_LOG(this, LogNeonBase, Error, TEXT("DynamicMaterialInstanceMap does not contain %s!, %hs"), *InMeshComponent->GetName(), __FUNCTION__);
        }
        return;
    }
    
    for (UMaterialInstanceDynamic* MID : DynamicMaterialInstanceMap[InMeshComponent].MaterialInstanceDynamics)
    {
        MID->SetScalarParameterValue(ParameterName, ParamValue);
    }
}

FMaterialIndexCache USkillMaterialMappingComponent::GetMaterialIndexCache(UMeshComponent* InMeshComponent)
{
    if (MaterialIndexCacheMap.Contains(InMeshComponent))
    {
        return MaterialIndexCacheMap[InMeshComponent];
    }

    return FMaterialIndexCache();
}

UMaterialInterface* USkillMaterialMappingComponent::GetGroomOriginalMaterial(UMaterialInterface* Material)
{
    if (!Material)
        return nullptr;
    
    // 如果是动态材质实例, 则是运行中获取
    if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material))
    {
        // Parent是原材质
        if (UMaterialInstance* MatInst = Cast<UMaterialInstance>(MID->Parent))
        {
            // 再往上找Parent是原材质的母材质
            return MatInst;
        }
    }
    
    return Material;
}

bool USkillMaterialMappingComponent::GetSkillMaterialOverrideArray(const ESkillEffectStatus SkillEffectStatus, TArray<FSkillMaterialOverrideEntry>& OutMaterialOverrideList)
{
    if (!SkillMaterialDataAsset->IsValidLowLevel())
        return false;

    const FSkillMaterialOverrideList OverrideList = SkillMaterialDataAsset->FindOverrideMaterial(SkillEffectStatus);
    OutMaterialOverrideList = OverrideList.MaterialOverrideList;
    return true;
}

void USkillMaterialMappingComponent::HandleSpecialComponent(UMeshComponent* InMeshComponent)
{
    if (UGroomComponent* GroomComp = Cast<UGroomComponent>(InMeshComponent))
    {
        HandleGroomComponent(GroomComp);
    }
}

void USkillMaterialMappingComponent::HandleGroomComponent(UGroomComponent* GroomComp)
{
    // 切换LOD
    if (GroomComp->GroomGroupsDesc.Num() > 0)
    {
        GroomComp->SetForcedLOD(2);
        for (auto& GroupDesc : GroomComp->GroomGroupsDesc)
        {
            GroupDesc.LODBias = 2;
        }
        // 很关键, 必须调用否则不生效
        GroomComp->MarkRenderStateDirty();
    }
}

bool USkillMaterialMappingComponent::FindMaterialsByAncestor(UMeshComponent* InMeshComponent, UMaterialInterface* TargetAncestorMaterial, TArray<TObjectPtr<UMaterialInterface>>& OutFoundMaterials)
{
    bool bFound = false;
    TMap<TObjectPtr<UMaterialInterface>, FMaterialIndices> IndexMap = MaterialIndexCacheMap[InMeshComponent].ParentMaterialInstanceIndexMap;
    for (TPair<TObjectPtr<UMaterialInterface>, FMaterialIndices>& Pair : IndexMap)
    {
        TObjectPtr<UMaterialInterface> ParentMaterialIter = Pair.Key;
        if (IsDerivedFrom(ParentMaterialIter, TargetAncestorMaterial))
        {
            bFound = true;
            OutFoundMaterials.AddUnique(ParentMaterialIter);
        }
    }
    return bFound;
}

bool USkillMaterialMappingComponent::IsDerivedFrom(UMaterialInterface* MaterialToCheck, UMaterialInterface* PotentialAncestor)
{
    if (MaterialToCheck == nullptr)
        return false;
    
    if (MaterialToCheck == PotentialAncestor)
        return true;

    UMaterialInstance* ParentMaterialInstance = Cast<UMaterialInstance>(MaterialToCheck);
    if (ParentMaterialInstance == nullptr)
        return false;
        
    return IsDerivedFrom(ParentMaterialInstance->Parent, PotentialAncestor);
}

void USkillMaterialMappingComponent::ClearCachedMaterials()
{
    // MaterialIndexCacheMap.Empty();
    DynamicMaterialInstanceMap.Empty();
}

void USkillMaterialMappingComponent::CacheMaterialIndicesForSkeletalMesh(const UObject* MidOuter, UMeshComponent* MeshComponent, TArray<FSkeletalMaterial> InMaterials)
{
    for (int MaterialIndex = 0; MaterialIndex < InMaterials.Num(); MaterialIndex++)
    {
        UMaterialInterface* OriginalMat = InMaterials[MaterialIndex].MaterialInterface;
        RegisterOriginalMaterialInCache(MidOuter, MeshComponent, MaterialIndex, OriginalMat);
    }
}

void USkillMaterialMappingComponent::CacheMaterialIndicesForStaticMesh(const UObject* MidOuter, UMeshComponent* MeshComponent, TArray<FStaticMaterial> InMaterials)
{
    for (int MaterialIndex = 0; MaterialIndex < InMaterials.Num(); MaterialIndex++)
    {
        UMaterialInterface* OriginalMat = InMaterials[MaterialIndex].MaterialInterface;
        RegisterOriginalMaterialInCache(MidOuter, MeshComponent, MaterialIndex, OriginalMat);
    }
}

bool USkillMaterialMappingComponent::ShouldApplySkillMaterialToMesh(UMeshComponent* InMeshComponent, const ESkillEffectStatus SkillEffectStatus)
{
    if (MaterialIndexCacheMap.IsEmpty() || !MaterialIndexCacheMap.Contains(InMeshComponent) || !MaterialIndexCacheMap[InMeshComponent].IsValid())
    {
        if (InMeshComponent)
        {
            NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("MaterialIndexCacheMap does not contain %s!, %hs"), *InMeshComponent->GetName(), __FUNCTION__);
        }
        return false;
    }
    
    TArray<FSkillMaterialOverrideEntry> SkillMaterialOverrideArray;
    const bool bGetSkillMaterialOverrideArray = GetSkillMaterialOverrideArray(SkillEffectStatus, SkillMaterialOverrideArray);
    if (!bGetSkillMaterialOverrideArray)
        return false;
    
    for (auto [OriginalParentMaterialInstance, SkillEffectOverrideMaterial] : SkillMaterialOverrideArray)
    {
        TArray<TObjectPtr<UMaterialInterface>> ParentMaterialInterface;
        if (FindMaterialsByAncestor(InMeshComponent, OriginalParentMaterialInstance, ParentMaterialInterface))
        {
            return true;
        }
    }
    return false;
}

bool USkillMaterialMappingComponent::ShouldRestoreMaterialForMesh(UMeshComponent* InMeshComponent)
{
    if (!DynamicMaterialInstanceMap.Contains(InMeshComponent))
    {
        if (InMeshComponent)
        {
            NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("DynamicMaterialInstanceMap does not contain %s!, %hs"), *InMeshComponent->GetName(), __FUNCTION__);
        }
        return false;
    }
    return true;
}

