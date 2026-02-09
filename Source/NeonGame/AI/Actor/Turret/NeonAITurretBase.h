#pragma once
#include "NeonTurretDataAsset.h"
#include "AI/Character/NeonAICharacter.h"
#include "NeonAITurretBase.generated.h"

class UNeonAIPerceptionStimuliSourceComponent;
struct FNeonAIShootTargetInfo;
class ULyraEquipmentManagerComponent;
class ULyraEquipmentInstance;
class UNeonShootWeaponInstance;
class UNeonAIWeaponStateComponent;
class UNeonEquipmentBaseBarComponent;

UCLASS()
class ANeonAITurretBase : public ANeonAICharacter
{
	GENERATED_BODY()

public:
	ANeonAITurretBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void Tick(float DeltaTime) override;

	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	virtual bool CanWeaponReceiveHitNotify() override;

	UFUNCTION()
	void OnStockpileMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void OnReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	virtual void OnDeathStarted(AActor* OwningActor, float TimeLeft = 0.1) override;
	
	//virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	UFUNCTION()
	void ServerTick(float DeltaTime);

	UFUNCTION(BlueprintCallable)
	void TurretFire();

	UFUNCTION(BlueprintCallable)
	void ExplodeRound();

	UFUNCTION(Reliable,NetMulticast)
	void OnFire();

	UFUNCTION(Reliable,NetMulticast)
	void StartStockpile();

	UFUNCTION(reliable,NetMulticast)
	void OnReload();

	UFUNCTION()
	void PlayCameraShake();

	UFUNCTION()
	void SetWeaponFireOffset();
	
	
	UFUNCTION()
	void SimulateTick(float DeltaTime);

	UFUNCTION()
	void TryHideGun();

	UFUNCTION()
	void ChangeDestroyMesh(bool bIsDestroy);
	
	UFUNCTION(BlueprintCallable)
	void SwitchTarget();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UNeonTurretDataAsset* GetTurretDataAsset() const;

	UFUNCTION(BlueprintCallable)
	int32 GetTurretID() const
	{
		return TurretID;
	}

	UFUNCTION(BlueprintCallable)
	FName GetTurretName() const
	{
		return TurretName;
	}

	UFUNCTION(BlueprintCallable)
	bool IsCanFire() const
	{
		return bCanFire;
	}

	UFUNCTION(BlueprintCallable)
	void SetCanFire(bool InCanFire)
	{
		bCanFire = InCanFire;
	}

	UFUNCTION(BlueprintCallable)
	bool IsTurretActive() const
	{
		return bIsActive;
	}
	
	UFUNCTION(BlueprintCallable)
	FRotator GetCurRotator() const
	{
		return CurRotator;
	}
	
	UFUNCTION(BlueprintCallable)
	float GetMaxShootDistance()
	{
		if (!IsValid(TurretDataAsset))
		{
			return -1.0f;
		}
		return TurretDataAsset->MaxShootDistance;
	}
	
	UFUNCTION(BlueprintCallable)
	void SetTurretActive(bool InIsActive);

	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
	
	UFUNCTION()
	void ApplyDataAsset(UNeonTurretDataAsset* NewTurretDataAsset);
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<UNeonEquipmentBaseBarComponent> EquipmentBaseBarComponent;

	//配置属性 start
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret")
	int32 TurretID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turret")
	FName TurretName = FName("Turret");


	UPROPERTY(editAnywhere, BlueprintReadWrite, Category = "Turret")
	TObjectPtr<UNeonTurretDataAsset> TurretDataAsset;
	
	bool bCanSwitchTarget = true;
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	FRotator CurRotator;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	bool bCanFire = true;

	bool bIsInStockpile = false;

	bool bIsDelayingFire = false;

	float FireInterval = 1.f;
	

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Replicated)
	bool bIsActive = true;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead = false;

	UFUNCTION()
	void OnRep_IsDead();

	EShootWeaponType WeaponType = EShootWeaponType::Rifle;

	bool bIsHideGun = false;

	bool bIsReloading = false;
	
	double LastBlockedLogTime = 0.0;

	UPROPERTY()
	FTimerHandle TargetSwitchTimerHandle;

	UPROPERTY()
	FTimerHandle StockpileTimerHandle;

	UPROPERTY()
	FTimerHandle ReloadTimerHandle;
	
	UPROPERTY()
	FTimerHandle FireIntervalTimerHandle;
	
	UPROPERTY()
	FTimerHandle FireDelayTimerHandle;


	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintPure)
	FRotator MakeTargetRotator();

	//返回值为是否在最大可射击角度内
	UFUNCTION(BlueprintCallable)
	bool CurRotatorToTarget(FRotator TargetRotator,float DeltaTime);


	UFUNCTION(BlueprintCallable)
	float CalculateProjectileTargetAngle();

	UFUNCTION(BlueprintCallable)
	bool CheckNotCollisionToTarget();

	//后续可以做成工具，一键更新
	UFUNCTION()
	void ClampProjectilePitchAngleRange();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonAIPerceptionStimuliSourceComponent> PerceptionStimuliSourceComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Turret", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> DestroyedMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Weapon", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonAIWeaponStateComponent> WeaponStateComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Weapon", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULyraEquipmentManagerComponent> EquipmentManagerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Weapon", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNeonProjectileComponent> NeonProjectileComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Neon|Weapon", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULyraEquipmentInstance> EquipmentInstance;
	
};
