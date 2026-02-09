// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGlobalWeaponSubsystem.h"

#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Json.h"
#include "JsonObjectConverter.h"
#include "NeonGlobalWeaponDataAsset.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Niagara/Classes//NiagaraSystem.h"
#include "System/GameBIStatReportSubSystem.h"
#include "Tools/NeonLogSetting.h"

class UNeonWeaponGlobalGameSetting;

static FString NeonGlobalWeaponDataConfigPath = TEXT(
	"/Game/Gameplay/Weapons/DataTables/DA_WeaponGlobalData.DA_WeaponGlobalData");

void UNeonGlobalWeaponSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadWeaponBallisticData();
	LoadImpactDataTable();
	LoadGlobalWeaponDA();
	
	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UGameBIStatReportSubSystem* BISubsystem = GI->GetSubsystem<UGameBIStatReportSubSystem>())
		{

			BISubsystem->OnCollectGameEndBIData.AddDynamic(this, &UNeonGlobalWeaponSubsystem::WeaponBattleDetailReport);
		}
	}
}

void UNeonGlobalWeaponSubsystem::Deinitialize()
{
	Super::Deinitialize();
	
	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UGameBIStatReportSubSystem* BISubsystem = GI->GetSubsystem<UGameBIStatReportSubSystem>())
		{

			BISubsystem->OnCollectGameEndBIData.RemoveDynamic(this, &UNeonGlobalWeaponSubsystem::WeaponBattleDetailReport);
		}
	}
}

UNeonGlobalWeaponSubsystem* UNeonGlobalWeaponSubsystem::Get(const UObject* WorldContext)
{
	if (!IsValid(WorldContext))
	{
		return nullptr;
	}

	auto PlayWorld = WorldContext->GetWorld();
	if (!IsValid(PlayWorld))
	{
		return nullptr;
	}

	return PlayWorld->GetSubsystem<UNeonGlobalWeaponSubsystem>();
}

void UNeonGlobalWeaponSubsystem::LoadWeaponBallisticData()
{
	FString ConfigPath = FPaths::ProjectContentDir() + "Gameplay/Weapons/Config/ShootWeaponView_patterns.json";

	TSharedPtr<FJsonObject> JsonObject;
	if (!UNeonBlueprintFunctionLibrary::ReadJson(ConfigPath, JsonObject))
	{
		NEON_UE_LOG(this,LogNeonWeapon, Warning, TEXT("WeaponMgr LoadWeaponBallisticData Failed Path:[%s]"), *ConfigPath);
		return;
	}
	const TSharedPtr<FJsonObject>* OutPtr;
	if (!JsonObject->TryGetObjectField(TEXT("ShootWeaponViewPatterns"), OutPtr)) { return; }
	if (!OutPtr->IsValid())
	{
		NEON_UE_LOG(this,LogNeonWeapon, Warning, TEXT("WeaponMgr LoadWeaponBallisticData Json No WeaponViewkickPatterns!!!"));
		return;
	}

	WeaponBallisticMap.Empty();
	for (auto& WB : (*OutPtr)->Values)
	{
		FString name = WB.Key;
		const TSharedPtr<FJsonValue> info = WB.Value;
		const TSharedPtr<FJsonObject> ObjectValue = info->AsObject();
		if (!ObjectValue.IsValid()) { continue; }

		FWeaponTrajectoryConfig WBInfo;
		for (auto& BF : ObjectValue->Values)
		{
			FString key = BF.Key;
			if (key == "loop_offset")
			{
				BF.Value->TryGetNumber(WBInfo.LoopOffsetIndex);
			}
			else if (key == "start_max")
			{
				BF.Value->TryGetNumber(WBInfo.MaxInitialShots);
			}
			else
			{
				const TArray<TSharedPtr<FJsonValue>>* OutArray;
				if (BF.Value->TryGetArray(OutArray) && OutArray->Num() >= 4)
				{
					FQuat q(0.f, 0.f, 0.f, 0.f);
					q.X = (*OutArray)[0]->AsNumber();
					q.Y = (*OutArray)[1]->AsNumber();
					q.Z = (*OutArray)[2]->AsNumber();
					q.W = (*OutArray)[3]->AsNumber();
					WBInfo.ProjectilePatterns.Add(q);
				}
			}
		}
		WeaponBallisticMap.Add(FName(*name), WBInfo);
	}
}

