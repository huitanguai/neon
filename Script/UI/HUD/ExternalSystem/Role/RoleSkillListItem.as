event void FRoleSkillListItemClickEvent(URoleSkillListItem InItem);

class URoleSkillListItem : UUserWidget
{
    UPROPERTY(BindWidget) 
    private UButton BtnItem;

    UPROPERTY(BindWidget) 
    private UCanvasPanel FrameContent;

    UPROPERTY(BindWidget) 
    private UImage ImgIconSkill;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtName;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtInfo;

    UPROPERTY(BindWidget)
    private UImage ImgVideo;

    UPROPERTY(BindWidget)
    private UButton BtnPlay;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameLock;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameEquip;

    int32 SkillID = 0;
    bool bIsUltimateSkill = false;

    FRoleSkillListItemClickEvent OnSkillListItemClickEvent;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if (IsValid(BtnItem))
        {
            BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClicked");
        }

        if(IsValid(BtnPlay))
        {
            BtnPlay.OnClicked.AddUFunction(this, n"OnBtnPlayClicked");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if (IsValid(BtnItem))
        {
            BtnItem.OnClicked.Unbind(this, n"OnBtnItemClicked");
        }
        if(IsValid(BtnPlay))
        {
            BtnPlay.OnClicked.Unbind(this, n"OnBtnPlayClicked");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        
    }

    UFUNCTION()
    void OnBtnPlayClicked()
    {
        // 获取或创建窗口数据
        UNeonVideoPlayerWndData VideoWndData = Cast<UNeonVideoPlayerWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::NeonVideoPlayer));
        if(!IsValid(VideoWndData))
        {
            Warning("URoleSkillListItem OnBtnPlayClicked: Failed to get VideoWndData");
            return;
        }

        // 必须有有效的武器配置ID
        if(SkillID <= 0)
        {
            Warning(f"URoleSkillListItem OnBtnPlayClicked: Invalid SkillID={SkillID}");
            return;
        }


        FName VideoTagName = DTConfigUtil::GetNormalSkillCfgByID(SkillID).VideoId;
        if(VideoTagName == NAME_None)
        {
            Warning(f"URoleSkillListItem OnBtnPlayClicked: SkillID={SkillID} VideoTag.GetTagName() is NAME_None");
            return;
        }

        // 设置视频标签并打开视频播放窗口
        VideoWndData.MediaTagName = VideoTagName;
        ViewUtil::ShowWnd(GameMainWndName::NeonVideoPlayer);
    }

    UFUNCTION()
    private void OnBtnItemClicked()
    {
        OnSkillListItemClickEvent.Broadcast(this);
    }

    void SetData(int32 InSkillID, bool InIsUltimateSkill, bool bOwned, bool bEquipped)
    {
        SkillID = InSkillID;
        bIsUltimateSkill = InIsUltimateSkill;

        if (SkillID <= 0)
        {
            SetVisibility(ESlateVisibility::Collapsed);
            return;
        }

        SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(SkillID);
        if (IsValid(TxtName))
        {
            TxtName.SetText(ItemCfg.Name);
        }
        if (IsValid(TxtInfo))
        {
            TxtInfo.SetText(ItemCfg.DetailedDesc);
        }

        TSoftObjectPtr<UTexture2D> SkillIcon;
        if (bIsUltimateSkill)
        {
            FNeonUltimateSkillData UltimateCfg = DTConfigUtil::GetUltimateSkillCfgByID(SkillID);
            SkillIcon = UltimateCfg.SkillCommonData.SkillIcon;
        }
        else
        {
            FNeonHeroSkillData SkillCfg = DTConfigUtil::GetNormalSkillCfgByID(SkillID);
            SkillIcon = SkillCfg.SkillCommonData.SkillIcon;
        }

        if (IsValid(ImgIconSkill))
        {
            ImgIconSkill.SetBrushFromSoftTexture(SkillIcon);
        }

        if (IsValid(FrameLock))
        {
            ViewUtil::SetActive(FrameLock, !bOwned);
        }
        if (IsValid(FrameEquip))
        {
            ViewUtil::SetActive(FrameEquip, bEquipped);
        }
    }

    void SetInteractable(bool bEnabled)
    {
        if (IsValid(BtnItem))
        {
            BtnItem.SetIsEnabled(bEnabled);
        }
    }
}