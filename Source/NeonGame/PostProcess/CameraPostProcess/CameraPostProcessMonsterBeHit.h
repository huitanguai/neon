#pragma once
#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Curves/CurveFloat.h"
#include "MaterialTypes.h"
#include "CameraPostProcessMonsterBeHit.generated.h"

UCLASS(DisplayName = "CameraPostProcessMonsterBeHit")
class UCameraPostProcessMonsterBeHit : public UCustomCameraPostProcess
{
	GENERATED_BODY()

public:
	// 初始化数据
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	// 开始镜头后处理
	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	// 结束镜头后处理
	virtual void EndCameraPostProcess() override;

	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UMaterialInterface> PPMaterial;

	//UPROPERTY(EditAnywhere, BlueprintReadOnly)
	//TObjectPtr<UMaterialParameterCollection> MaterialParameter;

	// 最大存在镜头后处理数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	int32 StackMax{1};

	// 后处理淡入时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessFadeInTime;

	// 后处理淡出时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessFadeOutTime;

	// 后处理时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessTime;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FName ProgramValue{ TEXT("ProgramValue") };

	static struct FMaterialParameterInfo MyParameterInfo;
private:

	void RemoveCameraPP(int32 index);

	int32 CurStack{0};

	UPROPERTY()
	FName ProgramRandomSeed{ TEXT("ProgramRandomSeed") };

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;
	//TArray<FWeightedBlendable> WMBs;

	UPROPERTY()
	TArray<float> TotalTimes;

	UPROPERTY()
	TArray<float> RandList;
};