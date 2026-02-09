#pragma once

#include "CoreMinimal.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Actor.h"
#include "NeonAIDeliverySubsystem.h"
#include "NeonAIDeliveryTypes.h"
#include "Tools/NeonLogSetting.h"
#include "NeonAIDeliverySpawnerBase.generated.h"

UCLASS(Abstract, Blueprintable)
class UNeonAIDeliverySpawnerBase : public UNeonAISpawnerBase
{
	GENERATED_BODY()

public:
	UNeonAIDeliverySpawnerBase(const FObjectInitializer& ObjectInitializer);

	virtual void Initialize(UNeonAISpawnerSubsystemBase* DeliverySubsystem) override;
	virtual void Reset() override;

	virtual bool GenerateLocation_Async_Implementation() override;
	virtual bool GenerateLocation_Sync_Implementation(const float DeltaTime) override;
	virtual void ProcessSpawning_Implementation(const float DeltaTime) override;

	template<typename TPayloadType, typename TDensityTransform>  
	void GenerateTransformInRange(const UNeonAIDeliverySubsystem* DeliverySubsystem,  
								  const FNeonAITransformGeneratorParam& Param, TArray<TDensityTransform>& OutTransforms);

public:
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<UNeonAIDeliverySubsystem> CachedDeliverySubsystem;

protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Generator", Instanced)  
	TObjectPtr<UNeonAIDeliveryTransformGenerator> TransformGenerator;
};

template <typename TPayloadType, typename TDensityTransform>
void UNeonAIDeliverySpawnerBase::GenerateTransformInRange(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	const FNeonAITransformGeneratorParam& Param, TArray<TDensityTransform>& OutTransforms)
{
	UWorld* World = DeliverySubsystem->GetWorld();  
	TransformGenerator->GenerateTransform(World, Param,   
	[this, DeliverySubsystem, &OutTransforms, &Param](const FInstancedStruct& Payload)  
	{
		check(Payload.GetScriptStruct() == TPayloadType::StaticStruct());  
		const TPayloadType& MyPayload = Payload.Get<TPayloadType>();
		const FVector PayloadLocation = MyPayload.GetLocation();

		//const float Density = DeliverySubsystem->GetDensityAt(PayloadLocation, DensityChannel);  
		//if (Density > 0.0f)  
		{
			//const float TotalDensity = OutTransforms.IsEmpty() ? 0.0f : OutTransforms.Last().TotalDensity;  
			auto& DensityTransform = OutTransforms.AddDefaulted_GetRef();  
			DensityTransform.SetTransform(MyPayload.GetTransform());
			DensityTransform.SetAIType(MyPayload.GetType());
			// DensityTransform.Density = Density;  
			// DensityTransform.TotalDensity = TotalDensity + Density;  
		}
	});
}

// TODO：逻辑补充完整后再删除抽象标识符
UCLASS(Abstract)
class UNeonAIDeliverySpawner_General : public UNeonAIDeliverySpawnerBase
{
	GENERATED_BODY()

public:
	UNeonAIDeliverySpawner_General(const FObjectInitializer& ObjectInitializer);
	FORCEINLINE int32 GetRandomSeed() const { return bUseCustomSeed ? RandomSeed : GFrameNumber; }  
	FORCEINLINE void SetGenerateLocationInterval(float InInterval) { GenerateLocationInterval = InInterval; }  
	FORCEINLINE void SetAITypesTag(const FGameplayTagContainer& InTag) { AITypesTag = InTag; }  
	FORCEINLINE void SetUseCurveGenerateActorCount(bool bEnable) { bUseCurveGenerateActorCount = bEnable; }
	FORCEINLINE void SetGenerateActorCount(int32 InCount) {	GenerateActorCount = InCount; }

	template<typename TReadyTransform>  
	void DrawDebugInfo(const UNeonAIDeliverySubsystem* DeliverySubsystem, TArray<TReadyTransform>& Transforms);

	template<typename TAITypeContainer, typename TDensityTransform>  
	void PrepareReadyTransform(const UNeonAIDeliverySubsystem* DeliverySubsystem, const TArray<TDensityTransform>& InTransforms,  
	   const TFunction<bool (const TDensityTransform&, const TAITypeContainer*, int32)>& AddTransformFunc);

protected:
	UFUNCTION(BlueprintCallable)
	int32 GetMaxGenerateActorCount(const UNeonAIDeliverySubsystem* DeliverySubsystem, float Scale) const;
	UFUNCTION(BlueprintCallable)
	int32 CalcGeneratedCount(const UNeonAIDeliverySubsystem* DeliverySubsystem, const FVector& Location, int32 MaxCount) const;

	virtual bool IsSupportTransformPayload(const UStruct* PayloadType) const PURE_VIRTUAL(, return false;)
	virtual bool GenerateLocationForViewer(const UNeonAIDeliverySubsystem* DeliverySubsystem, bool bNewViewer) PURE_VIRTUAL(UNeonAIDeliverySpawnerBase::GenerateLocationForViewer, return false;)
	virtual bool DoSpawningForViewer(const UNeonAIDeliverySubsystem* DeliverySubsystem, int32 ViewerIndex) PURE_VIRTUAL(UNeonAIDeliverySpawnerBase::DoSpawningForViewer, return false;)

