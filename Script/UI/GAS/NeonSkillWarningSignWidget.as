
// 预警标识结构体
USTRUCT()
struct FWaringPointInfo
{
    // 预警标识点
    FVector WarningPoint;

    // 预警标记可视半径
    float VisibleRadius = 1500.0f;

    // 箭头对象实例
    TObjectPtr<UUserWidget> WarningArrowInst;
}

// 预警标识-箭头 逻辑类
UCLASS()
class UNeonSkillWarningSignWidget : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UCanvasPanel FrameContent;

// #region Config
    // 预警标识事件
    UPROPERTY(EditDefaultsOnly, Category="Config")
    FGameplayTag WarningSignEventTag;

    // 箭头控件蓝图
    UPROPERTY(EditDefaultsOnly, Category="Config")
    TSubclassOf<UUserWidget> ArrowWidgetClass;

    // 每隔几帧执行一次
    UPROPERTY(EditDefaultsOnly, Category="Config")
    int32 FramesToSkip = 10;
// #endregion Config

    FGameplayMessageListenerHandle WarningSignEventHandle;

    // 当Widget因在预警距离之外设为隐藏时, 其tick不会执行, 因此需通过定时器执行
    FTimerHandle InvisibleTimer;

    // ToDo: 后续建立战略大招实例唯一标签(NeonUltiSkillUID)机制, 应不再需要坐标点进行判断
    // 预警点数组
    TArray<FWaringPointInfo> WarningPointList;
    
    int32 FrameCounter = 0;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        // 初始化时默认隐藏
        SetVisibility(ESlateVisibility::Collapsed);
        
        ListenWarningSignMessage();    
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {    
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        // 降帧执行
        FrameCounter++;
        if (FrameCounter >= FramesToSkip)
        {
            // 超出范围不显示箭头Widget
            UpdateVisibilityByDist();
            FrameCounter = 0;
        }
    }

    void ListenWarningSignMessage()
    {
        // 监听战略大招发射事件
        WarningSignEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
            WarningSignEventTag,
            this,
            n"HandleWarningSignEvent",
            FSkillWarningSignEvent()
        );
    }

    UFUNCTION()
    void HandleWarningSignEvent(FGameplayTag ImTag, FSkillWarningSignEvent WaringSignEvent)
    {
        // 是否包含该预警点
        FWaringPointInfo PointInfo;
        bool bContainsPoint = FindByKeyInList(WaringSignEvent.SignPoint, PointInfo);

        // 通过事件控制 创建 or 销毁 危险指示箭头
        if (bContainsPoint && !WaringSignEvent.bEnableSign)
        {
            // 销毁箭头
            RemoveArrow(PointInfo.WarningArrowInst);

            // 移除预警点数据
            WarningPointList.Remove(PointInfo);

            // 清理定时器句柄

        }
        else if (!bContainsPoint && WaringSignEvent.bEnableSign)
        {
            // 创建箭头
            PointInfo.WarningPoint = WaringSignEvent.SignPoint;
            PointInfo.WarningArrowInst = CreateArrow(WaringSignEvent.SignPoint, WaringSignEvent.MaxWaveRadius);
            PointInfo.VisibleRadius = WaringSignEvent.MaxWaveRadius;
            
            // 添加到结构体
            WarningPointList.AddUnique(PointInfo);
        }

        // 判断数组是否为空
        if (WarningPointList.IsEmpty())
        {
            // 预警点清空, 隐藏UI
            SetVisibility(ESlateVisibility::Collapsed);

            // 清理定时器
            System::ClearAndInvalidateTimerHandle(InvisibleTimer);
        }
        else
        {
            // 存在预警点, 保持UI显示
            SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
    }

    // 创建新的箭头
    TObjectPtr<UUserWidget> CreateArrow(const FVector& SignPoint, float WarningRadius)
    {
        auto ArrowInst = WidgetBlueprint::CreateWidget(ArrowWidgetClass, GetOwningPlayer());
        if (IsValid(ArrowInst) && IsValid(FrameContent))
        {
            auto Child = FrameContent.AddChildToCanvas(ArrowInst);
            if (IsValid(Child))
            {
                // 设置SizeToContent
                Child.SetAutoSize(true);
            }

            // 向箭头子控件传入参数
            auto WarningArrow = Cast<UNeonSkillWarningArrowWidget>(ArrowInst);
            if (IsValid(WarningArrow))
            {
                WarningArrow.SignPoint = SignPoint;
                WarningArrow.WarningRadius = WarningRadius;
            }
        }

        return ArrowInst;
    }

    // 移除指定箭头
    void RemoveArrow(TObjectPtr<UUserWidget> WidgetInst)
    {
        if (IsValid(WidgetInst.Get()) && IsValid(FrameContent))
        {
            FrameContent.RemoveChild(WidgetInst.Get());
            WidgetInst.Get().SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    // 根据key查找指定元素
    bool IsContainsSignPoint(const FVector& SignPoint)
    {
        for (auto Info : WarningPointList)
        {
            if (SignPoint.Equals(Info.WarningPoint))
            {
                return true;
            }
        }

        // 未找到
        return false;
    }

    // 根据key查找指定元素
    bool FindByKeyInList(const FVector& SignPoint, FWaringPointInfo& OutInfo)
    {
        for (auto Info : WarningPointList)
        {
            if (SignPoint.Equals(Info.WarningPoint))
            {
                OutInfo = Info;
                return true;
            }
        }

        // 未找到
        return false;
    }

    // 根据玩家到预警信标的距离, 刷新Widget显示/隐藏
    void UpdateVisibilityByDist()
    {
        auto LocalPawn = GetOwningPlayerPawn();
        if (!IsValid(LocalPawn))
        {
            return;
        }

        // 获取玩家当前位置
        FVector CurrPosition = LocalPawn.GetActorLocation();
        // 预计可视数量
        int VisibleCount = WarningPointList.Num();
        for (auto WaringInfo : WarningPointList)
        {
            float Dist = CurrPosition.DistXY(WaringInfo.WarningPoint);
            auto WarningArrow = WaringInfo.WarningArrowInst;
            if (Dist>WaringInfo.VisibleRadius && IsValid(WarningArrow.Get()))
            {
                // 预警信标超出可视距离, 设为隐藏
                WarningArrow.Get().SetVisibility(ESlateVisibility::Hidden);
                // 可视箭头数量减一
                VisibleCount -= 1;
                
            }
            else
            {
                // 在预警距离内, 设为显示
                WarningArrow.Get().SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            }
        }

        // 判断一下是不是所有箭头都隐藏了
        if (VisibleCount==0)
        {
            // 隐藏当前Widget
            SetVisibility(ESlateVisibility::Hidden);
            // 设置定时器
            InvisibleTimer = System::SetTimer(this, "UpdateVisiByTimer", 1.0f, true);
        }
    }

    // 通过定时器刷新
    UFUNCTION()
    void UpdateVisiByTimer()
    {   
        if (!IsValid(GetWorld()))
        {   
            return;
        }

        auto LocalPawn = GetOwningPlayerPawn();
        if (!IsValid(LocalPawn))
        {
            return;
        }

        bool bClearTimer = false;
        // 获取玩家当前位置
        FVector CurrPosition = LocalPawn.GetActorLocation();
        for (auto WaringInfo : WarningPointList)
        {
            float Dist = CurrPosition.DistXY(WaringInfo.WarningPoint);
            auto WarningArrow = WaringInfo.WarningArrowInst;
            if (Dist<=WaringInfo.VisibleRadius && IsValid(WarningArrow.Get()))
            {
                // 先把当前Widget设为显示
                SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                // 再把箭头设为可视
                WarningArrow.Get().SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                bClearTimer = true;
            }
        }

        if (bClearTimer)
        {
            // 清理定时器
            System::ClearAndInvalidateTimerHandle(InvisibleTimer);
        }
    }
}