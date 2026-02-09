#pragma once

#include "AIController.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Character/NeonAIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "NeonAIWeaponStateComponent.generated.h"

// USTRUCT(BlueprintType)
// struct FNeonAIShootTargetInfo
// {
// 	GENERATED_BODY()
//
// 	UPROPERTY(BlueprintReadWrite, EditAnywhere)
// 	TWeakObjectPtr<AActor> ShootTarget = nullptr;
//
// 	UPROPERTY(BlueprintReadWrite, EditAnywhere)
// 	FVector ShootTargetLocation = FAISystem::InvalidLocation;
//
// 	FORCEINLINE bool IsValid() const
// 	{
// 		return ShootTarget.IsValid() || ShootTargetLocation != FAISystem::InvalidLocation;
// 	}
// }; 


class ULyraEquipmentDefinition;

USTRUCT(BlueprintType)
struct FNeonAIShootApplyDamageInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<AActor> DamagedActor = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float Damage = 0.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float TimeDelay = 0.f;
};

UENUM(BlueprintType)
enum class ECalculateProjectileMode : uint8
{
	FixedLaunchAngle = 0     UMETA(DisplayName = "固定出射角，计算初速度"),   // 固定出射角，计算初速度
	FixedInitialSpeedHighAngle = 1    UMETA(DisplayName = "固定初速度，计算得到大发射角"),   // 固定初速度，计算发射角
	FixedInitialSpeedLowAngle = 2    UMETA(DisplayName = "固定初速度，计算得到小发射角"),   // 固定初速度，计算发射角
};



UCLASS(Const)
class UNeonAIEquipmentConfig : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void ApplyConfig(AActor* InActor) override;
	
	// 武器选择，原型使用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dev")
	FDataTableRowHandle WeaponHandleList_Dev;
	
	// 装备选择，原型使用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dev")
	FDataTableRowHandle ACEHandle_Dev;
};

UCLASS(BlueprintType)
class UNeonAIWeaponStateComponent : public UNeonWeaponStateComponent
{
	GENERATED_BODY()

public:

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	virtual void SendSimulateBulletArrayToClient_Implementation(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets) override;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool ShootOnce(const FNeonAIShootTargetInfo& ShootTarget);

	FNeonAIFireConfig& GetFireConfig()
	{
		return DefaultFireConfig;
	}
	UFUNCTION(BlueprintCallable)
	FNeonAIShootTargetInfo GetShootTargetInfo() const;


	

	void AddWaitToHandleBullets(FNeonShootWeaponUploadSimulateBullet& Bullet );
	
	void AddWaitToHandleSimulateBulletHits(FShootWeaponBulletUploadInfo& Bullet );
	
	void ApplyShootDamage( FWeaponHitInfoData& HitInfoData, const FHitResult& HitResult);

	//temp
	UFUNCTION(BlueprintCallable)
	void InteractReload();

	UPROPERTY(BlueprintReadWrite,Replicated)
	TObjectPtr<AActor> Target;
	
	UPROPERTY(BlueprintReadWrite,Replicated)
	FVector TargetPosition;

	
	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	TArray<FName> TargetBoneNames;
	
	//每次装填子弹的数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Replicated)
	float PreAddSpareAmmo;

	UFUNCTION(BlueprintCallable)
	ECalculateProjectileMode GetProjectileMode()
	{
		return CalculateProjectileMode;
	}

	UFUNCTION(BlueprintCallable)
	FVector GetShootLocationOffset(FRotator CurRotator = FRotator::ZeroRotator);

	
	
	UPROPERTY(ReplicatedUsing= OnRep_CacheAddSpareAmmo)
	float CacheAddSpareAmmo;

	UFUNCTION()
	void OnRep_CacheAddSpareAmmo();

	UFUNCTION()
	void SetFireConfig(const FNeonAIFireConfig& InAIFireConfig)
	{
		DefaultFireConfig = InAIFireConfig;
	}

	UFUNCTION()
	void SetProjectileMode(const ECalculateProjectileMode ProjectileMode)
	{
		CalculateProjectileMode = ProjectileMode;
	}

	UFUNCTION(BlueprintCallable)
	void SetOffsetValue(const FVector& InRotateBaseOffset,const FVector& InRotateResultOffset )
	{
		RotateBaseOffset = InRotateBaseOffset;
		RotateResultOffset = InRotateResultOffset;
	}

	UFUNCTION()
	void SetShootRotator(const FRotator& CurRotator)
	{
		ShooterRotator = CurRotator;
	}

	UFUNCTION()
	FRotator GetShootRotator() const
	{
		return ShooterRotator;
	}
	UFUNCTION()
	void AddEquipmentItemID(const TArray<TSubclassOf<ULyraInventoryItemDefinition>>& NewEquipmentID)
	{
		EquipmentItemIDs.Reset();
		EquipmentItemIDs.Append(NewEquipmentID);
	}

protected:
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;


	//已弃用
	virtual bool ShootOnceInner(const FNeonAIShootTargetInfo& ShootTargetInfo);

	FNeonAIFireContext MakeFireContext(const FNeonAIShootTargetInfo& ShootTargetInfo);
	//用ID是因为需要得到InventoryItemInstance，子弹系统是基于这个的。
	UFUNCTION(BlueprintCallable)
	void CreateWeaponInstance(TSubclassOf<ULyraInventoryItemDefinition> ItemDefinition);

	UFUNCTION(NetMulticast, Reliable)
	void ServerAddComponent(TSubclassOf<UActorComponent> NewComponent);

	virtual void TickHandleWaitToHandleBullets(float DeltaTime);

	virtual AActor* GetDamageInstigator() override;
	
protected:
	//关于计算是否能射中、偏移多少
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Neon | AIWeapon")
	FNeonAIFireConfig DefaultFireConfig;
	
	//放在这主要是因为有个模式与计算抛体速度有关，可以复用
	//仅配置武器为射出抛体时有效
	UPROPERTY(EditAnywhere, BlueprintReadWrite,Category = "Neon | AIWeapon")
	ECalculateProjectileMode CalculateProjectileMode;

	UPROPERTY()
	FVector RotateBaseOffset = FVector::Zero();

	UPROPERTY()
	FVector RotateResultOffset = FVector::Zero();
	UPROPERTY()
	FRotator ShooterRotator = FRotator::ZeroRotator;

	UPROPERTY()
	FVector WeaponFireOffset = FVector::Zero();

	//在不从枪口出，使用Offset射击时是否要加上枪械长度的偏移
	UPROPERTY(EditAnywhere)
	bool bFireOnlyAddWeaponVector = false;
	
	
	//目前只能装一把武器
	UPROPERTY(EditAnywhere,BlueprintReadOnly)
	TArray<TSubclassOf<ULyraInventoryItemDefinition>> EquipmentItemIDs;

	
	
	uint32 ShootID = 0;

private:
	UPROPERTY(Transient)
	TArray<FNeonShootWeaponUploadSimulateBullet> WaitToHandleBullets;

	UPROPERTY(Transient)
	TArray<FShootWeaponBulletUploadInfo> WaitToHandleSimulateBulletHits;
	
	UPROPERTY(Transient)
	TArray<FNeonAIShootApplyDamageInfo> WaitToApplyDamageInfos;
};
