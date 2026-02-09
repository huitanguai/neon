enum EWW_SelectCoordinatesState
{
    None,
    Normal,
    Correct
}

event void FOnSelectCoordinatesStateChangeEvent(EWW_SelectCoordinatesState NewState);

class UWeatherWeapons_SelectCoordinates : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameCoordinates;
    UPROPERTY(BindWidget)
    private UCommonBorder PositionColor;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimNearCorrect;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimCorrect;

    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="瞄准点瞄准半径"))
    private float AimRidus = 20.f;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="瞄准点靠近半径"))
    private float AimNearRidus = 50.f;

    private EWW_SelectCoordinatesState PreState = EWW_SelectCoordinatesState::Normal;
    
    FOnSelectCoordinatesStateChangeEvent OnSelectCoordinatesStateChangeEvent; 

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
        RegisterAnim(EWW_AnimType::NearCorrect, AnimNearCorrect);
        RegisterAnim(EWW_AnimType::Correct, AnimCorrect);
    }

    void SetState(const EWW_SelectCoordinatesState& InState)
    {
        if(InState != EWW_SelectCoordinatesState::None)
        {
            FrameCoordinates.SetVisibility(
                InState == EWW_SelectCoordinatesState::Normal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

            PositionColor.SetVisibility(
                InState == EWW_SelectCoordinatesState::Correct ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

            if(PreState != InState)
                OnSelectCoordinatesStateChangeEvent.Broadcast(InState);
            PreState = InState;
        }
    }

    void UpdateCoordByPos(FVector2D InCurPos, FVector2D InFinalPos)
    {
        if(PreState == EWW_SelectCoordinatesState::Correct)
            return;
        
        float TotalDis = FVector2D::ZeroVector.Distance(InFinalPos);
        float Dis = Math::Min(TotalDis, InCurPos.Distance(InFinalPos));
        EWW_SelectCoordinatesState NewCoorState = EWW_SelectCoordinatesState::None;
        if(Dis <= AimRidus)    //瞄准
        {
            if(IsAnimPlaying())
                StopAllAnimations();
            PlayAnimBy(EWW_AnimType::Correct);
            NewCoorState = EWW_SelectCoordinatesState::Correct;
        }
        else
        {
            float NearCorrectLength = GetAnimationBy(EWW_AnimType::NearCorrect).GetEndTime();
            float Alpha = (TotalDis > KINDA_SMALL_NUMBER) ? (Dis / TotalDis) : 1.0f;
            Alpha = Math::Clamp(Alpha, 0.0f, 1.0f);
            float NearCorrectTime = (1.0f - Alpha) * NearCorrectLength;
            
            InteractWidgetAnimSequence::FWidgetPlayAnimParams AnimParam;
            AnimParam.AnimType = EWW_AnimType::NearCorrect;
            AnimParam.StartAtTime = NearCorrectTime;
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UpdateCoordByPos {NearCorrectTime}");
            PlayAnimBy(AnimParam);
            StopAnimBy(EWW_AnimType::NearCorrect);
        }

        if(PreState != NewCoorState)
            OnSelectCoordinatesStateChangeEvent.Broadcast(NewCoorState);
        PreState = NewCoorState;
    }

    EWW_SelectCoordinatesState GetCurrentState() const
    {
        return PreState;
    }
}