namespace InteractEffectSequence
{
    enum ESequenceState
    {
        NeverPlay,  //从没播过
        Playing,    //播放中
        Finish      //播放结束
    };

    enum ENSFinishProcessType
    {
        None,       //不做任何处理
        AutoHide,   //自动隐藏
        Paused      //暂停
    };

    struct FNSConfig
    {
        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "要播放的 Niagara 资源")
        TObjectPtr<UNiagaraSystem> Effect = nullptr;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "下一个特效显示的时候是否自动隐藏")
        bool bAutoHide = true;

        // 延时隐藏（秒）
        // UPROPERTY(EditAnywhere, BlueprintReadWrite)
        // float DelayHideTime = 0.f;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "下一个间隔（秒）")
        float NextTime = 1.f;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "特效变换（相对位置）")
        FTransform RelativeTransform;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "所有特效结束后处理")
        ENSFinishProcessType FinishProcessType = ENSFinishProcessType::AutoHide; 

        UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "暂停在特效生命周期的哪一帧", Meta = (EditCondition = "FinishProcessType == ENSFinishProcessType::Paused", EditConditionHides))
        float PausedDesiredAge = 1.f;
    };
}


event void FOnEffectSequenceFinishEvent();

class UEffectSequenceComponent_AS : USceneComponent
{

    UPROPERTY(EditAnywhere, Category = "Config")
    TArray<InteractEffectSequence::FNSConfig> ConfigArr;

    private TArray<TObjectPtr<UNiagaraComponent>> NCompArr;

    private int32 CurrentEffectIndex = 0;

    /** 序列状态，非同步变量，仅客户端本地维护 */
    private InteractEffectSequence::ESequenceState SequenceState = InteractEffectSequence::ESequenceState::NeverPlay;

    /** 所有特效结束事件 */
    FOnEffectSequenceFinishEvent OnEffectSequenceFinishEvent; 

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        HideAllNSComp();
    }

    /** 开始播放启动特效序列 */
    void StartPlay()
    {
        if(GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            Init();
            CurrentEffectIndex = 0;
            PlayStartNS();
        }
    }

    private void Init()
    {
        // int32 NeedNum = ConfigArr.Num() - NCompArr.Num();
        // if(NeedNum <= 0)
        // {
        //     HideAllNSComp();
        //     return;
        // }  
        DestroyAllASComp();
        for(auto& Tmp : ConfigArr)
        {
            UNiagaraComponent NComp = Niagara::SpawnSystemAtLocation(
                Tmp.Effect, 
                GetWorldLocation() + Tmp.RelativeTransform.GetLocation(), 
                GetWorldRotation() + Tmp.RelativeTransform.Rotator(),
                Tmp.RelativeTransform.GetScale3D());
            if(IsValid(NComp))
                NCompArr.Add(NComp);
        }
        HideAllNSComp();

        SequenceState = InteractEffectSequence::ESequenceState::Playing;
    }

    void HideAllNSComp()
    {
        for(UNiagaraComponent NS : NCompArr)
        {
            if(IsValid(NS))
                NS.SetVisibility(false);
        }
    }

    private void AllNSCompFinishProcess()
    {
        int32 Len = ConfigArr.Num();
        for(int32 i = 0; i < Len; i++)
        {
            if(!NCompArr.IsValidIndex(i) || NCompArr[i].Get() == nullptr)
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"UEffectSequenceComponent_AS::AllNSCompFinishProcess Index:{i} Is InValid");
                continue;
            }

            if(ConfigArr[i].FinishProcessType == InteractEffectSequence::ENSFinishProcessType::AutoHide)
            {
                NCompArr[i].Get().DestroyComponent();
                NCompArr[i] = nullptr;
            }
            else if(ConfigArr[i].FinishProcessType == InteractEffectSequence::ENSFinishProcessType::Paused)
            {
                NCompArr[i].Get().SetVisibility(true);
                NCompArr[i].Get().SetDesiredAge(ConfigArr[i].PausedDesiredAge);
                NCompArr[i].Get().SetPaused(true);
            }
            
        }
    }

    private void DestroyAllASComp()
    {
        for(auto& Tmp : NCompArr)
        {
            if(IsValid(Tmp.Get()))
            {
                Tmp.Get().Deactivate();
                Tmp.Get().SetVisibility(false);
                Tmp.Get().DestroyComponent();
            }
        }

        NCompArr.Empty();
    }

    /** 启动特效步进 */
    UFUNCTION()
    private void PlayStartNS()
    {
        int32 StartNSArrLen = ConfigArr.Num();
        if(CurrentEffectIndex < StartNSArrLen)
        {
            //隐藏上一个特效
            if(CurrentEffectIndex > 0 && ConfigArr[CurrentEffectIndex - 1].bAutoHide && CurrentEffectIndex - 1 < StartNSArrLen)  
                NCompArr[CurrentEffectIndex - 1].Get().SetVisibility(false);

            //激活当前特效
            NCompArr[CurrentEffectIndex].Get().SetVisibility(true);
            NCompArr[CurrentEffectIndex].Get().Activate(true);

            //下一个计时
            System::SetTimer(this, "PlayStartNS", ConfigArr[CurrentEffectIndex].NextTime, false);

            //标记累加
            CurrentEffectIndex++;
        }
        else
        {
            //判断一次需不需要隐藏最后一个
            if(CurrentEffectIndex == StartNSArrLen && ConfigArr[CurrentEffectIndex - 1].bAutoHide)  
                NCompArr[CurrentEffectIndex - 1].Get().SetVisibility(false);

            //标志超出，结束
            FinishStartNS();
        }
    }

    /** 启动特效序列结束 */
    private void FinishStartNS()
    {
        AllNSCompFinishProcess();

        SequenceState = InteractEffectSequence::ESequenceState::Finish;
        OnEffectSequenceFinishEvent.Broadcast();
    }

    /** 获取特效序列状态 */
    const InteractEffectSequence::ESequenceState& GetSequenceState()
    {
        return SequenceState;
    }
}