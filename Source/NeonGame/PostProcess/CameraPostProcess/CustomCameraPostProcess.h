#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Engine/Scene.h"
#include "CustomCameraPostProcess.generated.h"

struct FTViewTarget;
struct FGameplayTag;
class ULyraCameraComponent;
class UMaterialInstance;
class UMaterial;
class UMaterialParameterCollection;
class ALyraPlayerController;
class ALyraCharacter;
class UCurveFloat;
class UPostProcessComponent;
class UNeonCameraPostProcessMgrComponent;


UCLASS(DefaultToInstanced, EditInlineNew, Abstract)
class UCustomCameraPostProcess : public UObject
{
	GENERATED_BODY()
public:
	//初始化数据
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	// 开始镜头后处理
	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs);

	// 结束镜头后处理
	virtual void EndCameraPostProcess();

	virtual void Tick(float DeltaTime) {}

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) {}

	virtual void SetParameterByVector(FName ParameterName, FVector ParameterValue);
	
protected:
	void RemoveCameraPostProcessMaterial(TObjectPtr<UObject> PPWM);

	bool AddCameraPostProcessBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight = 1.0f);

	TWeakObjectPtr<UNeonCameraPostProcessMgrComponent> OwnerComp;
	FGameplayTag Tag;
};
