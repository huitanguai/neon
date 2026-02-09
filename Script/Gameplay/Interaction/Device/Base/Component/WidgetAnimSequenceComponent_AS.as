namespace InteractWidgetAnimSequence
{
    struct FWidgetPlayAnimParams
    {
        EWW_AnimType AnimType = EWW_AnimType::None;
        float StartAtTime = 0.0f;
        int32 NumLoopsToPlay = 1;       
        EUMGSequencePlayMode PlayMode = EUMGSequencePlayMode::Forward; 
        float PlaybackSpeed = 1.0f;     //播放速度缩放
        bool bRestoreState = false;     //播完是否回复修改的控件信息

        FString ToString() const
        {
            FString Str = "";
            Str += "StartAtTime:" + StartAtTime + " ";
            Str += "NumLoopsToPlay:" + NumLoopsToPlay + " ";
            Str += "PlayMode:" + PlayMode + " ";
            Str += "PlaybackSpeed:" + PlaybackSpeed + " ";
            Str += "bRestoreState:" + bRestoreState;
            return Str;
        }
    }

    struct FWidgetAnimElement
    {
        /** 动画所在Widget */
        TWeakObjectPtr<UUserWidget> Widget = nullptr;
        /** 动画 */
        TWeakObjectPtr<UWidgetAnimation> Animation = nullptr;
        /** 播放参数 */
        FWidgetPlayAnimParams Params = FWidgetPlayAnimParams();

        FWidgetAnimElement(UUserWidget InWidget, UWidgetAnimation InAnim, FWidgetPlayAnimParams InParams = FWidgetPlayAnimParams())
        {
            Widget = InWidget;
            Animation = InAnim;
            Params = InParams;
        }

        bool IsValid()
        {
            return Widget.IsValid() && Animation.IsValid();
        }
    }

    struct FWidgetAnimPackage
    {
        TArray<FWidgetAnimElement> AnimArr;

        void AddElem(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams = InteractWidgetAnimSequence::FWidgetPlayAnimParams())
        {
            InteractWidgetAnimSequence::FWidgetAnimElement Elem = InteractWidgetAnimSequence::FWidgetAnimElement(InWidget, InAnim, InParams);
            AnimArr.Add(Elem);
        }
    }
}


event void FOnWidgetAnimSequenceFinishEvent();
event void FOnWidgetAnimElementFinishEvent(InteractWidgetAnimSequence::FWidgetAnimElement InElem);
event void FOnWidgetAnimEvent(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams);

/**
 * Widget动画队列，
 * 多动画的元素监听第一个动画的结束作为元素的结束
 */
class UWidgetAnimSequenceComponent_AS : UActorComponent
{
    /** 队列容器 */
    private TArray<InteractWidgetAnimSequence::FWidgetAnimPackage> Packages;

    private int32 CurrentIndex = 0;

    /** 序列状态，非同步变量，仅客户端本地维护 */
    private InteractEffectSequence::ESequenceState SequenceState = InteractEffectSequence::ESequenceState::NeverPlay;

