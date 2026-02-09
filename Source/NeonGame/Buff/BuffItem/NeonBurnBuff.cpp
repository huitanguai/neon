// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBurnBuff.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "AI/Spawn/Partol/PatrolParty/NeonAISpawnPatrolPartyActor.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Particles/ParticleSystemComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Engine/SkeletalMesh.h"

void UNeonBurnBuff::ProcessBuffTick(float DeltaTime)
{
	FNeonDamageContext DamageContext;
	float DPS = CurrentStacks * ValuePerStack;
	DamageContext.Damage = DPS;
	DamageContext.DamageHitResult = CurrentBuffContext.HitResult;
	DamageContext.Instigator = Instigator;
	DamageContext.CommonDamageInfo.OverrideSameTeamDamageMultiplier = OverrideSameTeamDamageMultiplier;
	DamageContext.TeamID = TeamID;
	UNeonHitCommon::ApplyDamage(Owner.Get(), DamageContext);
}

void UNeonBurnBuff::OnBuffApplied(FBuffContext* Context)
{
	Super::OnBuffApplied(Context);

	//NeedFilteredBones.Reset();
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(Owner.Get());
	if (UNeonBlueprintFunctionLibrary::ActorInClient(OwnerCharacter))
	{
		if (IsValid(OwnerCharacter))
		{
			if (UHitReactionComponent* HitReaction = OwnerCharacter->GetHitReactionComponent())
			{
				HitReaction->OnBodyPartDismember.AddUniqueDynamic(this, &ThisClass::HandleBodyPartDismember);
			}
		}
	}
	GetBurnBuffCommonData();
	
	if (FireStartType == EFierStartType::HitBone)
	{
		StartFireByHitBone(Context->HitResult.BoneName, Context->HitResult.Location, Context->HitResult.Normal);
	}
	else if (FireStartType == EFierStartType::FirePosition)
	{
		StartFireByFirePos();
	}
}

void UNeonBurnBuff::OnBuffRemoved(FBuffContext* Context)
{
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(Owner.Get());
	if (UNeonBlueprintFunctionLibrary::ActorInClient(OwnerCharacter))
	{
		if (IsValid(OwnerCharacter))
		{
			if (UHitReactionComponent* HitReaction = OwnerCharacter->GetHitReactionComponent())
			{
				HitReaction->OnBodyPartDismember.RemoveDynamic(this, &ThisClass::HandleBodyPartDismember);
			}
		}
	}
	ClearBurnEffectComponents();
	Super::OnBuffRemoved(Context);
}

UNeonBurnBuff::UNeonBurnBuff()
{
	IgnoreBones.Add(TEXT("ik_foot_root"));
	IgnoreBones.Add(TEXT("ik_hand_root"));
}

void UNeonBurnBuff::AddBurnEffect(TObjectPtr<UFXSystemComponent> BurnFX, const FName& BoneName)
{
	if (!IsValid(BurnFX.Get())) return;

	FBurnEffectInfo NewEffectInfo;
	NewEffectInfo.Effect = BurnFX;
	NewEffectInfo.BoneName = BoneName;
	BurnEffectInfos.Add(NewEffectInfo);
	FireActiveBoneNames.Add(BoneName);

	// 检查是否超出最大数量限制
	if (BurnEffectInfos.Num() > BurnEffectMaxCount)
	{
		// 移除最早的特效
		FireActiveBoneNames.Remove(BurnEffectInfos[0].BoneName);
		UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(BurnEffectInfos[0].Effect.Get());
		BurnEffectInfos.RemoveAt(0);
	}
}