void UNeonGlobalWeaponSubsystem::LoadImpactDataTable()
{
	UDataTable* SurfaceImpactTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr,
	                                                                   TEXT(
		                                                                   "/Game/GamePlay/Weapons/DataTables/DT_SurfaceImpacts")));
	if (!SurfaceImpactTable)
	{
		NEON_UE_LOG(this,LogNeonWeapon, Warning, TEXT("Failed to load Surface Impact DataTable!"));
		return;
	}

	// 将数据表内容缓存到TMap中
	TArray<FName> RowNames = SurfaceImpactTable->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		if (FSurfaceImpactEffect* Effect = SurfaceImpactTable->FindRow<FSurfaceImpactEffect>(RowName, TEXT("")))
		{
			ImpactEffectsMap.Add(Effect->SurfaceType, *Effect);
		}
	}
}

void UNeonGlobalWeaponSubsystem::LoadGlobalWeaponDA()
{
	const FSoftObjectPath ObjectPath(NeonGlobalWeaponDataConfigPath);
	const TSoftObjectPtr<UNeonGlobalWeaponDataAsset> SoftConfig(ObjectPath);

	NeonGloablWeaponData = SoftConfig.LoadSynchronous();
	if (!NeonGloablWeaponData)
	{
		NEON_UE_LOG(this,LogNeonWeapon, Warning, TEXT("UNeonGlobalWeaponSubsystem LoadGlobalWeaponDA Failed Path:[%s]"),
		       *NeonGlobalWeaponDataConfigPath);
	}
}

FWeaponTrajectoryConfig* UNeonGlobalWeaponSubsystem::GetWeaponBallisticInfo(FName nameKey)
{
	if (WeaponBallisticMap.Contains(nameKey))
	{
		return &WeaponBallisticMap[nameKey];
	}
	return nullptr;
}

FQuat* UNeonGlobalWeaponSubsystem::GetWeaponBallisticFQuat(FName nameKey, int32 index)
{
	FWeaponTrajectoryConfig* info = GetWeaponBallisticInfo(nameKey);
	if (info && index < info->ProjectilePatterns.Num())
	{
		return &info->ProjectilePatterns[index];
	}
	return nullptr;
}

const FSurfaceImpactEffect* UNeonGlobalWeaponSubsystem::GetImpactEffect(EPhysicalSurface SurfaceType) const
{
	return ImpactEffectsMap.Find(SurfaceType);
}

const FSurfaceImpactEffect* UNeonGlobalWeaponSubsystem::GetImpactEffectFromHit(const FHitResult& Hit) const
{
	if (Hit.PhysMaterial.IsValid())
	{
		EPhysicalSurface SurfaceType = UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get());
		return GetImpactEffect(SurfaceType);
	}

	//default
	return ImpactEffectsMap.Find(EPhysicalSurface::SurfaceType_Default);
}

