// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Engine/Scene.h"
#include "MaterialTypes.h"
#include "Components/ControllerComponent.h"
#include "Containers/Array.h"
#include "Curves/CurveFloat.h"
#include "NeonCameraPostProcessMgrComponent.generated.h"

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
class UCustomCameraPostProcess;


#pragma region CameraPostProcessMgrComponent 摄像机后处理组件 
UCLASS(Blueprintable, Meta = (BlueprintSpawnableComponent))
class UNeonCameraPostProcessMgrComponent : public UControllerComponent
{
    GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static UNeonCameraPostProcessMgrComponent* FindNeonCameraPostProcessMgrComponent(AActor* Actor);

    UNeonCameraPostProcessMgrComponent(const FObjectInitializer& ObjectInitializer);
    virtual void InitializeComponent() override;

    virtual void OnRegister() override;
    virtual void OnUnregister() override;
	
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 开始镜头后处理
	UFUNCTION(BlueprintCallable)
	void StartCameraPostProcessByTag(FGameplayTag Tag);

	// 修改后处理特殊参数值 Vector类型
	UFUNCTION(BlueprintCallable)
	void StartCameraPostProcessByTagWithVector(FGameplayTag Tag, FName ParamName, FVector Vector);
	
	// 开始镜头后处理
	UFUNCTION(BlueprintCallable)
	void StartCameraPostProcessByTagWithArgs(FGameplayTag Tag, const TArray<FString>& StrArgs);

	// 结束镜头后处理
	UFUNCTION(BlueprintCallable)
	void EndCameraPostProcessByTag(FGameplayTag Tag);

    //减少镜头后处理数量
    void SubCameraPostProcessCount(FGameplayTag Tag, int32 Count);
	
	ALyraPlayerController* GetGetOwnerController();

    ALyraCharacter* GetGetOwnerCharacter();

public:
	// 镜头后处理配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = CameraPostProcessMgr)
	TMap<FGameplayTag, TObjectPtr<UCustomCameraPostProcess>> CameraPostProcessMap;

	// 重载曝光参数开关
	bool bExposureOverride = false;
	
	// 实时曝光值
	float ExposureValue = 1.f;

	// 重载曝光补偿曲线开关
	bool bExposureBiasCurveOverride = false;

	// 曝光补偿曲线
	TObjectPtr<UCurveFloat> AutoExposureBiasCurve;

private:
	// 活动的镜头后处理
	TMap<FGameplayTag, int32> ActivePostProcesors;
	friend UCustomCameraPostProcess;

	
    // 世界开始应用后处理设置时的回调，将组件的后处理覆盖到视图
    void HandleBeginPostProcessSettings(FVector ViewLocation, FSceneView* SceneView);
    FDelegateHandle OnBeginPPHandle;

    // 组件管理的运行时 Blendable 集合（由各自的功能添加/移除）
    TArray<FWeightedBlendable> RuntimeBlendable;

public:
    // 接口供各自功能使用：在组件闭环中添加/移除 Blendable
    bool AddRuntimeBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight = 1.0f);
    bool RemoveRuntimeBlendable(UObject* InBlendableObject);
};
#pragma endregion
