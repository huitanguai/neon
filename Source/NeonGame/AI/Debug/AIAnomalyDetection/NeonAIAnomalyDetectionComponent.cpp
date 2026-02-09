// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAnomalyDetectionComponent.h"
#include "AIController.h"
#include "DrawDebugHelpers.h"
#include "NavigationSystem.h"
#include "NeonAIAnomalyDetectionUserWidget.h"
#include "TimerManager.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIBehaviorTreeBaseComponent.h"
#include "AI/Debug/NeonAIDebugSettings.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tools/NeonLogSetting.h"

bool UNeonAIAnomalyDetectionComponent::EnableAnomalyDetection = false;
bool UNeonAIAnomalyDetectionComponent::EnableAnomalyDetectionUI = false;

// Sets default values for this component's properties
UNeonAIAnomalyDetectionComponent::UNeonAIAnomalyDetectionComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	MaxTriggeredAbnormalTaskCount = 20;
	AbnormalMovementMaxDistance = 200.f;
	AbnormalTaskTimeout = 10.f;
	AbnormalDetectTimeFrequency = 2.f;
	CountInvalidBTTasks = 0;
	AccumulatedMovementDistance = 0.f;
	NavigationDetectionAddExtent = FVector(100.f, 100.f, 100.f);
	LastLocation = FVector::ZeroVector;
	SetIsReplicatedByDefault(true);
}

// Called when the game starts
void UNeonAIAnomalyDetectionComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	OwnerCharacter = GetOwner<ACharacter>();

	if (OwnerCharacter)
	{
		if (AAIController* AIController = Cast<AAIController>(OwnerCharacter->Controller))
		{
			BehaviorTreeComponent = AIController->FindComponentByClass<UNeonAIBehaviorTreeBaseComponent>();

			if (BehaviorTreeComponent)
			{
				BehaviorTreeComponent->OnExecuteBTTask.AddDynamic(this, &UNeonAIAnomalyDetectionComponent::OnExecuteBTTask);
				BehaviorTreeComponent->OnEndBTTask.AddDynamic(this, &UNeonAIAnomalyDetectionComponent::OnEndBTTask);
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		FTimerHandle TimerHandle;
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindUObject(this, &UNeonAIAnomalyDetectionComponent::OnCleanupDetectionData);
		
		/** 设置定时清理检测数据 */
		World->GetTimerManager().SetTimer(TimerHandle, TimerDelegate, AbnormalDetectTimeFrequency, true);
	}
}

void UNeonAIAnomalyDetectionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}

	if (BehaviorTreeComponent)
	{
		BehaviorTreeComponent->OnExecuteBTTask.RemoveAll(this);
		BehaviorTreeComponent->OnEndBTTask.RemoveAll(this);
	}

	if (AIAnomalyDetectionUserWidget)
	{
		AIAnomalyDetectionUserWidget->RemoveFromParent();
	}
}

// Called every frame
void UNeonAIAnomalyDetectionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!EnableAnomalyDetectionUI)
	{
		if (IsValid(AIAnomalyDetectionUserWidget))
		{
			AIAnomalyDetectionUserWidget->RemoveFromParent();
			AIAnomalyDetectionUserWidget = nullptr;
		}
	}
	
	if (!EnableAnomalyDetection && !EnableAnomalyDetectionUI)
	{
		/** 清空残余数据 */
		if (TaskDatas.Num() > 0)
		{
			TaskDatas.Empty();
		}
		
		return;
	}


	if (OwnerCharacter && OwnerCharacter->HasAuthority())
	{
		CheckExecutableBTTask();
		CheckNavigationAvailability(DeltaTime);
		CheckMoveToLocationChange();
	}
}

