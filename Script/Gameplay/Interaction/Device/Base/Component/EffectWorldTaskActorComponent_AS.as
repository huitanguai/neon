namespace InteractEffectWorldActor
{
    USTRUCT()
    struct FWorldTaskActorList
    {
        UPROPERTY()
        TMap<TWeakObjectPtr<ANeonTaskItemActorBase>, ETaskItemState> ChangeList;
    };
}

UCLASS(meta=(AllowedClasses="ANeonTaskItemActorBase"))
class UEffectWorldTaskActorComponent_AS : UActorComponent
{
    UPROPERTY(BlueprintReadWrite,EditAnywhere)
    TMap<ETaskItemState,InteractEffectWorldActor::FWorldTaskActorList> WorldTaskActorList;

    //DS or StandAlone
    UFUNCTION(BlueprintCallable)
    void OnOwnerStateChange(ETaskItemState CurrentState)
    {
        if(Neon::IsClient(this)) return;
        if(WorldTaskActorList.Contains(CurrentState))
        {
            for(auto Pair : WorldTaskActorList[CurrentState].ChangeList)
            {
                if(IsValid(Pair.GetKey().Get()))
                {
                    Log(n"LogNeonInteract", f"{GetOwner().GetName()} OnOwnerStateChange[{CurrentState}]:: Change {Pair.GetKey().Get().GetName()} To {Pair.GetValue()}  Net:{GetWorld().GetNetMode()}");
                    Pair.GetKey().Get().SetTaskItemState(Pair.GetValue());
                }
            }
        }
    }
};