void UNeonBurnBuff::StartFireByHitBone_Implementation(FName BoneName, FVector& Location, FVector& Normal)
{
	if (!Owner.IsValid()) return;
	USkeletalMeshComponent* ShowMesh = Owner->GetComponentByClass<USkeletalMeshComponent>();
	if (!ShowMesh) return;

	//可破坏部位不起火
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Owner))
	{
		if (!DamageableTarget->CanApplyBurningBuff(BoneName))
		{
			return;
		}
	}

	// 检查该骨骼是否已经有火焰效果
	const FName& TargetBoneName = BoneName;
	if (FireActiveBoneNames.Contains(TargetBoneName))
	{
		return;
	}

	TArray<int32> Levels;
	BurnEffectMaps.GetKeys(Levels);
	Levels.Sort();

	UFXSystemAsset* FXAsset = nullptr;
	for (int32 i = Levels.Num() - 1; i >= 0; --i)
	{
		if (CurrentStacks >= Levels[i])
		{
			FXAsset = BurnEffectMaps.FindRef(Levels[i]);
		}
	}

	if (!FXAsset)
	{
		return;
	}

	TObjectPtr<UFXSystemComponent> BurnFX = nullptr;
	if (bIsFireSnap)
	{
		BurnFX = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
			FXAsset, ShowMesh, BoneName,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
	}
	else
	{
		BurnFX = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
			FXAsset, ShowMesh, BoneName,
			Location, Normal.Rotation(), EAttachLocation::KeepWorldPosition, false);
	}


	AddBurnEffect(BurnFX, TargetBoneName);
}

void UNeonBurnBuff::StartFireByFirePos_Implementation()
{
	if (!Owner.IsValid()) return;
	USkeletalMeshComponent* ShowMesh = Owner->GetComponentByClass<USkeletalMeshComponent>();
	if (!ShowMesh) return;

	UUNeonBurnBuffCommonData* BuffCommonData = GetBurnBuffCommonData();
	if (!BuffCommonData) return;

	EffectFireMaterial(ShowMesh);
	
	FString TargetBaseName = UNeonBlueprintFunctionLibrary::GetBlueprintBaseName(Owner.Get()).ToUpper();
	
	if (const FFireStartPosDatas* FireStartPosDatas = BuffCommonData -> BurnBuffFireStartPosDatas.Find(TargetBaseName))
	{
		for (const FFireStartPosData& FirePosData : FireStartPosDatas->FireStartPosDatas)
		{
			if (FireActiveBoneNames.Contains(FirePosData.BoneName))
			{
				continue;
			}
			
			UFXSystemAsset* FXAsset = FirePosData.BurnEffect;

			if (!FXAsset) continue;

			// 生成特效
			TObjectPtr<UFXSystemComponent> BurnFX = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
				FXAsset,
				ShowMesh,
				FirePosData.BoneName,
				FirePosData.Location,
				FirePosData.Rotation,
				EAttachLocation::KeepRelativeOffset,
				false
			);

			if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(BurnFX))
			{
				Niagara->SetVariableFloat(FireEffectSpawnCountFXNiagaraSocketName,
											   FirePosData.BurnEffectSpawnCount);
				Niagara->SetVariableFloat(FireEffectScaleFXNiagaraSocketName,
											   FirePosData.BurnEffectScale);
				Niagara->SetVariableBool(FireEffectUseSkeletalMeshFXNiagaraSocketName, FirePosData.BurnEffectUseSkeletaMesh);
				Niagara->SetVariableFloat(FireEffecColorName, BurnEffectHueColor);
				Niagara->SetVariableFloat(FireEffectColorSaturationName, BurnEffectSaturationColor);
				Niagara->SetVariableFloat(FireEffectColorValueName, BurnEffectValueColor);
				ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(Owner.Get());
				if (IsValid(OwnerCharacter))
				{
					
					//初始化NeedFilteredBones,目前这个特效是直接点燃root，然后所有骨骼都燃烧的，所以可以直接写在这里
					NeedFilteredBones.Reset();
					NeedFilteredBones.Add(FName("root"));

					//根据断肢，获取不需要燃烧的子骨骼
					if (UHitReactionComponent* HitReaction = OwnerCharacter->GetHitReactionComponent())
					{
						TArray<FName> CacheBrokenBones = HitReaction->GetCacheBrokenBones();
							CacheBrokenBones.Append(IgnoreBones);
						USkeletalMeshComponent* SMC = OwnerCharacter->GetComponentByClass<USkeletalMeshComponent>();
						if (!SMC)
						{
							return;
						}
						USkeletalMesh* SkeletalMesh = SMC->GetSkeletalMeshAsset();
						if (!SkeletalMesh)
						{
							return ;
						}
						USkeleton* Skeleton = SkeletalMesh->GetSkeleton();
						if (!Skeleton)
						{
							return;
						}
					
					
						for (auto BoneName : CacheBrokenBones)
						{
							//AddChildBoneFiltered(Skeleton,BoneName);
							NeedFilteredBones.Add(BoneName);
							NeedFilteredBones.Append(UNeonHitCommon::GetAllChildBones(SkeletalMesh,BoneName));
							//UE_LOG(LogTemp,Log,TEXT("BoneFiltered %s"),*BoneName.ToString());
						}
						UNiagaraFunctionLibrary::SetSkeletalMeshDataInterfaceFilteredBones(Niagara,SkeletalMeshInterface,NeedFilteredBones);

						//UE_LOG(LogTemp,Log,TEXT("BoneFiltered %d,%s"),NeedFilteredBones.Num());

					}
				}
				
			}

			AddBurnEffect(BurnFX, FirePosData.BoneName);
		}
	}
}