void UNeonAIAnomalyDetectionComponent::OnExecuteBTTask(UBTTaskNode* TaskNode)
{
	if (!EnableAnomalyDetection && !EnableAnomalyDetectionUI)
	{
		return;
	}
	
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	if (!IsValid(TaskNode))
	{
		return;
	}

	FNeonAIAnomalyDetectionTaskData& TaskData = TaskDatas.Add_GetRef(FNeonAIAnomalyDetectionTaskData());
	TaskData.TaskUniqueID = TaskNode->GetUniqueID();
	TaskData.TaskName = *TaskNode->GetName();
	TaskData.NodeName = *TaskNode->NodeName;
	TaskData.TaskExecuteTime = World->GetTimeSeconds();
	
	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &UNeonAIAnomalyDetectionComponent::OnBTTaskTimeout, TaskData);
	/** 设置超时检测事件 */
	World->GetTimerManager().SetTimer(TaskData.AnomalyEvent_TimerHandle, TimerDelegate, AbnormalTaskTimeout, false);
}

void UNeonAIAnomalyDetectionComponent::OnEndBTTask(UBTTaskNode* TaskNode, bool bFinished)
{
	if (!EnableAnomalyDetection && !EnableAnomalyDetectionUI)
	{
		return;
	}
	
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	if (!IsValid(TaskNode))
	{
		return;
	}

	int32 TaskIndex = TaskDatas.IndexOfByPredicate(FNeonAIAnomalyDetectionTaskData::Predicate(TaskNode->GetUniqueID()));
	if (TaskDatas.IsValidIndex(TaskIndex))
	{
		/** 清楚超时检测事件 */
		World->GetTimerManager().ClearTimer(TaskDatas[TaskIndex].AnomalyEvent_TimerHandle);
		TaskDatas.RemoveAt(TaskIndex);
	}
}

void UNeonAIAnomalyDetectionComponent::CheckExecutableBTTask()
{
	if (TriggeringAbnormalDatas.FindRef(ENeonAIAnomalyType::ExecutableBTTask))
	{
		return;
	}
	
	if (BehaviorTreeComponent == nullptr)
	{
		return;
	}

	if (BehaviorTreeComponent->GetCurrentTree() == nullptr)
	{
		return;
	}
	
	if (BehaviorTreeComponent->GetActiveNode() == nullptr)
	{
		CountInvalidBTTasks++;
		/** 无效BT任务，触发计数超过异常计数则触发异常事件 */
		if (CountInvalidBTTasks >= MaxTriggeredAbnormalTaskCount)
		{
			TriggeringAbnormalDatas.FindOrAdd(ENeonAIAnomalyType::ExecutableBTTask) = true;

			FString CurrentBehaviorTreeName;
			if (BehaviorTreeComponent->GetCurrentTree())
			{
				CurrentBehaviorTreeName = BehaviorTreeComponent->GetCurrentTree()->GetName();
			}

			FString MonsterName = *GetOwner()->GetActorNameOrLabel();
			FString Log = FString::Printf(
				TEXT("MonsterName: %s \n CurrentBehaviorTreeName: %s \n ErrorExecutionCount: %d"),
				*MonsterName,
				*CurrentBehaviorTreeName,
				CountInvalidBTTasks);

			FString ReportString = FString::Printf(
				TEXT("1、没有可执行的行为，因为%.1f秒中已经有%d次没有找到可执行节点了 \n2、当前行为树：%s "),
				AbnormalDetectTimeFrequency,
				CountInvalidBTTasks,
				*CurrentBehaviorTreeName);
			
			// NEON_UE_LOG(this, LogNeonAIDebug, Warning, TEXT("UNeonAIAnomalyDetectionComponent::CheckExecutableBTTask Exception triggered, No executable tasks. %s"), *Log);
			ReportAbnormalInformation(MonsterName, TEXT("没有可执行行为"), ReportString);
			MulticastShowAbnormal(ENeonAIAnomalyType::ExecutableBTTask, MonsterName, TEXT("没有可执行行为"), ReportString);
		}
	}
}

