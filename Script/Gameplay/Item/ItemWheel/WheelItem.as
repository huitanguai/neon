class UWheelItem :UUserWidget
{

    UPROPERTY(BindWidget)
    UOverlay FrameBgNormal;

    UPROPERTY(BindWidget)
    UOverlay FrameBgSelect;

    UPROPERTY(BindWidget)
    UOverlay FrameLock;

    UPROPERTY(BindWidget)
    UOverlay FrameBgRing;

    UPROPERTY(BindWidget)
    UImage ImgIconShadow;

    UPROPERTY(BindWidget)
    UImage ImgIcon;



    UBackpackItemEntry ItemEntry;
    FItemWheelItemData ItemWheelItemData;
    int32 Index;
    int32 SelectIndex;

    UFUNCTION()
    void SetData(FItemWheelItemData M_ItemWheelItemData,int32 M_Index,int32 M_SelectIndex)
    {
        ItemWheelItemData = M_ItemWheelItemData;
        ItemEntry = ItemWheelItemData.ItemEntry;
        Index = M_Index;
        SelectIndex = M_SelectIndex;

        if(ItemEntry != nullptr)
        {
            ViewUtil::SetActive(FrameBgNormal ,true);
            ViewUtil::SetActive(FrameLock , false);

            ViewUtil::SetActive(ImgIconShadow ,true);
            ViewUtil::SetActive(ImgIcon ,true);

            ULyraInventoryItemInstance LyraInventoryItemInstance = ItemEntry.GetEntryItemInstance();
            FItemData ItemData;
            LyraInventoryItemInstance.GetCacheItemData(ItemData);
            WidgetFunc::SetImageBrushByUIResID(ImgIconShadow, ItemEntry.GetSilhouetteIcon(), true);
            WidgetFunc::SetImageBrushByUIResID(ImgIcon, ItemEntry.GetSilhouetteIcon(), true);
            // ImgIconShadow.SetBrushResourceObject(ItemData.ItemWheelBrush.ResourceObject);
            // ImgIcon.SetBrushResourceObject(ItemData.ItemWheelBrush.ResourceObject);
            

        }else
        {
            ViewUtil::SetActive(FrameBgNormal ,false);
            ViewUtil::SetActive(FrameLock , true);

            ViewUtil::SetActive(ImgIcon ,false);
            ViewUtil::SetActive(ImgIconShadow ,false);
        }
        float Angle = -60 + Index * 60;
        FrameBgRing.SetRenderTransformAngle(Angle);
        ShowItemSelect();
    }
     
    void ShowItemSelect()
    {
        if(Index == SelectIndex)
        {
            ViewUtil::SetActive(FrameBgSelect,true);
            ImgIcon.SetColorAndOpacity(FLinearColor(1,1,1,1));
        }else
        {
            ViewUtil::SetActive(FrameBgSelect,false);
            ImgIcon.SetColorAndOpacity(FLinearColor(0.309,0.332452,0.351533,1));
        }
    }

    void SetSelectIndex(int32 M_SelectIndex)
    {
        SelectIndex = M_SelectIndex;
        ShowItemSelect();
    }

}