    /** 所有动画结束事件 */
    FOnWidgetAnimSequenceFinishEvent OnWidgetAnimSequenceFinishEvent;
    /** 某个元素开始结束事件 */
    FOnWidgetAnimElementFinishEvent OnWidgetAnimElementFinishEvent;
    /** 动画开始事件 */
    FOnWidgetAnimEvent OnWidgetAnimEvent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
    }

    /** 开始播放启动特效序列 */
    void StartPlay()
    {
        if(Neon::IsClientOrStandalone(this))
        {
            SequenceState = InteractEffectSequence::ESequenceState::Playing;
            CurrentIndex = 0;
            PlayNextWidgetAnim();
        }
    }

    /** 播放下一个包中的所有动画 */
    UFUNCTION()
    void PlayNextWidgetAnim()
    {
        //解绑上一个包的结束回调
        if(CurrentIndex > 0 && Packages.IsValidIndex(CurrentIndex - 1))
        {
            InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage = Packages[CurrentIndex - 1];
            if(UnbindAnimPackageFinish(AnimPackage))
                OnWidgetAnimElementFinishEvent.Broadcast(AnimPackage.AnimArr[0]);
        }

        int32 Len = Packages.Num();
        if(CurrentIndex < Len)
        {
            InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage = Packages[CurrentIndex];
            if(BindAnimPackageFinish(AnimPackage))
            {
                for(int32 i = 0; i < AnimPackage.AnimArr.Num(); i++)
                {
                    InteractWidgetAnimSequence::FWidgetAnimElement Elem = AnimPackage.AnimArr[i];
                    if(!Elem.IsValid())
                        continue;

                    UUserWidget Widget = Elem.Widget.Get();
                    UWidgetAnimation Anim = Elem.Animation.Get();
                    
                    //播放动画
                    PlayWidgetAnimation(Widget, Anim, Elem.Params, CurrentIndex);
                }
            }
            
            //累加
            CurrentIndex++;
        }
        else
        {
            //标志超出，结束
            WidgetAnimSquenceFinish();
        }
    }

    private void PlayWidgetAnimation(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams, int32 PackIndex = -1)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWidgetAnimSequenceComponent_AS:: PackIndex:{PackIndex} Play {InWidget.GetName()} {InAnim.GetName()} " + "{" + InParams.ToString() + "}");
        
        OnWidgetAnimEvent.Broadcast(InWidget, InAnim, InParams);

        InWidget.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        InWidget.PlayAnimation(InAnim, InParams.StartAtTime, InParams.NumLoopsToPlay, InParams.PlayMode, InParams.PlaybackSpeed, InParams.bRestoreState);
    }

    /** 队列结束 */
    private void WidgetAnimSquenceFinish()
    {
        UnbindWidgetAnimSequence();
        Packages.Empty();
        SequenceState = InteractEffectSequence::ESequenceState::Finish;
        OnWidgetAnimSequenceFinishEvent.Broadcast();
    }

    void Enqueue(InteractWidgetAnimSequence::FWidgetAnimPackage InPackage)
    {
        Packages.Add(InPackage);
    }

    void Enqueue(InteractWidgetAnimSequence::FWidgetAnimElement InElem)
    {
        InteractWidgetAnimSequence::FWidgetAnimPackage Package;
        Package.AnimArr.Add(InElem);
        Enqueue(Package);
    }

    void Enqueue(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams = InteractWidgetAnimSequence::FWidgetPlayAnimParams())
    {
        InteractWidgetAnimSequence::FWidgetAnimElement Elem;
        Elem.Widget = InWidget;
        Elem.Animation = InAnim;
        Elem.Params = InParams;
        Enqueue(Elem);
    }

    private void UnbindWidgetAnimSequence()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"-------------------------------- UWidgetAnimSequenceComponent_AS::UnbindWidgetAnimSequence Start --------------------------------");
        for(int32 i = 0; i < Packages.Num(); i++)
        {
            UnbindAnimPackageFinish(Packages[i]);
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"-------------------------------- UWidgetAnimSequenceComponent_AS::UnbindWidgetAnimSequence End --------------------------------");
    }

    private bool BindAnimPackageFinish(InteractWidgetAnimSequence::FWidgetAnimPackage& InPackage)
    {
        if(!InPackage.AnimArr.IsValidIndex(0))
            return false;

        InteractWidgetAnimSequence::FWidgetAnimElement Elem = InPackage.AnimArr[0];
        if(Elem.IsValid())
        {
            UUserWidget Widget = Elem.Widget.Get();
            UWidgetAnimation Anim = Elem.Animation.Get();
            FWidgetAnimationDynamicEvent AnimFinishEvent;
            AnimFinishEvent.BindUFunction(this, n"PlayNextWidgetAnim");
            Widget.UnbindAllFromAnimationFinished(Anim);
            Widget.BindToAnimationFinished(Anim, AnimFinishEvent);

            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWidgetAnimSequenceComponent_AS:: Bind {Widget.GetName()} {Anim.GetName()} FinishEvent ");

            return true;
        }
        return false;

        // for(int32 i = 0; i < InPackage.AnimArr.Num(); i++)
        // {
        //     InteractWidgetAnimSequence::FWidgetAnimElement Elem = InPackage.AnimArr[i];
        //     if(Elem.IsValid())
        //     {
        //         UUserWidget Widget = Elem.Widget.Get();
        //         UWidgetAnimation Anim = Elem.Animation.Get();

        //         FWidgetAnimationDynamicEvent AnimFinishEvent;
        //         AnimFinishEvent.BindUFunction(this, n"OnAnimFinsihHandle");
                
        //         Widget.UnbindAllFromAnimationFinished(Anim);
        //         Widget.BindToAnimationFinished(Anim, AnimFinishEvent);
        //         if(i == 0)
        //         {
        //             FWidgetAnimationDynamicEvent NextAnimFinishEvent;
        //             NextAnimFinishEvent.BindUFunction(this, n"PlayNextWidgetAnim");
        //             Widget.BindToAnimationFinished(Anim, NextAnimFinishEvent);
        //             UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWidgetAnimSequenceComponent_AS:: Bind {Widget.GetName()} {Anim.GetName()} FinishEventForNext ");
        //         }
        //     }
        //     else if(!Elem.IsValid() && i == 0)
        //     {
        //         return false;
        //     }
        // }
        // return true;
    }

    private bool UnbindAnimPackageFinish(InteractWidgetAnimSequence::FWidgetAnimPackage& InPackage)
    {
        if(InPackage.AnimArr.IsValidIndex(0))
        {
            InteractWidgetAnimSequence::FWidgetAnimElement Elem = InPackage.AnimArr[0];
            if(Elem.IsValid())
            {
                UUserWidget Widget = Elem.Widget.Get();
                UWidgetAnimation Anim = Elem.Animation.Get();
                Widget.UnbindAllFromAnimationFinished(Anim);

                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWidgetAnimSequenceComponent_AS:: UnBind {Widget.GetName()} {Anim.GetName()} FinishEvent ");

                return true;
            }
        }
        return false;

        // for(int32 i = 0; i < InPackage.AnimArr.Num(); i++)
        // {
        //     InteractWidgetAnimSequence::FWidgetAnimElement Elem = InPackage.AnimArr[i];
        //     if(Elem.IsValid())
        //     {
        //         UUserWidget Widget = Elem.Widget.Get();
        //         UWidgetAnimation Anim = Elem.Animation.Get();
        //         Widget.UnbindAllFromAnimationFinished(Anim);

        //         if(i == 0)
        //             UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWidgetAnimSequenceComponent_AS:: UnBind {Widget.GetName()} {Anim.GetName()} FinishEventForNext");
        //     }
        //     else if(!Elem.IsValid() && i == 0)
        //     {
        //         return false;
        //     }
        // }
        // return true;
    }

    void ResetWidgetAnimSequence()
    {
        if(SequenceState == InteractEffectSequence::ESequenceState::Playing)
        {
            UnbindWidgetAnimSequence();
            //TODO: 暂停动画
            SequenceState = InteractEffectSequence::ESequenceState::Finish;
        }
        OnWidgetAnimEvent.Clear();
        OnWidgetAnimSequenceFinishEvent.Clear();
        Clear();
    }

    private void Clear()
    {
        Packages.Empty();
    }
}