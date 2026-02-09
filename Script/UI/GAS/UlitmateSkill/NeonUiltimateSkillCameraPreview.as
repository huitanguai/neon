UCLASS()
class UNeonUiltimateSkillCameraPreview : UNeonUltiSkilMonitorContentBase
{
    FGameplayMessageListenerHandle CameraBlendIn;
    FGameplayMessageListenerHandle CameraBlendOut;
    FGameplayMessageListenerHandle MonitorChange;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation TurnsOff;



   //相机BlendInTag
    UPROPERTY(BlueprintReadWrite, Category="Config|MissileMonitor")
    FGameplayTag CameraBlendInTag;

     //相机BlendOutTag
    UPROPERTY(BlueprintReadWrite, Category="Config|MissileMonitor")
    FGameplayTag CameraBlendOutTag;

    //相机BlendOutTag
    UPROPERTY(BlueprintReadWrite, Category="Config|MissileMonitor")
    FGameplayTag MonitorChangeTag;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ListenUtliCameraMessage();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        CameraBlendIn.Unregister();
        CameraBlendOut.Unregister();
        MonitorChange.Unregister();
    }

    // 监听相机Blend事件
    void ListenUtliCameraMessage()
    {
        CameraBlendIn = UGameplayMessageSubsystem::Get().RegisterListener( CameraBlendInTag,this,n"HandleCameraBlendInMessage",FUltimateTrainCameraBlendEventData());
        CameraBlendOut = UGameplayMessageSubsystem::Get().RegisterListener(CameraBlendOutTag,this, n"HandleCameraBlendOutMessage",FUltimateTrainCameraBlendEventData());
        MonitorChange = UGameplayMessageSubsystem::Get().RegisterListener(MonitorChangeTag, this, n"OnMonitorMessage",FNeonStatusMonitorChangeMessageData());
    };

    UFUNCTION()
    void OnMonitorMessage(FGameplayTag InTag, FNeonStatusMonitorChangeMessageData EventData)
    {
        if(!EventData.IsOpen)
        {   
            FWidgetAnimationDynamicEvent OnEndEvent;
            OnEndEvent.BindUFunction(this,n"OnTurnsOffEnd");
            BindToAnimationFinished(TurnsOff,OnEndEvent);
            BP_PlayCameraBlendOut(0.4);
        }
    };

    UFUNCTION()
    void OnTurnsOffEnd()
    {
        CallOwnerContentClose();
    }




    UFUNCTION()
    void HandleCameraBlendInMessage(FGameplayTag InTag, FUltimateTrainCameraBlendEventData EventData)
    {
        BP_PlayCameraBlendIn(EventData.BlendTime);
    }

    UFUNCTION()
    void HandleCameraBlendOutMessage(FGameplayTag InTag, FUltimateTrainCameraBlendEventData EventData)
    {
        BP_PlayCameraBlendOut(EventData.BlendTime);
    }

    UFUNCTION(BlueprintEvent)
    void BP_PlayCameraBlendIn(float BlendTIme)
    {
        
    }

    UFUNCTION(BlueprintEvent)
    void BP_PlayCameraBlendOut(float BlendTIme)
    {
        
    }
}