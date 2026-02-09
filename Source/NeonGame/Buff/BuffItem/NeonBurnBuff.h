// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonBuffBase.h"
#include "Animation/Skeleton.h"
#include "Buff/BuffData/UNeonBurnBuffCommonData.h"
#include "Particles/ParticleSystem.h"
#include "NeonBurnBuff.generated.h"

class UMaterial;
class UNiagaraComponent;


USTRUCT()
struct FBurnEffectInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UFXSystemComponent> Effect;

	UPROPERTY()
	FName BoneName;

	bool operator==(const FBurnEffectInfo& Other) const
	{
		return Effect == Other.Effect && BoneName == Other.BoneName;
	}
};


// 起火方式
UENUM(BlueprintType)
enum class EFierStartType : uint8
{
	HitBone			UMETA(DisplayName="击中骨头"),
	FirePosition	UMETA(DisplayName="起火点")
};

/**
 * 灼烧BUFF
 */
UCLASS(Blueprintable, BlueprintType, ClassGroup = (NeonBuff))
class  UNeonBurnBuff : public UNeonBuffBase
{
	GENERATED_BODY()

public:
	UNeonBurnBuff();
	virtual void ProcessBuffTick(float DeltaTime) override;
	virtual void OnBuffApplied(FBuffContext* Context) override;
	virtual void OnBuffRemoved(FBuffContext* Context) override;

private:
	void AddBurnEffect(TObjectPtr<UFXSystemComponent> BurnFX, const FName& BoneName);
	
	protected:
	//起火方式选择
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	TSoftObjectPtr<UUNeonBurnBuffCommonData> BurnBuffCommonData;
	
	//起火方式选择
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	EFierStartType FireStartType = EFierStartType::HitBone;
	
	//起火特效，等级 - 特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitBone")
	TMap<int32,TObjectPtr<UFXSystemAsset>> BurnEffectMaps;

	//起火特效最大数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	int32 BurnEffectMaxCount = 10;

	//起火特效延迟回收的时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX")
	float BurnEffectDelayReleaseTime = 3.0f;

	//起火特效是否使用骨骼位置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitBone")
	bool bIsFireSnap = true;
	

	UPROPERTY()
	TArray<FBurnEffectInfo> BurnEffectInfos;

	// 记录已经生成火焰的骨骼
	UPROPERTY()
	TSet<FName> FireActiveBoneNames;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitPos")
	bool bEnableFireMaterial = true;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffectScaleFXNiagaraSocketName = TEXT("Scale");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffectSpawnCountFXNiagaraSocketName = TEXT("SpawnCount");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffectUseSkeletalMeshFXNiagaraSocketName = TEXT("UseSkeletalMesh");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireMaterialTriggerName = TEXT("FireDecal");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffecColorName = TEXT("HueColor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffectColorSaturationName = TEXT("Saturation");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FX|HitPos")
	FName FireEffectColorValueName = TEXT("ValueColor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitPos")
	FString SkeletalMeshInterface = "Skeletal Mesh";

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitPos")
	TArray<FString> IgnoreBones;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FX|Color")
	float BurnEffectHueColor = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FX|Color")
	float BurnEffectSaturationColor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FX|Color")
	float BurnEffectValueColor = 1.0f;

	UFUNCTION(BlueprintNativeEvent)
	void StartFireByHitBone(FName BoneName,FVector& Location,FVector& Normal);

	UFUNCTION(BlueprintNativeEvent)
	void EffectFireMaterial(USkeletalMeshComponent* ShowMesh);

	UFUNCTION(BlueprintNativeEvent)
	void ClearEffectFireMaterial(USkeletalMeshComponent* ShowMesh);

	UFUNCTION(BlueprintNativeEvent)
	void StartFireByFirePos();

	//断肢后移除特效相关
	TArray<FName> NeedFilteredBones;

	UFUNCTION()
	void AddChildBoneFiltered(USkeleton* Skeleton,FName BoneName);

	UFUNCTION()
    void AddChildBoneFilteredRecursive(USkeleton* Skeleton, int32 BoneIndex);
	// 处理断肢事件
	UFUNCTION()
	void HandleBodyPartDismember(const FName& BoneName, const FGameplayTag& BodyPartDismemberTag);

	void ClearBurnEffectComponents();
	
	virtual void BeginDestroy() override;

	UPROPERTY()
	TObjectPtr<UUNeonBurnBuffCommonData> CachedBuffCommonData = nullptr;
	UUNeonBurnBuffCommonData* GetBurnBuffCommonData();
};
