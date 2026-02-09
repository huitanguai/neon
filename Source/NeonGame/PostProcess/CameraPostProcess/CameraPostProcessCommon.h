#pragma once
#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "CameraPostProcessCommon.generated.h"

UCLASS(DisplayName = "CameraPostProcessCommon")
class  UCameraPostProcessCommon : public UCustomCameraPostProcess
{
	GENERATED_BODY()

public:
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);
	// 开始镜头后处理
	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	// 结束镜头后处理
	virtual void EndCameraPostProcess() override;

	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleDeathStarted(AActor* OwningActor);

	UFUNCTION()
	void OnPossessedPawnChangedEvent(APawn* OldPawn, APawn* NewPawn);
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UMaterialInterface> PPMaterial;
	//FWeightedBlendable PPWeightMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UMaterialParameterCollection> MaterialParameter;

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
	bool bStopImmediate = false;

	float TotalTime{0.f};

	bool IsHas{ false };
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FName ProgramValue{ TEXT("ProgramValue") };

private:

	bool AddPostProcess();

	void SetProgramValue(float value);

	void RemovePostProcess();

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID{ nullptr };
};