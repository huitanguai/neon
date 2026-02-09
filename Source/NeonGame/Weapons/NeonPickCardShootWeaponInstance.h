#pragma once
#include "NeonShootWeaponInstance.h"
#include "NeonPickCardShootWeaponInstance.generated.h"



/**
 * 蓄力机制远程武器实例
 */
UCLASS()
class UNeonPickCardShootWeaponInstance : public UNeonShootWeaponInstance
{
	GENERATED_BODY()
public:

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool GetIsCanDamageMulti() override;

	virtual float GetDamage() override;

	virtual FNeonCommonDamageConfig GetCommonDamageConfig() override;

	UFUNCTION()
	void SetCurCardID(int32 newID);

	
protected:
	UPROPERTY(Replicated)
	int32 CurCardID = -1;
	
	// /** 缓存转换好的Data Asset指针，避免每次都Cast */
	// UPROPERTY(Transient) // Transient表示这个变量不需要被保存或复制，它只是一个运行时缓存
	// TObjectPtr<UNeonPickCardShootWeaponDataAsset> CachedShootWeaponData;
	
};
