enum EWW_AnimType
{
    None,
    Start,
    Out,
    Loop,
    Dim,
    Undim,
    Test,
    CodeCorrect,
    CodeIncorrect,
    CodeRestart,
    WeaponOut,
    Incorrect,
    NearCorrect,
    Correct,
    ProgressBar,
    ProgressBarDim,
    ProgressBarDimOut
}

UCLASS(Abstract)
class UWeatherWeapons_WidgetBase : UUserWidget
{
    private TMap<EWW_AnimType, UWidgetAnimation> TypeToAnimDic;

    protected void RegisterAnim(const EWW_AnimType& InType, UWidgetAnimation InAnim)
    {
        if(!TypeToAnimDic.Contains(InType))
            TypeToAnimDic.Add(InType, InAnim);
        else
            TypeToAnimDic[InType] = InAnim;
    }

    void PlayAnimBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            PlayAnimation(TypeToAnimDic[InType]);
    }

    void PlayAnimBy(const InteractWidgetAnimSequence::FWidgetPlayAnimParams& InParams)
    {
        if(TypeToAnimDic.Contains(InParams.AnimType) && IsValid(TypeToAnimDic[InParams.AnimType]))
            PlayAnimation(
                TypeToAnimDic[InParams.AnimType],
                InParams.StartAtTime,
                InParams.NumLoopsToPlay,
                InParams.PlayMode,
                InParams.PlaybackSpeed,
                InParams.bRestoreState);
    }

    void StopAnimBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            PauseAnimation(TypeToAnimDic[InType]);
    }

    float GetAnimCurrentTimeBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            return GetAnimationCurrentTime(TypeToAnimDic[InType]);
        return 0.f;
    }

    void BindToAnimFinishedBy(const EWW_AnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            BindToAnimationFinished(TypeToAnimDic[InType], InDelegate);
    }
    
    void UnbindAllFromAnimFinishedBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            UnbindAllFromAnimationFinished(TypeToAnimDic[InType]);
    }

    UWidgetAnimation GetAnimationBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            return TypeToAnimDic[InType];
        return nullptr;
    }

    bool IsAnimPlaying()
    {
        for(auto& Pair : TypeToAnimDic)
        {
            if(IsAnimPlayingBy(Pair.GetKey()))
                return true;
        }
        return false;
    }

    bool IsAnimPlayingBy(const EWW_AnimType& InType)
    {
        if(TypeToAnimDic.Contains(InType) && IsValid(TypeToAnimDic[InType]))
            return IsAnimationPlaying(TypeToAnimDic[InType]);
        return false;
    }
}