void UNeonBurnBuff::EffectFireMaterial_Implementation(USkeletalMeshComponent* ShowMesh)
{
	// if (!bEnableFireMaterial) return;
	// if (!ShowMesh) return;
	//
	// UUNeonBurnBuffCommonData* BuffCommonData = GetBurnBuffCommonData();
	// if (!BuffCommonData) return;
	//
	// // 获取当前怪物对应的配置
	// FString TargetBaseName = UNeonBlueprintFunctionLibrary::GetBlueprintBaseName(Owner.Get()).ToUpper();
	// const FFireStartPosDatas* FireStartPosDatas = BuffCommonData -> BurnBuffFireStartPosDatas.Find(TargetBaseName);
	// if (!FireStartPosDatas || !FireStartPosDatas->FireParentMaterial.Get()) return;
	//
	// const int32 MaterialCount = ShowMesh->GetNumMaterials();
 //    
	// for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	// {
	// 	if (UMaterialInterface* MaterialInterface = ShowMesh->GetMaterial(MaterialIndex))
	// 	{
	// 		bool bIsMatchParent = false;
 //            
	// 		if (UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(MaterialInterface))
	// 		{
	// 			bIsMatchParent = UNeonBlueprintFunctionLibrary::IsParentMaterialMatch(
	// 				MaterialInstance, 
	// 				FireStartPosDatas->FireParentMaterial.Get()
	// 			);
	// 		}
	//
	// 		if (bIsMatchParent)
	// 		{
	// 			if (UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(MaterialInterface))
	// 			{
	// 				DynamicMaterial->SetScalarParameterValue(FireMaterialTriggerName, 1.0f);
	// 			}
	// 			else
	// 			{
	// 				UMaterialInstanceDynamic* NewDynamicMaterial = UMaterialInstanceDynamic::Create(MaterialInterface, this);
	// 				ShowMesh->SetMaterial(MaterialIndex, NewDynamicMaterial);
	// 				NewDynamicMaterial->SetScalarParameterValue(FireMaterialTriggerName, 1.0f);
	// 			}
	// 		}
	// 	}
	// }
}

void UNeonBurnBuff::ClearEffectFireMaterial_Implementation(USkeletalMeshComponent* ShowMesh)
{
	// if (!bEnableFireMaterial) return;
	// if (!ShowMesh) return;
	//
	// UUNeonBurnBuffCommonData* BuffCommonData = GetBurnBuffCommonData();
	// if (!BuffCommonData) return;
	//
	// // 获取当前怪物对应的配置
	// FString TargetBaseName = UNeonBlueprintFunctionLibrary::GetBlueprintBaseName(Owner.Get()).ToUpper();
	// const FFireStartPosDatas* FireStartPosDatas = BuffCommonData -> BurnBuffFireStartPosDatas.Find(TargetBaseName);
	// if (!FireStartPosDatas || !FireStartPosDatas->FireParentMaterial.Get()) return;
	//
	// const int32 MaterialCount = ShowMesh->GetNumMaterials();
 //    
	// for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	// {
	// 	if (UMaterialInterface* MaterialInterface = ShowMesh->GetMaterial(MaterialIndex))
	// 	{
	// 		if (UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(MaterialInterface))
	// 		{
	// 			if (UNeonBlueprintFunctionLibrary::IsParentMaterialMatch(
	// 				DynamicMaterial, 
	// 				FireStartPosDatas->FireParentMaterial.Get()))
	// 			{
	// 				DynamicMaterial->SetScalarParameterValue(FireMaterialTriggerName, 0.0f);
	// 			}
	// 		}
	// 	}
	// }
}