void UNeonGlobalWeaponSubsystem::PlayImpactEffects(const FHitResult& Hit, EPhysicalSurface OverrideSurfaceType,UNeonShootWeaponDataAsset* ShootWeaponDataAsset, float Scale, bool bFirstPerson, bool bIsSplitBullet) const
{
	const FSurfaceImpactEffect* Effect = GetImpactEffectFromHit(Hit);
	if (OverrideSurfaceType != EPhysicalSurface::SurfaceType_Default)
	{
		Effect = GetImpactEffect(OverrideSurfaceType);
	}
	if (!Effect || !IsValid(Hit.GetActor()))
	{
		return;
	}

	UWorld* World = Hit.GetActor()->GetWorld();
	if (!World)
	{
		return;
	}
	PlayImpactEffects(Hit.GetActor(), Hit.GetComponent(), Hit.BoneName, Hit.Location,UKismetMathLibrary::MakeRotFromX(-Hit.Normal), Hit.Normal, FVector(Scale), *Effect, bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayImpactEffects(const FHitResult& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset,float Scale, bool bFirstPerson,bool bIsSplitBullet) const
{
	const FSurfaceImpactEffect* Effect = GetImpactEffectFromHit(Hit);
	if (!Effect || !IsValid(Hit.GetActor()))
	{
		return;
	}

	UWorld* World = Hit.GetActor()->GetWorld();
	if (!World)
	{
		return;
	}

	PlayImpactEffects(Hit.GetActor(), Hit.GetComponent(), Hit.BoneName, Hit.Location,
	                  UKismetMathLibrary::MakeRotFromX(-Hit.Normal), Hit.Normal, FVector(Scale), *Effect, bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayImpactEffects(const FShootWeaponBulletUploadInfo& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
	float Scale,bool bFirstPerson) const
{
	const FSurfaceImpactEffect* Effect = GetImpactEffect(Hit.HitInfoData.HitPhysicalSurface);
	if (!Effect || !Hit.HitInfoData.Actor.IsValid())
	{
		return;
	}

	PlayImpactEffects(Hit.HitInfoData.Actor.Get(), Hit.HitInfoData.Component.Get(), Hit.HitInfoData.BoneName,
	                  Hit.HitInfoData.Location, UKismetMathLibrary::MakeRotFromX(-Hit.HitInfoData.Normal),
	                  Hit.HitInfoData.Normal, FVector(Scale), *Effect, bFirstPerson,ShootWeaponDataAsset,Hit.bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayImpactEffects(AActor* HitActor, UPrimitiveComponent* Component, FName BoneName,
                                                   const FVector& Location,
                                                   const FRotator& Rotation,
                                                   const FVector& Normal,
                                                   const FVector& Scale, const FSurfaceImpactEffect& Effect,
                                                   bool bFirstPerson,UNeonShootWeaponDataAsset* ShootWeaponDataAsset,bool bIsSplitBullet) const
{
    if (!IsValid(HitActor) || !IsValid(Component)) // Added check for Component validity
    {
        return;
    }

    const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
    if (!GlobalSettings) return;

    // 生成弹孔贴花
    if (Effect.DecalMaterial)
    {
    	FDecalSpawnParameters DecalSpawnParameters;
    	DecalSpawnParameters.DecalMaterial = Effect.DecalMaterial;
    	DecalSpawnParameters.DecalSize = Effect.DecalSize * Scale;
    	DecalSpawnParameters.DecalFadeScreenSize = Effect.DecalFadeScreenSize;
    	DecalSpawnParameters.DecalFadeStartDelay = Effect.DecalFadeStartDelay;
    	TArray<UDecalComponent*> DecalComponents = UNeonBlueprintFunctionLibrary::SpawnTripleDecals(HitActor,
    		DecalSpawnParameters,Component, BoneName, Location,Normal);
        

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    	
        if (CvarShootWeaponImpacEffectDebugLog.GetValueOnGameThread() > 0)
        {
        	for (UDecalComponent* DecalComponent : DecalComponents)
        	{
        		if (!DecalComponent)
        		{
        			continue;
        		}
        		DrawDebugDirectionalArrow(HitActor->GetWorld(), DecalComponent->GetComponentLocation(),
										 DecalComponent->GetComponentLocation() - DecalComponent->GetComponentTransform()
										 .GetUnitAxis(EAxis::X) * 300,
										 2.0f, FColor::Red, false, 2.0f);
        	}
        }
#endif
    }

    // 播放击中特效
    if (Effect.ImpactEffects.Num() > 0)
    {
        const int32 RandomIndex = FMath::RandRange(0, Effect.ImpactEffects.Num() - 1);
        if (Effect.ImpactEffects.IsValidIndex(RandomIndex) && Effect.ImpactEffects[RandomIndex])
        {
            UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
                HitActor,
                Cast<UFXSystemAsset>(Effect.ImpactEffects[RandomIndex]),
                Location,
                UKismetMathLibrary::MakeRotFromZ(Normal),
                FVector(Scale)
            );
        }
    }

	PlayImpactSound(HitActor, Location,Effect, bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayDive2FloorEffects(AActor* HitActor, UPrimitiveComponent* Component, FName BoneName, const FVector& Location, const FRotator& Rotation, const FVector& Normal, const FVector& Scale, const FSurfaceImpactEffect& Effect, bool bFirstPerson) const
{
	if (Effect.Dive2FloorEffects.Num() > 0)
	{
		const int32 RandomIndex = FMath::RandRange(0, Effect.Dive2FloorEffects.Num() - 1);
		if (Effect.Dive2FloorEffects.IsValidIndex(RandomIndex) && Effect.Dive2FloorEffects[RandomIndex])
		{
			UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
				HitActor,
				Cast<UFXSystemAsset>(Effect.Dive2FloorEffects[RandomIndex]),
				Location,
				UKismetMathLibrary::MakeRotFromZ(Normal),
				FVector(Scale)
			);
		}
	}
}

void UNeonGlobalWeaponSubsystem::PlayJumpBulletSound(const FVector& Location)
{
    if (NeonGloablWeaponData && NeonGloablWeaponData->NeonBulletJumpSound)
    {
        UAkGameplayStatics::PostEventAtLocation(NeonGloablWeaponData->NeonBulletJumpSound, Location,
        
                                                        FRotator::ZeroRotator, this);
    }
}

void UNeonGlobalWeaponSubsystem::PlayJumpBulletSound(AActor* HitActor,const FVector& Location,
	const FSurfaceImpactEffect& Effect, bool bFirstPerson, UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
	bool bIsSplitBullet)
{
	PlayJumpBulletSound(Location);
	PlayImpactSound(HitActor,Location,Effect,bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayJumpBulletSound(const FHitResult& Hit,
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset, float Scale, bool bFirstPerson, bool bIsSplitBullet)
{
	const FSurfaceImpactEffect* Effect = GetImpactEffectFromHit(Hit);
	if (!Effect || !IsValid(Hit.GetActor()))
	{
		return;
	}

	UWorld* World = Hit.GetActor()->GetWorld();
	if (!World)
	{
		return;
	}
	
	PlayJumpBulletSound(Hit.GetActor(), Hit.Location,*Effect, bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayJumpBulletSound(const FShootWeaponBulletUploadInfo& Hit,
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset, float Scale, bool bFirstPerson)
{
	const FSurfaceImpactEffect* Effect = GetImpactEffect(Hit.HitInfoData.HitPhysicalSurface);
	if (!Effect || !Hit.HitInfoData.Actor.IsValid())
	{
		return;
	}

	PlayJumpBulletSound(Hit.HitInfoData.Actor.Get(),Hit.HitInfoData.Location, *Effect, bFirstPerson,ShootWeaponDataAsset,Hit.bIsSplitBullet);
}

void UNeonGlobalWeaponSubsystem::PlayImpactSound(AActor* HitActor, const FVector& Location,
                                                 const FSurfaceImpactEffect& Effect, bool bFirstPerson, UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
                                                 bool bIsSplitBullet) const
{
	// 播放击中音效
	if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset =
		UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(HitActor))
	{
		const bool bIsMonster = UNeonBlueprintFunctionLibrary::IsMonster(HitActor);
		UAkAudioEvent* HitEvent = bIsMonster?GlobalWeaponDataAsset->MonsterImpactAudioEvent : GlobalWeaponDataAsset->NormalImpactAudioEvent;
		if (HitEvent)
		{
			if (CvarShootWeaponSoundDebugLog.GetValueOnGameThread() > 0)
			{
				NEON_UE_LOG(this,LogNeonWeapon, Warning, TEXT("PlayImpactEffects SurfaceName:[%s]"), *Effect.TypeName);
			}
			UNeonBlueprintFunctionLibrary::PlayPhysicsSoundAtLocation(HitActor, Location,HitEvent,Effect.TypeName, bFirstPerson,ShootWeaponDataAsset,bIsSplitBullet);
		}
	}
}

void UNeonGlobalWeaponSubsystem::PlayJumpBulletHeroSound(AActor* Hero)
{
	if (Hero && NeonGloablWeaponData && NeonGloablWeaponData->NeonBulletJumpHeroSound)
	{
		UAkGameplayStatics::PostEvent(NeonGloablWeaponData->NeonBulletJumpHeroSound, Hero,0,FOnAkPostEventCallback(),true);
	}
}

void UNeonGlobalWeaponSubsystem::PlayBlockBulletSound(const FVector& Location)
{
    if (NeonGloablWeaponData && NeonGloablWeaponData->NeonBulletBlockSound)
    {
        UAkGameplayStatics::PostEventAtLocation(NeonGloablWeaponData->NeonBulletBlockSound, Location,
        
                                                        FRotator::ZeroRotator, this);
    }
}

UNeonGlobalWeaponDataAsset* UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData()
{
    return NeonGloablWeaponData.Get();
}

UNeonGlobalWeaponDataAsset* UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(UObject* WorldContext)
{
    if (UNeonGlobalWeaponSubsystem* Subsystem = UNeonGlobalWeaponSubsystem::Get(WorldContext))
    {
        return Subsystem->GetNeonGlobalWeaponData();
    }
    return nullptr;
}

FNeonWeaponDetailReport& UNeonGlobalWeaponSubsystem::GetNeonWeaponDetailReport(int32 InPlayerID,const FString& InWeaponID)
{
	// 1. 获取 Player 记录的引用
	FNeonPlayerAllWeaponDetailReport& PlayerAllReport = PlayerID2WeaponDetails.FindOrAdd(InPlayerID);
	// 2. 使用 Unreal 的 FindByPredicate 直接查找匹配项的指针
	FNeonWeaponDetailReport* FoundReport = PlayerAllReport.WeaponDetailReports.FindByPredicate([&](const FNeonWeaponDetailReport& Item) {
		return Item.WeaponId == InWeaponID;
	});

	if (FoundReport)
	{
		return *FoundReport;
	}
	// 3. 如果没找到，创建一个新的并返回
	FNeonWeaponDetailReport NewReport;
	NewReport.WeaponId = InWeaponID;
	int32 Index = PlayerAllReport.WeaponDetailReports.Add(NewReport);
	return PlayerAllReport.WeaponDetailReports[Index];
}

void UNeonGlobalWeaponSubsystem::WeaponBattleDetailReport(EBIDataType DataType, int64 PlayerUID, UBILogFlowObject* LogFlow)
{
	// 1. 基础校验
	if (DataType != EBIDataType::BattleDetail || !LogFlow)
	{
		return;
	}

	// 2. 查找玩家数据（如果不存在则直接返回，没必要 FindOrAdd）
	FNeonPlayerAllWeaponDetailReport* PlayerAllReport = PlayerID2WeaponDetails.Find(PlayerUID);
	if (!PlayerAllReport || PlayerAllReport->WeaponDetailReports.Num() == 0)
	{
		return; 
	}

	TSharedRef<FJsonObject> RootJsonObject = MakeShareable(new FJsonObject());

	for (FNeonWeaponDetailReport& Report : PlayerAllReport->WeaponDetailReports)
	{
		// 3. 计算命中率 (修复精度问题并防止除以零)
		if (Report.TotalShotsFired > 0)
		{
			Report.HitPercent = (float)Report.TotalShotsHit / (float)Report.TotalShotsFired;
		}
		else
		{
			Report.HitPercent = 0.0f;
		}

		// 4. 转换为 Json 对象
		TSharedPtr<FJsonObject> WeaponObject = FJsonObjectConverter::UStructToJsonObject(Report);
		if (WeaponObject.IsValid())
		{
			RootJsonObject->SetObjectField(Report.WeaponId, WeaponObject);
		}
	}

	// 5. 序列化
	FString OutputString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	FJsonSerializer::Serialize(RootJsonObject, Writer);

	// 6. 上报数据
	if (UBILogParamObject* LogParamObject = LogFlow->AddParams())
	{
		LogParamObject->SetKey(TEXT("weapon_detail"));
		LogParamObject->SetValue(OutputString); 
		LogParamObject->SetValueType(1);
		UE_LOG(LogTemp, Display, TEXT("weapon_detail Report for Player %lld: %s"), PlayerUID, *OutputString);
	}

	// 7. --- 核心修改：清空数据 ---
	// 方案 A：只清空武器数组，保留玩家在 Map 中的位置（推荐，如果该玩家还会继续产生数据）
	PlayerAllReport->WeaponDetailReports.Empty();

	// 方案 B：直接把该玩家从 Map 中彻底移除（如果这是本场比赛最后一次上报）
	// PlayerID2WeaponDetails.Remove(PlayerUID);
}