	bool IsGenerationDensityMet(const UNeonAIDeliverySubsystem* DeliverySubsystem, const FVector& Location, float GenerationRadius) const;

	// template<typename TDensityTransform>  
	// void SampleDensityTransform(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	// 	const TArray<TDensityTransform>& InTransforms, int32 SampleCount,   
	// 	int32 ExceptViewerIdx, TArray<TDensityTransform>& OutTransforms);
	
protected:
	UPROPERTY(EditAnywhere, Category="Base")
	FGameplayTagContainer AITypesTag;
	
	UPROPERTY(EditAnywhere, Category="Base", Meta=(ClampMin="0", UIMin="0"))  
	float MinRadius = 1500.0f;
  
	UPROPERTY(EditAnywhere, Category="Base", Meta=(ClampMin="0", UIMin="0"))  
	float MaxRadius = 5000.0f;  
  
	UPROPERTY(EditAnywhere, Category="Base", Meta=(ClampMin="0", UIMin="0"))  
	float GenerateLocationInterval = 3.0f;  

	UPROPERTY(EditAnywhere, Category="Base", meta=(EditCondition="bUseCustomSeed", EditConditionHides))  
	int32 RandomSeed = 0;  
  
	UPROPERTY(EditAnywhere, Category="Base")  
	uint8 bUseCustomSeed : 1;
	
	UPROPERTY(EditAnywhere, Category="Generation", meta=(DisplayAfter="GenerateActorCount"))  
	uint8 bUseCurveGenerateActorCount : 1;  
	UPROPERTY(EditAnywhere, Category="Generation", meta=(DisplayAfter="ClippingDistanceInFrustum"))  
	uint8 bPriorityPointInFront : 1;

	UPROPERTY(EditAnywhere, Category="Generation", meta=(EditCondition="bUseCurveGenerateActorCount", EditConditionHides))  
	FRuntimeFloatCurve GenerateActorCurve;

	UPROPERTY(EditAnywhere, Category="Generation", meta=(EditCondition="!bUseCurveGenerateActorCount", EditConditionHides))  
	int32 GenerateActorCount = 20;  
	UPROPERTY(EditAnywhere, Category="Generation")  
	int32 GenerateAgentCountPerFrame = 1;
	UPROPERTY(EditAnywhere, Category="Generation")  
	float VisibleDistanceToFrustum = 300;
	UPROPERTY(EditAnywhere, Category="Generation")  
	float ClippingDistanceInFrustum = 8000;

	// 替换为从ViewerSubsystem中获取
	// TArray<FNeonAIDeliveryViewerInfo> Viewers;
	int32 LastViewerIndex = -1;

	struct FStageLock  
	{  
		FStageLock(std::atomic<int>* InStage)  
		   : Stage(InStage)  
		{
			if (*Stage == 0)  
			{
				*Stage = 1;  
				bValid = true;  
			}
		}  
		~FStageLock()  
		{
			if (bValid)  
			{
				*Stage = 0;  
			}
		}  
		FORCEINLINE bool IsValid() const { return bValid; }  
  
		std::atomic<int>* Stage;  
		bool bValid = false;  
	};
	std::atomic<int> SpawnerStage = 0; // 0 idle, 1 busy
};

// template <typename TDensityTransform>
// void UNeonAIDeliverySpawnerBase::SampleDensityTransform(const UNeonAIDeliverySubsystem* DeliverySubsystem,
// 	const TArray<TDensityTransform>& InTransforms, int32 SampleCount, int32 ExceptViewerIdx,
// 	TArray<TDensityTransform>& OutTransforms)
// {
// }

template <typename TReadyTransform>
void UNeonAIDeliverySpawner_General::DrawDebugInfo(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	TArray<TReadyTransform>& Transforms)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	const UWorld* World = DeliverySubsystem->GetWorld();
	for (const auto& Transform : Transforms)
	{
		const FVector Location = Transform.GetLocation();
		DrawDebugSphere(World, Location, 10.0f, 16, FColor::Green, false, 5.0f);
#if ENABLE_VISUAL_LOG
		UE_VLOG_LOCATION(World, LogNeonAI, Log, Location, 10.f, FColor::Green, TEXT("Delivery Location"));
#endif
	}
#endif

}

template <typename TAITypeContainer, typename TDensityTransform>
void UNeonAIDeliverySpawner_General::PrepareReadyTransform(const UNeonAIDeliverySubsystem* DeliverySubsystem,
	const TArray<TDensityTransform>& InTransforms,
	const TFunction<bool(const TDensityTransform&, const TAITypeContainer*, int32)>& AddTransformFunc)
{
}

// AI 投放 脚本 spawner
UCLASS(Abstract)
class UNeonAIDeliveryScriptSpawnerBase : public UNeonAIDeliverySpawnerBase
{
	GENERATED_BODY()

public:
	
};