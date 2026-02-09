// struct FTaskUpdateParam
// {
//     UPROPERTY()
//     int32 TaskID;
// }

// class ATaskInteractionActor : AInteractDeviceBase
// {
//     UPROPERTY()
//     UTaskData TaskData;

//     UFUNCTION(BlueprintOverride)
//     void BeginPlay()
//     {
//         Super::BeginPlay();
        
//         UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
//         if(IsValid(GameplayMessageSubsystem))
//             GameplayMessageSubsystem.RegisterListener(GameplayTags::Event_Task_InfoUpdate, this, n"TaskUpdate", FTaskUpdateParam());
//     }

//     UFUNCTION()
//     void SetData(UTaskData InTaskData, bool InInterFlag)
//     {
//         TaskData = InTaskData;
//         UInteractDeviceComponent InteractDeviceComp = Cast<UInteractDeviceComponent>(GetInteractionComponent(GetLocalPlayerCharacter()));
//         if(IsValid(InteractDeviceComp))
//             InteractDeviceComp.SetbTaskActive_Server(InInterFlag);
//         //ShowInteractUI();
//         UUserWidget UI = DeviceWidget.GetWidget();
//         // if(IsValid(UI))
//         //     UI.SetData
//     }

//     UFUNCTION(BlueprintOverride)
//     void ShowInteractUI()
//     {
//         Super::ShowInteractUI();
//     }

//     UFUNCTION(BlueprintOverride)
//     void HideInteractUI()
//     {
//         Super::HideInteractUI();
//     }

//     void HideAllUI() override
//     {
//         Super::HideAllUI();
        
//     }

//     void ShowAllUI() override
//     {
//         Super::ShowAllUI();
        
//     }

//     UFUNCTION()
//     void TaskUpdate(FGameplayTag InTag, FTaskUpdateParam InParam)
//     {
//         if(IsValid(TaskData))
//         {
//             if(TaskData.TaskId == InParam.TaskID)
//             {
//                 Log("TaskInteractionActor:TaskUpdate taskId = " + InParam.TaskID);
//                 UTaskNodeBase Node = TaskData.GetCurNode();
//                 if(IsValid(Node))
//                 {
//                     int32 CurNum = Node.GetCurRate();
//                     int32 TotalNum = Node.GetTotal();
//                     Log("TaskInteractionActor:TaskUpdate curNum = " + CurNum + ", totalNum = " + TotalNum);
//                     UInteractDeviceComponent InteractDeviceComp = Cast<UInteractDeviceComponent>(GetInteractionComponent(GetLocalPlayerCharacter()));
//                     if(CurNum == TotalNum && IsValid(InteractDeviceComp))
//                         InteractDeviceComp.SetbCompleted_Server(true);
//                 }
//             }
//         }
//     }
// }