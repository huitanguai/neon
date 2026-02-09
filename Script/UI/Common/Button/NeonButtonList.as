event void FOnNeonButtonListEntryCreated(AActor PayloadActor, UCommonButtonBase Button);
event void FOnNeonButtonListEntryClicked(AActor PayloadActor, UCommonButtonBase Button);
event void FOnNeonButtonListEntryHovered(AActor PayloadActor, UCommonButtonBase Button, bool bIsHover);

struct FNeonButtonListEntry
{
    UPROPERTY(EditAnywhere)
    FName ButtonId;

    UPROPERTY(EditAnywhere)
    FText ButtonText;

    // Optional per-entry button class override; falls back to DefaultButtonClass.
    UPROPERTY(EditAnywhere)
    TSubclassOf<UCommonButtonBase> ButtonClass;

    // Optional payload actor that travels with entry events.
    TWeakObjectPtr<AActor> PayloadActor;
}

// Simple horizontal button list; buttons are created at runtime and laid out in a container.
class UNeonButtonList : UUMGExtUserWidget
{
    UPROPERTY(EditAnywhere)
    TSubclassOf<UCommonButtonBase> DefaultButtonClass;

    UPROPERTY(EditAnywhere)
    TArray<FNeonButtonListEntry> ButtonEntries;

    // 没啥大用 When true, entries are rendered in reverse order (newest at the bottom). 
    UPROPERTY(EditAnywhere)
    bool bReverseRenderOrder = false;

    UPROPERTY(EditAnywhere)
    FMargin ButtonPadding = FMargin(0, 5.0f);

    UPROPERTY(BindWidget)
    UPanelWidget ButtonContainer;

    // Broadcasts when a button widget is created so UI can style/label it.
    FOnNeonButtonListEntryCreated OnEntryCreated;

    // Broadcasts when a button is clicked; provides the id and the widget.
    FOnNeonButtonListEntryClicked OnEntryClicked;

    // Broadcasts when a button is hovered/unhovered.
    FOnNeonButtonListEntryHovered OnEntryHovered;

    private TMap<UCommonButtonBase, FName> ButtonIdMap;
    private TMap<UCommonButtonBase, TWeakObjectPtr<AActor>> ButtonActorMap;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ClearEntries();
    }

    UFUNCTION(BlueprintCallable)
    void SetEntries(const TArray<FNeonButtonListEntry>& InEntries)
    {
        ButtonEntries = InEntries;
        RebuildButtons();
    }

    UFUNCTION(BlueprintCallable)
    void ClearEntries()
    {
        ButtonEntries.Empty();
        RebuildButtons();
    }

    UFUNCTION(BlueprintCallable)
    void RebuildButtons()
    {
        if (!IsValid(ButtonContainer))
        {
            return;
        }

        ButtonContainer.ClearChildren();
        ButtonIdMap.Empty();
        ButtonActorMap.Empty();

        TArray<FNeonButtonListEntry> RenderEntries;
        RenderEntries.Reserve(ButtonEntries.Num());

        if (bReverseRenderOrder)
        {
            // AngelScript bindings do not expose TArray::Reverse, so copy in reverse order.
            for (int32 Index = ButtonEntries.Num() - 1; Index >= 0; --Index)
            {
                RenderEntries.Add(ButtonEntries[Index]);
            }
        }
        else
        {
            RenderEntries = ButtonEntries;
        }

        for (auto& Entry : RenderEntries)
        {
            UCommonButtonBase Button = CreateButton(Entry);
            if (!IsValid(Button))
            {
                continue;
            }

            ButtonContainer.AddChild(Button);

            Button.SetPadding(ButtonPadding);
            // TODO yk a variable
            Button.SetMinDimensions(0.f, 90.f);


            // ButtonContainer.AddChild(Button);
            ButtonIdMap.FindOrAdd(Button) = Entry.ButtonId;
            ButtonActorMap.FindOrAdd(Button) = Entry.PayloadActor;

            // Let designers style/label the entry after creation.
            OnEntryCreated.Broadcast(Entry.PayloadActor.Get(), Button);

            Button.OnButtonBaseClicked.AddUFunction(this, n"HandleButtonClicked");
            Button.OnButtonBaseHovered.AddUFunction(this, n"HandleButtonHovered");
            Button.OnButtonBaseUnhovered.AddUFunction(this, n"HandleButtonUnhovered");
        }
    }

    UFUNCTION()
    void HandleButtonClicked(UCommonButtonBase Button)
    {
        TWeakObjectPtr<AActor> PayloadActor;
        if (!ButtonActorMap.Find(Button, PayloadActor))
        {
            // Fall back to id-only broadcast with null actor.
            OnEntryClicked.Broadcast(nullptr, Button);
            return;
        }

        OnEntryClicked.Broadcast(PayloadActor.Get(), Button);
    }

    UFUNCTION()
    void HandleButtonHovered(UCommonButtonBase Button)
    {
        BroadcastHover(Button, true);
    }

    UFUNCTION()
    void HandleButtonUnhovered(UCommonButtonBase Button)
    {
        BroadcastHover(Button, false);
    }

    void BroadcastHover(UCommonButtonBase Button, bool bIsHover)
    {
        TWeakObjectPtr<AActor> PayloadActor;
        ButtonActorMap.Find(Button, PayloadActor);
        OnEntryHovered.Broadcast(PayloadActor.Get(), Button, bIsHover);
    }

    UCommonButtonBase CreateButton(const FNeonButtonListEntry& Entry)
    {
        TSubclassOf<UCommonButtonBase> UseClass = Entry.ButtonClass.IsValid() ? Entry.ButtonClass : DefaultButtonClass;
        if (!UseClass.IsValid())
        {
            return nullptr;
        }

        UUserWidget CreatedWidget = WidgetBlueprint::CreateWidget(UseClass, GetOwningPlayer());
        return Cast<UCommonButtonBase>(CreatedWidget);
    }
}
