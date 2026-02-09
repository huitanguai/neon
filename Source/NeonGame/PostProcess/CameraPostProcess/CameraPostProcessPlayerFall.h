#pragma once

#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Curves/CurveFloat.h"
#include "CameraPostProcessPlayerFall.generated.h"

UCLASS()
class UCameraPostProcessPlayerFall : public UCustomCameraPostProcess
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
public:
	// 后处理时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessTime{ -1.f };;
private:
	bool IsHas{ false };

	UPROPERTY()
	float CumeTime{ 0.f };

	FName FallDamageHudName{ "Hud_PlayerFall" };
};