void UNeonAIAnomalyDetectionComponent::CheckNavigationAvailability(float DeltaTime)
{
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}
	
	if (OwnerCharacter == nullptr)
	{
		return;
	}
	
	if (OwnerCharacter->GetCapsuleComponent() == nullptr)
	{
		return;
	}
	
	float HalfHeight = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	float CapsuleRadius = OwnerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FVector OwnerActorLocation = OwnerCharacter->GetActorLocation();

	FVector Extent;
	Extent.X = CapsuleRadius + NavigationDetectionAddExtent.X;
	Extent.Y = CapsuleRadius + NavigationDetectionAddExtent.Y;
	Extent.Z = HalfHeight + NavigationDetectionAddExtent.Z;
	FVector ProjectPoint = FVector::ZeroVector;
	
	/** 没有找到可用导航体，触发异常 */
	if (!UNavigationSystemV1::K2_ProjectPointToNavigation(GetWorld(), OwnerActorLocation, ProjectPoint, nullptr, nullptr, Extent))
	{
		if (TriggeringAbnormalDatas.FindRef(ENeonAIAnomalyType::Navigation))
		{
			return;
		}
		
		TriggeringAbnormalDatas.FindOrAdd(ENeonAIAnomalyType::Navigation) = true;

		FVector TraceStart = OwnerActorLocation;
		FVector TraceEnd = OwnerActorLocation + FVector(1.f);
		TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
		ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

		TArray<AActor*> ActorsToIgnore;
		TArray<FHitResult> HitResults;
		ActorsToIgnore.Add(OwnerCharacter);
		
		UKismetSystemLibrary::BoxTraceMultiForObjects(
			World,
			TraceStart,
			TraceEnd,
			Extent,
			OwnerCharacter->GetActorRotation(),
			ObjectTypes,
			false,
			ActorsToIgnore,
			EDrawDebugTrace::None,
			HitResults,
			true,
			FLinearColor::Red,
			FLinearColor::Green,
			5.f);
		
		TSet<AActor*> UniqueActors;
		for (const FHitResult& HitResult : HitResults)
		{
			if (IsValid(HitResult.GetActor()))
			{
				UniqueActors.Add(HitResult.GetActor());
			}
		}

		FString TraceActorNameString;
		for (const AActor* UniqueActor : UniqueActors)
		{
			TraceActorNameString += (UniqueActor->GetActorNameOrLabel() + TEXT(" : "));
		}

		FString CurrentBehaviorTreeName;
		FString TaskName;
		FString TaskNodeName;
		if (BehaviorTreeComponent)
		{
			if (BehaviorTreeComponent->GetCurrentTree())
			{
				CurrentBehaviorTreeName = BehaviorTreeComponent->GetCurrentTree()->GetName();
			}

			if (BehaviorTreeComponent->GetActiveNode())
			{
				TaskName = BehaviorTreeComponent->GetActiveNode()->GetName();
				TaskNodeName = BehaviorTreeComponent->GetActiveNode()->NodeName;
			}
		}

		FString MonsterName = *OwnerCharacter->GetActorNameOrLabel();
		FString Log = FString::Printf(TEXT("MonsterName: %s \n CurrentBehaviorTreeName: %s CurrentTaskName: %s \n CurrentTaskNodeName: %s \n FindNearbyActors: %s \n MonsterLocation: %s"),
			*MonsterName,
			*CurrentBehaviorTreeName,
			*TaskName,
			*TaskNodeName,
			*TraceActorNameString,
			*OwnerCharacter->GetActorLocation().ToString());

		FString ReportString = FString::Printf(
			TEXT("1、没有找到可用的导航体当前怪物所在的位置为%s \n2、当前行为树：%s \n3、当前执行Task名字：%s \n4、当前执行Task节点名字：%s \n5、最近存在的角色：%s"),
			*GetOwner()->GetActorLocation().ToString(),
			*CurrentBehaviorTreeName,
			*TaskName,
			*TaskNodeName,
			*TraceActorNameString);
		
		// NEON_UE_LOG(this, LogNeonAIDebug, Warning, TEXT("UNeonAIAnomalyDetectionComponent::CheckNavigationAvailability Exception triggered, movement error. %s"), *Log);
		ReportAbnormalInformation(MonsterName, TEXT("无导航体"), ReportString);
		MulticastShowAbnormal(ENeonAIAnomalyType::Navigation, MonsterName, TEXT("无导航体"), ReportString);
	}
	else if (TriggeringAbnormalDatas.FindRef(ENeonAIAnomalyType::Navigation))
	{
		TriggeringAbnormalDatas.FindOrAdd(ENeonAIAnomalyType::Navigation) = false;
		MulticastRemoveAbnormalByType(ENeonAIAnomalyType::Navigation);
	}
}

