#pragma once
#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Camera/CameraModifier.h"
#include "Curves/CurveFloat.h"
#include "CameraPostProcessPlayerHPReduce.generated.h"

class ULyraHealthComponent;
UCLASS(Blueprintable, BlueprintType)
class UCameraPostProcessPlayerHPReduce : public UCustomCameraPostProcess
{
	GENERATED_BODY()

public:
	//初始化数据
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	// 开始镜头后处理
	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	// 结束镜头后处理
	virtual void EndCameraPostProcess() override;

	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	UFUNCTION()
	void OnPossessedPawnChangedEvent(APawn* OldPawn, APawn* NewPawn);
	UFUNCTION()
	void HandleHealthChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator);
	UFUNCTION()
	void HandleDeathStarted(AActor* OwningActor);
public:
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	//TObjectPtr<UMaterialInterface> PPMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TSubclassOf<UCameraModifier> CameraModifierLowHP;
	
	// 后处理淡入时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessFadeInTime;

	// 后处理淡出时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessFadeOutTime;

	// 触发的HP比率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float TriggerHPRatio;

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	//FName ProgressValue{ TEXT("ProgressValue") };
private:
	bool IsHas{ false };

	//UPROPERTY()
	//TObjectPtr<UMaterialInstanceDynamic> MID{ nullptr };

	UPROPERTY()
	float TotalTime{ 0.f };

	// 后处理时间
	UPROPERTY()
	float PostProcessTime{ -1.f };

	TObjectPtr<UCameraModifier> CameraModifierLowHPInstance;
	
	FName LowHealthHudName{"Hud_PlayerLowHealth"};
};
