
class URoomListItem : UCommonButtonBase
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtIP;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDiff;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtMember;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtMap;
    UPROPERTY(BindWidget)
    UImage ImgIconLock;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;
    
    URoomInfoObject RoomInfo;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
    }

    UFUNCTION()
    void SetData(URoomInfoObject InInfo)
    {
        RoomInfo = InInfo;

        TxtIP.SetText(Text::Conv_Int64ToText(RoomInfo.GetRoomId()));
        TxtName.SetText(FText::FromString(RoomInfo.GetRoomName()));
        TxtMember.SetText(FText::FromString("" + RoomInfo.GetCurMembers() + "/" + RoomInfo.GetMaxMembers()));

        TxtMap.SetText(UNeonClientSysMgr::Get().NeonRoomMgrSys.GetMapNameByMapID(RoomInfo.GetMapId()));

        TxtDiff.SetText(UNeonClientSysMgr::Get().NeonRoomMgrSys.GetDiffNameBy(RoomInfo.GetDifficulty()));

        ViewUtil::SetActive(ImgIconLock, !RoomInfo.GetPassword().IsEmpty());

        SetIsEnabled(RoomInfo.GetCurMembers() < RoomInfo.GetMaxMembers());
        
    }

    URoomInfoObject GetRoomInfo()
    {
        return RoomInfo;
    }

    void SetSelectState(bool bIsSelect)
    {
        ViewUtil::SetActive(FrameSelect, bIsSelect);
    }
}