void UNeonAIAnomalyDetectionComponent::CheckMoveToLocationChange()
{
	if (TriggeringAbnormalDatas.FindRef(ENeonAIAnomalyType::MoveTo))
	{
		return;
	}
	
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}
	
	if (OwnerCharacter == nullptr)
	{
		return;
	}
	
	if (BehaviorTreeComponent == nullptr)
	{
		return;
	}

	const UBTTask_MoveTo* Task_MoveTo = Cast<UBTTask_MoveTo>(BehaviorTreeComponent->GetActiveNode());

	if (Task_MoveTo == nullptr)
	{
		AccumulatedMovementDistance = 0.f;
		World->GetTimerManager().ClearTimer(MoveToCheck_TimerHandle);
		return;
	}
	
	if (!World->GetTimerManager().IsTimerActive(MoveToCheck_TimerHandle))
	{
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindUObject(this, &UNeonAIAnomalyDetectionComponent::CheckMoveToDistance);
		World->GetTimerManager().SetTimer(MoveToCheck_TimerHandle, TimerDelegate, AbnormalDetectTimeFrequency, false);
		return;
	}
	
	if (!LastLocation.IsZero())
	{
		float DeltaDistance = FVector::Distance(LastLocation, OwnerCharacter->GetActorLocation());
		AccumulatedMovementDistance += DeltaDistance;
	}
	
	LastLocation = OwnerCharacter->GetActorLocation();
}

void UNeonAIAnomalyDetectionComponent::CheckMoveToDistance()
{
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	if (GetOwner() == nullptr)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(MoveToCheck_TimerHandle);
	if (AccumulatedMovementDistance < AbnormalMovementMaxDistance)
	{

		FString CurrentBehaviorTreeName;
		FString MonsterName = *GetOwner()->GetActorNameOrLabel();
		FString TaskName;
		FString TaskNodeName;

		if (BehaviorTreeComponent)
		{
			if (BehaviorTreeComponent->GetCurrentTree())
			{
				CurrentBehaviorTreeName = BehaviorTreeComponent->GetCurrentTree()->GetName();
			}
			
			if (BehaviorTreeComponent->GetActiveNode())
			{
				TaskName = BehaviorTreeComponent->GetActiveNode()->GetName();
				TaskNodeName = BehaviorTreeComponent->GetActiveNode()->NodeName;
			}
		}
		
		FString Log = FString::Printf(
			TEXT("MonsterName: %s  \n CurrentBehaviorTreeName: %s \n TaskName: %s \n TaskNodeName: %s \n MoveDistance: %f"),
			*CurrentBehaviorTreeName,
			*GetOwner()->GetActorNameOrLabel(),
			*TaskName,
			*TaskNodeName,
			AccumulatedMovementDistance);
		
		FString ReportString = FString::Printf(
			TEXT("1、移动错误因为在MoveTo中节点中%.1f秒中移动距离不足%.2f厘米 \n2、当前行为树：%s \n3、MoveTo名字：%s \n4、MoveTo节点名字：%s"),
			AbnormalDetectTimeFrequency,
			AccumulatedMovementDistance,
			*CurrentBehaviorTreeName,
			*TaskName,
			*TaskNodeName);
		
		// NEON_UE_LOG(this, LogNeonAIDebug, Warning, TEXT("UNeonAIAnomalyDetectionComponent::CheckMoveToDistance Exception triggered, movement error. %s"), *Log);
		ReportAbnormalInformation(MonsterName, TEXT("移动错误（MoveTo）"), ReportString);
		MulticastShowAbnormal(ENeonAIAnomalyType::MoveTo, MonsterName, TEXT("移动错误（MoveTo）"), ReportString);
		TriggeringAbnormalDatas.FindOrAdd(ENeonAIAnomalyType::MoveTo) = true;
		AccumulatedMovementDistance = 0.f;
	}
}

