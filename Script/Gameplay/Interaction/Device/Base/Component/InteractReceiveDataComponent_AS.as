event void FOnInteractReceiveDataEvent(FInteractDeviceData InData);

class UInteractReceiveDataComponent_AS : UActorComponent
{
    FOnInteractReceiveDataEvent OnInteractReceiveDataEvent;

    void ReceiveData(FInteractDeviceData InData)
    {
        OnInteractReceiveDataEvent.Broadcast(InData);
    }
}