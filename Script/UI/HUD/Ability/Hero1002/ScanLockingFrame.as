// 默认右上角咯
enum ECornerLayout
{
    TopRight,
    TopLeft,
    BottomRight,
    BottomLeft
};

event void FCornerLayoutChangedEvent(ECornerLayout CornerPosition);

class UScanLockingFrame : ULockingFrame
{
    UPROPERTY() FVector2D InfoLocalPosition;

    UPROPERTY() ECornerLayout CurrentCornerLayout = ECornerLayout::TopRight;

    // Connect ECornerLayout and according Offset
    UPROPERTY() TArray<FVector2D> CornerOffsets;
    
    FCornerLayoutChangedEvent CornerLayoutChangedEvent;

    float DefaultOffset = 80.f;
    default CornerOffsets.Add(FVector2D(150 + DefaultOffset, -200.f)); // TopRight
    default CornerOffsets.Add(FVector2D(-200 + DefaultOffset, -200.f)); // TopLeft
    default CornerOffsets.Add(FVector2D(150.f + DefaultOffset, 130.f + DefaultOffset)); // BottomRight


    default CornerOffsets.Add(FVector2D(-150.f + DefaultOffset, 130.f + DefaultOffset)); // BottomLeft


    // *********************** Constructor Function ***********************//
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Super::Construct();
        CornerLayoutChangedEvent.AddUFunction(this, n"UpdateCornerLayout");
        // Initial Layout
        CornerLayoutChangedEvent.Broadcast(ECornerLayout::TopRight);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Super::Destruct();
    }


    // *********************** Public Function ***********************//

    /**
	 * Priority TopRight layout, broadcast change when the layout changes, should input viewport position
	 *
     * @param WidgetAnchorScreenPos the center of scanning box; ViewportPosition
	 * @param BoxSize InfoBox size; ViewportPosition
     * @param Margin the allowed error; ViewportPosition
	 */
    UFUNCTION()
    void SuggestWidgetCorner(FVector2D WidgetAnchorScreenPos, FVector2D BoxSize, float Margin = -100.0f)
    {   
        // Pixel Location
        int32 ViewportX = 0, ViewportY = 0;
        GetOwningPlayer().GetViewportSize(ViewportX, ViewportY);

        // Use default corner layout
        ECornerLayout NewCornerLayout = ECornerLayout::TopRight;
        FVector2D RightLayoutPosition = WidgetAnchorScreenPos + CornerOffsets[0];

        float Scale = WidgetLayout::GetViewportScale();

        bool bOutRight = RightLayoutPosition.X + BoxSize.X > ViewportX / Scale + Margin;
        bool bOutTop   = RightLayoutPosition.Y + Margin < 0;
        if (bOutRight && bOutTop)
        {
            // c. 同时超出右边和上边 - 左下角
            NewCornerLayout = ECornerLayout::BottomLeft;
        }
        else if (bOutRight)
        {
            // a. 超出右边 - 左上角
            NewCornerLayout =  ECornerLayout::TopLeft;
        }
        else if (bOutTop)
        {
            // b. 超出上边 - 右下角
            NewCornerLayout =  ECornerLayout::BottomRight;
        }

        if (NewCornerLayout != CurrentCornerLayout)
        {
            CornerLayoutChangedEvent.Broadcast(NewCornerLayout);
            CurrentCornerLayout = NewCornerLayout;
        }
    }

    // *********************** Protected Function ***********************//

    // Set InfoBox Location
    UFUNCTION(BlueprintEvent)
    protected void UpdateInfoBoxLocation(FVector2D LocalPosition) { }

    // CornerLayoutChangedEvent Callback
    UFUNCTION()
    protected void UpdateCornerLayout(ECornerLayout CorneLayout)
    {
        InfoLocalPosition = CornerOffsets[CorneLayout];
        UpdateInfoBoxLocation(InfoLocalPosition);
    }

    // Pixel Location
    UFUNCTION()
    protected FVector2D GetInfoBoxPosition(FGeometry MyGeometry)
    {
        FVector2D PixelLocation;
        FVector2D ViewportLocation;
        Slate::LocalToViewport(MyGeometry, FVector2D::ZeroVector, PixelLocation, ViewportLocation);
        float Scale = WidgetLayout::GetViewportScale();
        return PixelLocation + CornerOffsets[CurrentCornerLayout] * Scale;
    }   

    // 获得ScanningBox的 CornerLocation
    UFUNCTION()
    FVector2D GetCornerLocation(FVector2D BoxSize, ECornerLayout Position) const
    {
        switch (Position)
        {
        case ECornerLayout::TopLeft:
            return FVector2D(0, 0);

        case ECornerLayout::TopRight:
            return FVector2D(BoxSize.X, 0);
            
        case ECornerLayout::BottomLeft:
            return FVector2D(0, BoxSize.Y);

        case ECornerLayout::BottomRight:
            return BoxSize;
        }
    }



    UFUNCTION(BlueprintEvent)
    void UpdateScanningBoxPosition(FVector2D ViewportPosition, bool bIsScanActivated) 
    {
        // FVector2D Position = ViewportPosition - LockingBoxSize1 / 2 * WidgetLayout::GetViewportScale();
        // if (bIsScanActivated != bIsCurrentScanActivate)
        // {
        //     bIsCurrentScanActivate = bIsScanActivated;
        //     // TODO Activate the according widget, and deactivate the previous widget
        // }
        // SetPositionInViewport(Position, true);
    }
};