class UDataObject_StringAudioOutput : UDataObject_String
{
    protected TArray<FAudioOutputDeviceInfo> OutputDevices;
	protected FString CurrentDeviceId;
	protected FString SystemDefaultDeviceId;
	protected int32 LastKnownGoodIndex = 0;
	protected bool bRequestDefault = false;

	protected FOnAudioOutputDevicesObtained DevicesObtainedCallback;
	protected FOnCompletedDeviceSwap DevicesSwappedCallback;

    UFUNCTION(BlueprintOverride)
    void OnDataObjectInitialized()
    {
        Super::OnDataObjectInitialized();

        DevicesObtainedCallback.BindUFunction(this, n"OnAudioOutputDevicesObtained");
        DevicesSwappedCallback.BindUFunction(this, n"OnCompletedDeviceSwap");

        UAudioDeviceNotificationSubsystem AudioDeviceNotifSubsystem = UAudioDeviceNotificationSubsystem::Get();
        if(AudioDeviceNotifSubsystem != nullptr)
        {
            AudioDeviceNotifSubsystem.DeviceAdded.AddUFunction(this, n"DeviceAddedOrRemoved");
            AudioDeviceNotifSubsystem.DeviceRemoved.AddUFunction(this, n"DeviceAddedOrRemoved");
            AudioDeviceNotifSubsystem.DefaultRenderDeviceChanged.AddUFunction(this, n"DefaultDeviceChanged");
        }

        AudioMixer::GetAvailableAudioOutputDevices(DevicesObtainedCallback);
    }

    UFUNCTION()
    void OnAudioOutputDevicesObtained(const TArray<FAudioOutputDeviceInfo>&in AvailableDevices)
    {
        int32 NewSize = AvailableDevices.Num();
        NewSize++;
        OutputDevices.Reset(NewSize);
        OutputDevices.Append(AvailableDevices);

        AvailableOptionsStringArray.Reset(NewSize);
        AvailableOptionsTextArray.Reset(NewSize);

        // Placeholder - needs to be first option so we can format the default device string later
        // AddDynamicOption("",FText());
        FString SystemDefaultDeviceName;

        for (const FAudioOutputDeviceInfo& DeviceInfo : OutputDevices)
        {
            if (!DeviceInfo.DeviceId.IsEmpty() && !DeviceInfo.Name.IsEmpty())
            {
                // System Default 
                if (DeviceInfo.bIsSystemDefault)
                {
                    SystemDefaultDeviceId = DeviceInfo.DeviceId;
                    SystemDefaultDeviceName = DeviceInfo.Name;
                }

                // Current Device
                if (DeviceInfo.bIsCurrentDevice)
                {
                    CurrentDeviceId = DeviceInfo.DeviceId;
                }

                // Add the menu option
                AddDynamicOption(DeviceInfo.DeviceId, FText::FromString(DeviceInfo.Name));
            }
        }

        // AvailableOptionsTextArray[0] = FText::Format(FText::FromString("默认音频输出 ({0})"), FText::FromString(SystemDefaultDeviceName));
        SetDefaultValueFromString(SystemDefaultDeviceId);
    } 

    UFUNCTION()
    void OnCompletedDeviceSwap(const FSwapAudioOutputResult&in SwapResult)
    {

    }

    UFUNCTION()
    void DeviceAddedOrRemoved(FString DeviceId)
    {
        AudioMixer::GetAvailableAudioOutputDevices(DevicesObtainedCallback);
    }

    UFUNCTION()
    void DefaultDeviceChanged(EAudioDeviceChangedRole InRole, FString DeviceId)
    {
        AudioMixer::GetAvailableAudioOutputDevices(DevicesObtainedCallback);
    }
}