void UNeonAIAnomalyDetectionComponent::OnBTTaskTimeout(FNeonAIAnomalyDetectionTaskData TaskData)
{
	if (!EnableAnomalyDetection && !EnableAnomalyDetectionUI)
	{
		return;
	}
	
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	if (GetOwner() == nullptr)
	{
		return;
	}
	
	int32 TaskIndex = TaskDatas.IndexOfByPredicate(FNeonAIAnomalyDetectionTaskData::Predicate(TaskData.TaskUniqueID));
	if (TaskDatas.IsValidIndex(TaskIndex))
	{
		World->GetTimerManager().ClearTimer(TaskDatas[TaskIndex].AnomalyEvent_TimerHandle);
		TaskDatas.RemoveAt(TaskIndex);
	}

	if (BehaviorTreeComponent == nullptr)
	{
		return;
	}
	
	FString CurrentBehaviorTreeName;
	if (BehaviorTreeComponent->GetCurrentTree())
	{
		CurrentBehaviorTreeName = BehaviorTreeComponent->GetCurrentTree()->GetName();
	}

	FString MonsterName = *GetOwner()->GetActorNameOrLabel();
	FString Log = FString::Printf(TEXT("MonsterName: %s \n CurrentBehaviorTreeName: %s \n TaskName: %s \n NodeName: %s."),
		*MonsterName,
		*CurrentBehaviorTreeName,
		*TaskData.TaskName.ToString(),
		*TaskData.NodeName.ToString());

	FString ReportString =  FString::Printf(
		TEXT("1、当前[%s]任务执行超时10秒 \n2、当前行为树：%s \n3、超时任务名字：%s \n4、超时任务节点名字：%s"),
				*TaskData.NodeName.ToString(),
				*CurrentBehaviorTreeName,
				*TaskData.TaskName.ToString(),
				*TaskData.NodeName.ToString());
	
	// NEON_UE_LOG(this, LogNeonAIDebug, Warning, TEXT("UNeonAIAnomalyDetectionComponent::OnBTTaskTimeout Exception triggered, task timed out. %s"), *Log);
	ReportAbnormalInformation(MonsterName, TEXT("触发任务超时"), ReportString);
	MulticastShowAbnormal(ENeonAIAnomalyType::BTTaskTimeout, MonsterName, TEXT("触发任务超时"), ReportString);
}


void UNeonAIAnomalyDetectionComponent::OnCleanupDetectionData()
{	
	CountInvalidBTTasks = 0;
}

