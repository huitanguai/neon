// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCameraPostProcessMgrComponent.h"

#include "CustomCameraPostProcess.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Camera/LyraCameraComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NativeGameplayTags.h"
#include "GameFramework/GameStateBase.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "Components/PostProcessComponent.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "SceneView.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonCameraPostProcessMgrComponent)

#pragma region CameraPostProcessMgrComponent
UNeonCameraPostProcessMgrComponent* UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(AActor* Actor)
{
	AController* Controller = Cast<AController>(Actor);
	if (!IsValid(Controller))
	{
		APawn* Pawn = Cast<APawn>(Actor);
		Controller = IsValid(Pawn) ? Pawn->GetController() : nullptr;
	}
	return (IsValid(Controller) ? Controller->FindComponentByClass<UNeonCameraPostProcessMgrComponent>() : nullptr);
}
UNeonCameraPostProcessMgrComponent::UNeonCameraPostProcessMgrComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UNeonCameraPostProcessMgrComponent::InitializeComponent()
{
    Super::InitializeComponent();
}

void UNeonCameraPostProcessMgrComponent::OnRegister()
{
    Super::OnRegister();
    if (UWorld* World = GetWorld())
    {
        OnBeginPPHandle = World->OnBeginPostProcessSettings.AddUObject(this, &UNeonCameraPostProcessMgrComponent::HandleBeginPostProcessSettings);
    }
}

void UNeonCameraPostProcessMgrComponent::OnUnregister()
{
    if (UWorld* World = GetWorld())
    {
        if (OnBeginPPHandle.IsValid())
        {
            World->OnBeginPostProcessSettings.Remove(OnBeginPPHandle);
            OnBeginPPHandle = FDelegateHandle();
        }
    }
    Super::OnUnregister();
}

void UNeonCameraPostProcessMgrComponent::HandleBeginPostProcessSettings(FVector ViewLocation, FSceneView* SceneView)
{
    if (!SceneView)
    {
        return;
    }

    FPostProcessSettings PP;
    // 覆盖曝光参数
    PP.bOverride_AutoExposureBias = bExposureOverride;
    PP.bOverride_AutoExposureMinBrightness = bExposureOverride;
    PP.bOverride_AutoExposureMaxBrightness = bExposureOverride;
    PP.AutoExposureBias = ExposureValue;
    PP.AutoExposureMinBrightness = 1.f;
    PP.AutoExposureMaxBrightness = 1.f;

    // 曝光补偿曲线
    PP.bOverride_AutoExposureBiasCurve = (AutoExposureBiasCurve != nullptr) && bExposureBiasCurveOverride;
    if (AutoExposureBiasCurve)
    {
        PP.AutoExposureBiasCurve = AutoExposureBiasCurve;
    }

    // 将运行时 Blendables 一并注入到本帧视图
    for (const FWeightedBlendable& WB : RuntimeBlendable)
    {
        PP.WeightedBlendables.Array.Add(WB);
    }

    // 以权重1.0直接覆盖到视图的最终后处理设置
    SceneView->OverridePostProcessSettings(PP, 1.0f);
}

bool UNeonCameraPostProcessMgrComponent::AddRuntimeBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight)
{
    UObject* Obj = InBlendableObject.GetObject();
    if (!Obj)
    {
        return false;
    }

    // 若已存在则更新权重；否则追加
    for (FWeightedBlendable& WB : RuntimeBlendable)
    {
        if (WB.Object == Obj)
        {
            WB.Weight = InWeight;
            return true;
        }
    }
    RuntimeBlendable.Add(FWeightedBlendable(InWeight, Obj));
    return true;
}

bool UNeonCameraPostProcessMgrComponent::RemoveRuntimeBlendable(UObject* InBlendableObject)
{
    if (!InBlendableObject)
    {
        return false;
    }

    int32 Removed = 0;
    for (int32 i = RuntimeBlendable.Num() - 1; i >= 0; --i)
    {
        if (RuntimeBlendable[i].Object == InBlendableObject)
        {
            RuntimeBlendable.RemoveAt(i);
            ++Removed;
        }
    }
    return Removed > 0;
}

void UNeonCameraPostProcessMgrComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (ActivePostProcesors.IsEmpty())
	{
		return;
	}

	static bool bFlag = false;
	for (auto i : ActivePostProcesors)
	{
		if (i.Value > 0)
		{
			CameraPostProcessMap[i.Key]->Tick(DeltaTime);
			bFlag = true;
		}
	}
	if (!bFlag)
	{
		ActivePostProcesors.Empty();
	}
}

void UNeonCameraPostProcessMgrComponent::BeginPlay()
{
	Super::BeginPlay();

	for (auto i : CameraPostProcessMap)
	{
		i.Value->Init(nullptr, this, i.Key);
	}
}

void UNeonCameraPostProcessMgrComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (TPair< FGameplayTag, TObjectPtr<UCustomCameraPostProcess >> &i : CameraPostProcessMap)
	{
		i.Value->EndPlay(EndPlayReason);
	}
	Super::EndPlay(EndPlayReason);
}

void UNeonCameraPostProcessMgrComponent::StartCameraPostProcessByTag(FGameplayTag Tag)
{
	if (!CameraPostProcessMap.Contains(Tag)) return;
	//AActor* Oer = this->GetOwner();
	//ULyraCameraComponent* FCameraComp = Oer->FindComponentByClass<ULyraCameraComponent>();
	UCustomCameraPostProcess* t = CameraPostProcessMap[Tag];
	if (!ActivePostProcesors.Contains(Tag))
	{
		this->SetComponentTickEnabled(true);
		//t->init(FCameraComp, this, Tag);
	}
	ActivePostProcesors.Add(Tag, t->StartCameraPostProcess(TArray<FString>()));
}

void UNeonCameraPostProcessMgrComponent::StartCameraPostProcessByTagWithVector(FGameplayTag Tag, FName ParamName, FVector Vector)
{
	StartCameraPostProcessByTag(Tag);
	if (TObjectPtr<UCustomCameraPostProcess>* Ele = CameraPostProcessMap.Find(Tag))
	{
		(*Ele)->SetParameterByVector(ParamName, Vector);
	}
}

void UNeonCameraPostProcessMgrComponent::StartCameraPostProcessByTagWithArgs(FGameplayTag Tag, const TArray<FString>& StrArgs)
{
	if (!CameraPostProcessMap.Contains(Tag)) return;
	//AActor* Oer  = this->GetOwner();
	//ULyraCameraComponent* FCameraComp = Oer->FindComponentByClass<ULyraCameraComponent>();
	UCustomCameraPostProcess* t = CameraPostProcessMap[Tag];
	if (!ActivePostProcesors.Contains(Tag))
	{
		this->SetComponentTickEnabled(true);
		//t->init(FCameraComp, this, Tag);
	}

	ActivePostProcesors.Add(Tag, t->StartCameraPostProcess(StrArgs));
}

void UNeonCameraPostProcessMgrComponent::EndCameraPostProcessByTag(FGameplayTag Tag)
{
	if (!CameraPostProcessMap.Contains(Tag)) return;
	CameraPostProcessMap[Tag]->EndCameraPostProcess();
}

void UNeonCameraPostProcessMgrComponent::SubCameraPostProcessCount(FGameplayTag Tag, int32 Count)
{
	if (!ActivePostProcesors.Contains(Tag)) return;
	ActivePostProcesors[Tag] -= Count;
}

ALyraPlayerController* UNeonCameraPostProcessMgrComponent::GetGetOwnerController()
{
	return Cast<ALyraPlayerController>(GetOwner());
}

ALyraCharacter* UNeonCameraPostProcessMgrComponent::GetGetOwnerCharacter()
{
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(GetOwner());
	if (!IsValid(LyraPlayerController)) return nullptr;
	return Cast<ALyraCharacter>(LyraPlayerController->GetPawn());;
}
#pragma endregion
