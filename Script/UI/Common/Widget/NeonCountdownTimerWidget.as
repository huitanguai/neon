event void FOnCountdownFinished();
event void FOnCountdownTick(int32 RemainingSeconds);

// Lightweight countdown timer widget that displays remaining whole seconds and broadcasts tick/finish events.
class UNeonCountdownTimerWidget : UUserWidget
{
    // Fired when the countdown reaches zero.
    UPROPERTY()
    FOnCountdownFinished OnCountdownFinished;

    // Fired after each tick with the new remaining seconds.
    UPROPERTY()
    FOnCountdownTick OnCountdownTick;

    int32 RemainingSeconds = 0;
    float TickInterval = 1.0f;
    FTimerHandle CountdownHandle;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UpdateDisplay(FormatMMSS(0));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
    }

    // Starts a countdown for the given number of whole seconds.
    UFUNCTION(BlueprintCallable)
    void StartCountdown(int32 InTotalSeconds, float InTickInterval = 1.0f)
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);

        RemainingSeconds = Math::Max(InTotalSeconds, 0);
        TickInterval = InTickInterval > 0.0f ? InTickInterval : 1.0f;

        UpdateDisplay(FormatMMSS(RemainingSeconds));

        if (RemainingSeconds <= 0)
        {
            BroadcastTick();
            FinishCountdown();
            return;
        }

        // Looping timer so we can pause/unpause via handle.
        CountdownHandle = System::SetTimerByName(this, n"HandleCountdownTick", TickInterval, true);
    }

    // Stops and clears any active countdown without broadcasting finish.
    void CancelCountdown()
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
    }

    // Pauses ticking; call ResumeCountdown to continue.
    void PauseCountdown()
    {
        if (System::IsTimerActiveHandle(CountdownHandle))
        {
            System::PauseTimerHandle(CountdownHandle);
        }
    }

    // Resumes ticking if a countdown is running.
    void ResumeCountdown()
    {
        if (System::IsTimerPausedHandle(CountdownHandle))
        {
            System::UnPauseTimerHandle(CountdownHandle);
        }
    }

    UFUNCTION()
    void HandleCountdownTick()
    {
        if (!System::IsTimerActiveHandle(CountdownHandle))
        {
            return;
        }

        RemainingSeconds = Math::Max(RemainingSeconds - 1, 0);
        UpdateDisplay(FormatMMSS(RemainingSeconds));

        BroadcastTick();

        if (RemainingSeconds <= 0)
        {
            FinishCountdown();
        }
    }

    UFUNCTION(BlueprintEvent, BlueprintCallable)
    void UpdateDisplay(FText NewTimeText) {}

    void BroadcastTick()
    {
        if (OnCountdownTick.IsBound())
        {
            OnCountdownTick.Broadcast(RemainingSeconds);
        }
    }

    UFUNCTION()
    void FinishCountdown()
    {
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
        if (OnCountdownFinished.IsBound())
        {
            OnCountdownFinished.Broadcast();
        }
    }

    FText FormatMMSS(int32 TotalSeconds)
    {
        int32 NewTotalSeconds = Math::Max(0, TotalSeconds);
        auto Minutes = Math::IntegerDivisionTrunc(NewTotalSeconds, 60);
        int32 Seconds = NewTotalSeconds % 60;

        FString SecondsString = Seconds < 10 ? "0" + String::Conv_IntToString(Seconds) : String::Conv_IntToString(Seconds);
        FString MinutesString = Minutes < 10 ? "0" + String::Conv_IntToString(Minutes) : String::Conv_IntToString(Minutes);
        return FText::FromString(MinutesString + ":" + SecondsString);
    }
}