void UNeonAIAnomalyDetectionComponent::ReportAbnormalInformation(FString MonsterName, FString AbnormalType, FString ReportString)
{
// #if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (!EnableAnomalyDetection)
	{
		return;
	}
	
	FString PythonPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("ThirdParty/Python/python.exe"));
	FString Temp = "Tools/DataReport/" + FString("Neon_AbnormalMonsterReport") + ".py";
	FString ScriptPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Temp);
	
	FString Args = FString::Printf(TEXT("\"%s\" \"%s\" \"%s\" \"%s\""),
		*ScriptPath,
		*MonsterName,
		*AbnormalType,
		*ReportString
		);

	void* ReadPipe = nullptr;
	void* WritePipe = nullptr;
	FPlatformProcess::CreatePipe(ReadPipe, WritePipe);
	
	FProcHandle ProcHandle = FPlatformProcess::CreateProc(
			*PythonPath,
			*Args,
			true,
			false, 
			false,
			nullptr,
			0,
			nullptr,
			WritePipe,
			ReadPipe);
	
	if (ProcHandle.IsValid())
	{
		// FString AllOutput;
		// while (FPlatformProcess::IsProcRunning(ProcHandle))
		// {
		// 	FPlatformProcess::Sleep(0.1f);
		// 	FString Output = FPlatformProcess::ReadPipe(ReadPipe);
		// 	if (!Output.IsEmpty())
		// 	{
		// 		AllOutput += Output;
		// 		NEON_UE_LOG(this, LogNeonAIDebug, Log, TEXT("Python输出: %s"), *Output);
		// 	}
		// }
		//
		// // 读取剩余输出
		// FString FinalOutput = FPlatformProcess::ReadPipe(ReadPipe);
		// if (!FinalOutput.IsEmpty())
		// {
		// 	AllOutput += FinalOutput;
		// 	NEON_UE_LOG(this, LogNeonAIDebug, Log, TEXT("Python最终输出: %s"), *FinalOutput);
		// }
		//
		FPlatformProcess::CloseProc(ProcHandle);
	}
// #endif
}

void UNeonAIAnomalyDetectionComponent::MulticastShowAbnormal_Implementation(ENeonAIAnomalyType Type, const FString& MonsterName, const FString& AbnormalTypeString, const FString& ReportString)
{
	if (!EnableAnomalyDetectionUI)
	{
		return;
	}

	if (!(GetNetMode() == NM_Standalone || GetNetMode() == NM_Client))
	{
		return;
	}
	
	if (AIAnomalyDetectionUserWidget == nullptr)
	{
		TSoftClassPtr<UUserWidget> AIAnomalyDetectionUserWidgetClass = UNeonAIDebugSettings::Get()->AIAnomalyDetectionUserWidgetClass;
		if (!AIAnomalyDetectionUserWidgetClass.IsNull())
		{
			if (UClass* WidgetClass = AIAnomalyDetectionUserWidgetClass.LoadSynchronous())
			{
				AIAnomalyDetectionUserWidget = Cast<UNeonAIAnomalyDetectionUserWidget>(UWidgetBlueprintLibrary::Create(this, WidgetClass, nullptr));

				if (AIAnomalyDetectionUserWidget)
				{
					AIAnomalyDetectionUserWidget->OwnerActor = GetOwner();
					AIAnomalyDetectionUserWidget->AddToViewport();
				}
			}
		}
	}

	if (AIAnomalyDetectionUserWidget)
	{
		AIAnomalyDetectionUserWidget->AddAnomalyInfo(Type, MonsterName, AbnormalTypeString, ReportString);
	}
}


void UNeonAIAnomalyDetectionComponent::MulticastRemoveAbnormalByType_Implementation(ENeonAIAnomalyType Type)
{
	if (!EnableAnomalyDetectionUI)
	{
		return;
	}
	
	if (!(GetNetMode() == NM_Standalone || GetNetMode() == NM_Client))
	{
		return;
	}

	if (AIAnomalyDetectionUserWidget)
	{
		AIAnomalyDetectionUserWidget->RemoveAnomalyInfoByType(Type);
	}
}


void UNeonAIAnomalyDetectionComponent::SetEnableAnomalyDetection(bool bEnable)
{
	EnableAnomalyDetection = bEnable;
}

void UNeonAIAnomalyDetectionComponent::SetEnableAnomalyDetectionUI(bool bEnable)
{
	EnableAnomalyDetectionUI = bEnable;
}

