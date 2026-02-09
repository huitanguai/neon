UCLASS()
class UItemTipPosition:UObject
{
    UItemTip CurTip;

    float ScreenScale = 1;
    float ScreenWidth = 1;
    float ScreenHight = 1;
    FVector2D ViewportSize;

    // UItemTip 类改为 UWndBase 后，以下代码暂时注释保存
    void SetData(UItemTip M_CurTip)
    {
        CurTip = M_CurTip;
        ScreenScale = WidgetLayout::GetViewportScale();
        ViewportSize = WidgetLayout::GetViewportSize();
        FVector2D RealViewportSize = ViewportSize / ScreenScale;
        ScreenWidth = Math::FloorToFloat(RealViewportSize.X);
        ScreenHight = Math::FloorToFloat(RealViewportSize.Y);

        switch(CurTip.FromType)
        {
            case EItemFromtype::TYPE_BAG :
            BagPositionSet();
            break;

            default:
            BagPositionSet();
            break;
        }
    }

    void BagPositionSet()
    {
        if(CurTip == nullptr) return ;

        FGeometry Geometry = CurTip.FromItem.GetCachedGeometry();
        FGeometry TipGeometry = CurTip.FrameItemInfo.GetCachedGeometry();
        FVector2D ItemLocalCoordinate;
        Slate::ScreenToWidgetLocal(Geometry,FVector2D(0,0),ItemLocalCoordinate);
        FVector2D ItemLocalSize = Slate::GetLocalSize(Geometry);
        FVector2D TipLocalSize = Slate::GetLocalSize(TipGeometry);

        FVector2D TipPosition = FVector2D(-ItemLocalCoordinate.X + ItemLocalSize.X,-ItemLocalCoordinate.Y);

        if(TipPosition.X + TipLocalSize.X > ScreenWidth)
        {
            TipPosition.X = -ItemLocalCoordinate.X - TipLocalSize.X;
        }

        if(TipPosition.Y + TipLocalSize.Y > ScreenHight)
        {
            TipPosition.Y = -ItemLocalCoordinate.Y - TipLocalSize.Y;
        }

        ViewUtil::SetPosition(CurTip.FrameItemInfo, TipPosition);
        
    }




}