void UNeonBurnBuff::AddChildBoneFiltered(USkeleton* Skeleton,FName BoneName)
{
	if (!Skeleton)
	{
		return;
	}

	int32 BoneIndex = Skeleton->GetReferenceSkeleton().FindBoneIndex(BoneName);
	AddChildBoneFilteredRecursive(Skeleton, BoneIndex);
}

void UNeonBurnBuff::AddChildBoneFilteredRecursive(USkeleton* Skeleton, int32 BoneIndex)
{
	if (BoneIndex == INDEX_NONE)
	{
		return;
	}

	// 先添加当前骨骼名称
	FName BoneName = Skeleton->GetReferenceSkeleton().GetBoneName(BoneIndex);
	NeedFilteredBones.Add(BoneName);

	// 获取直接子骨骼索引
	TArray<int32> ChildIndices;
	Skeleton->GetReferenceSkeleton().GetDirectChildBones(BoneIndex, ChildIndices);
	// 递归调用子骨骼
	for (int32 ChildIdx : ChildIndices)
	{
		AddChildBoneFilteredRecursive(Skeleton, ChildIdx);
	}
}
//处理有点临时，处理方式是把断肢骨骼传入，递归获取所有子骨骼加入niagara的filtered，因为目前是一个niagara然后逐骨骼特效，所以BurnEffectInfos只有一个effect。
//后续如果不是逐骨骼特效，是各种单独的特效，则这个接口不可使用。
void UNeonBurnBuff::HandleBodyPartDismember(const FName& BoneName, const FGameplayTag& BodyPartDismemberTag)
{
	if (!Owner.Get())
	{
		return;
	}
	ANeonCharacterBase* OwnerCharacter = Cast<ANeonCharacterBase>(Owner.Get());
	if (!OwnerCharacter)
	{
		return;
	}
	USkeletalMeshComponent* SMC = OwnerCharacter->GetComponentByClass<USkeletalMeshComponent>();
	if (!SMC)
	{
		return;
	}
	USkeletalMesh* SkeletalMesh = SMC->GetSkeletalMeshAsset();
	if (!SkeletalMesh)
	{
		return;
	}
	USkeleton* Skeleton = SkeletalMesh->GetSkeleton();
	if (!Skeleton)
	{
		return;
	}
	if (BurnEffectInfos.IsValidIndex(0))
	{
		if (!IsValid(BurnEffectInfos[0].Effect)) return;
		
		if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(BurnEffectInfos[0].Effect))
		{
			NeedFilteredBones.Add(BoneName);
			NeedFilteredBones.Append(UNeonHitCommon::GetAllChildBones(SkeletalMesh,BoneName));
			//AddChildBoneFiltered(Skeleton,BoneName);
			UNiagaraFunctionLibrary::SetSkeletalMeshDataInterfaceFilteredBones(
				Niagara, SkeletalMeshInterface, NeedFilteredBones);
			//UE_LOG(LogTemp,Log,TEXT("HandleBodyPartDismember %d,%s"),NeedFilteredBones.Num());

		}
	}
}

void UNeonBurnBuff::ClearBurnEffectComponents()
{
	for (const FBurnEffectInfo& EffectInfo : BurnEffectInfos)
	{
		if (IsValid(EffectInfo.Effect.Get()))
		{
			UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(EffectInfo.Effect.Get(),BurnEffectDelayReleaseTime);
		}
	}
	BurnEffectInfos.Empty();
	FireActiveBoneNames.Empty();
	
	if (Owner.IsValid())
	{
		if (USkeletalMeshComponent* ShowMesh = Owner->GetComponentByClass<USkeletalMeshComponent>())
		{
			if (IsValid(CachedBuffCommonData))
			{
				ClearEffectFireMaterial(ShowMesh);
			}
		}
	}

	CachedBuffCommonData = nullptr;
}

void UNeonBurnBuff::BeginDestroy()
{
	ClearBurnEffectComponents();
	Super::BeginDestroy();
}

UUNeonBurnBuffCommonData* UNeonBurnBuff::GetBurnBuffCommonData()
{
	if (!IsValid(CachedBuffCommonData.Get()))
	{
		if (!BurnBuffCommonData.IsNull())
		{
			CachedBuffCommonData = BurnBuffCommonData.LoadSynchronous();
		}
	}
	
	return CachedBuffCommonData;
}
