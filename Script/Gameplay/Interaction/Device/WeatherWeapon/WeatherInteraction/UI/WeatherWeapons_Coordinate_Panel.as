struct FWW_CoordinatePanelData
{
    bool bIsActive = false;                             //瞄准是否激活
    FGameplayTagContainer PressedTags;                  //当前按下的按键
    bool bIsUpdateCoordPos = false;                     //是否更新准星坐标
    FVector2D NewCoorPos;                               //准星坐标
    FVector2D FinalPos = FVector2D(397.0, -279.0);      //正确瞄准点
    float MoveRidus = 670.f;                            //活动半径
}

class UWeatherWeapons_Coordinate_Panel : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    UMissionCom_Position WBP_MissionCom_Position;
    UPROPERTY(BindWidget)
    UWeatherWeapons_SelectCoordinates WBP_WeatherWeapons_SelectCoordinates;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameCoordinate;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimLoop;

    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="移动速度"))
    private float MoveSpeed = 300.f;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="上下左右输入Tag"))
    private TArray<FGameplayTag> InputTags;

    private FWW_CoordinatePanelData Data;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
        RegisterAnim(EWW_AnimType::Loop, AnimLoop);
    }

    void SetData(const FWW_CoordinatePanelData& InData)
    {
        Data = InData;

        if(InData.bIsActive && InData.bIsUpdateCoordPos)
        {
            WBP_WeatherWeapons_SelectCoordinates.SetVisibility(ESlateVisibility::Visible);
            UCanvasPanelSlot CoordSlot = Cast<UCanvasPanelSlot>(WBP_WeatherWeapons_SelectCoordinates.Slot);
            if(IsValid(CoordSlot))
                CoordSlot.SetPosition(InData.NewCoorPos);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(Data.bIsActive 
        && Data.PressedTags.Num() > 0 
        && InputTags.Num() >= 4 
        && WBP_WeatherWeapons_SelectCoordinates.GetCurrentState() != EWW_SelectCoordinatesState::Correct)
        {
            UCanvasPanelSlot CoordSlot = Cast<UCanvasPanelSlot>(WBP_WeatherWeapons_SelectCoordinates.Slot);
            if(IsValid(CoordSlot))
            {
                FVector2D OldPos = CoordSlot.GetPosition();
                FVector2D CurPos = FVector2D(OldPos);
                if(Data.PressedTags.HasTagExact(InputTags[0]))
                    CurPos.Y = CurPos.Y - (MoveSpeed * InDeltaTime);
                if(Data.PressedTags.HasTagExact(InputTags[2]))
                    CurPos.Y = CurPos.Y + (MoveSpeed * InDeltaTime);
                if(Data.PressedTags.HasTagExact(InputTags[1]))
                    CurPos.X = CurPos.X - (MoveSpeed * InDeltaTime);
                if(Data.PressedTags.HasTagExact(InputTags[3]))
                    CurPos.X = CurPos.X + (MoveSpeed * InDeltaTime);
                
                float Dis = CurPos.Distance(FVector2D::ZeroVector);
                CurPos = Dis > Data.MoveRidus ? OldPos : CurPos;
                CoordSlot.SetPosition(CurPos);
                
                WBP_WeatherWeapons_SelectCoordinates.UpdateCoordByPos(CurPos, Data.FinalPos);
            }
        }

        //Print(GetCoordinatesPositionNormalization().ToString());
    }

    void SetFrameCoordinateVisibility(ESlateVisibility InVisibility)
    {
        FrameCoordinate.SetVisibility(InVisibility);
    }

    /** 获取准星坐标 */
    FVector2D GetCoordinatesPosition() const
    {
        UCanvasPanelSlot CoordSlot = Cast<UCanvasPanelSlot>(WBP_WeatherWeapons_SelectCoordinates.Slot);
        if(IsValid(CoordSlot))
        {
            return CoordSlot.GetPosition();
        }
        return FVector2D::ZeroVector;
    }

    /** 获取归一化后的准星坐标 */
    FVector2D GetCoordinatesPositionNormalization() const
    {
        FVector2D CoordPosition = GetCoordinatesPosition();
        const float MinV = -Data.MoveRidus;
        const float MaxV =  Data.MoveRidus;
        const float Range = Math::Max(KINDA_SMALL_NUMBER, MaxV - MinV); // 2*MoveRidus

        const float NX = (CoordPosition.X - MinV) / Range;   // = (P.X + MoveRidus) / (2*MoveRidus)
        const float NY = (CoordPosition.Y - MinV) / Range;

        return FVector2D(Math::Clamp(NX, 0.f, 1.f), Math::Clamp(NY, 0.f, 1.f));
    }
}