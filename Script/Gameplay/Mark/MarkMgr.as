struct FPlayerMarkData
{
    int64 CreateTime = 0; //创建时间
    int64 PlayerUID = 0; //玩家ID
    float Distance = 0;  //标记时玩家与敌方距离
    int32 SelectIndex = 0; //选中的标记
    EMarkInput InputType = EMarkInput::MMBClick;//输入模式
    EMarkActor ActorType = EMarkActor::None;//标记对象
    FString ItemName = "";
    ENeonMonsterSizeType SizeType = ENeonMonsterSizeType::Tiny;
    TArray<FString> ActorNameList;//标记对象名称列表
    bool bFirstInItemRange = true;//首次创建，十字准心范围内
}

struct FTeamRespondData
{
    TMap<int64, bool> PlayerUID2RespondResult;
}

class UMarkMgr : UScriptWorldSubsystem
{
    UPROPERTY()
    TMap<FString, FVector> EmptyActorList;//空地点

    UPROPERTY()
    TMap<FString, AActor> RealActorList;//实际地点

    TMap<FString, FTeamRespondData> RespondRecordList;//响应记录

    UPROPERTY()
    TMap<int64, FPlayerMarkData> PlayerUID2ActorNameList;//玩家标记数据缓存

    TArray<FString> QuickMsgAudioKeyArr;//轮盘快捷音频主Key
    TArray<FString> RespondTeamMateAudioKeyArr;//好友回复音频主Key

    const int32 MaxCacheNum = 5;
    float MaxRespondDistance = 50;
    float IntervalCDTime = 20.f;
    float LineTraceMaxDis = 20000.f;

    float GapTime = 1.f;
    float CurGap = 0.f;

    int64 ItemWheelTime = 0;
    FKey ItemWheelInKey;
    bool bIsClient = true;

    //玩家标记空Actor管理
    TMap<int64,AActor> EmptyActorDic;
    FVector2D IndicatorScreenSpaceOffset = FVector2D( 0.f, 0.f);
    TMap<int64, TWeakObjectPtr<UIndicatorDescriptor>> IndicatorArr;
    FCrossHairHitActor CurHitActorInfo;
    int64 CurMarkPlayerUID = 0; //当前添加标记的玩家
    FTimerHandle AddMarkTimerHandler;
    FTimerHandle RemoveMarkTierHandler;
    FCrossHairHitActor PressBtnHitActorInfo;//按下中键时标记的地点

    private TSet<EItemDetailType> _TargetBulletType;//子弹类型集合
    private TSet<EItemDetailType> _TargetWeaponType;//武器类型集合
           
    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        UWorld World = Cast<UWorld>(Outer);
        if (IsValid(World))
        {
            return World.GetNetMode() != ENetMode::NM_DedicatedServer;
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log(f"UNeonClientSysMgr::UScriptWorldSubsystem Initialize");
        QuickMsgAudioKeyArr.Add("LeaveHere");
        QuickMsgAudioKeyArr.Add("ComeHere");
        QuickMsgAudioKeyArr.Add("NeedBackup");
        QuickMsgAudioKeyArr.Add("NeedSupply");
        QuickMsgAudioKeyArr.Add("AttackHere");

        RespondTeamMateAudioKeyArr.Add("CopyThat");
        RespondTeamMateAudioKeyArr.Add("Negative");

        EmptyActorDic.Empty();
        IndicatorArr.Empty();

        //子弹
        _TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);
        //武器
        _TargetWeaponType.Add(EItemDetailType::Small_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Heavy_Weapon);
        _TargetWeaponType.Add(EItemDetailType::Throwable_Weapon);

        //可拾取物
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
       ClearMarkActor();

       bIsClient = Neon::IsClientOrStandalone(GetWorld());
       if(!bIsClient) return;
       auto MarkComp = MarkUtil::GetLocalMarkComponent(GetWorld());
       if(MarkComp !=nullptr)
       {
            MarkComp.UnBindInput(); 
       }

       QuickMsgAudioKeyArr.Empty();
       RespondTeamMateAudioKeyArr.Empty();

       FreeIndicator();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {   
        if(!bIsClient) return;
        ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LPS)) return;

        CurGap += DeltaTime;
        if(CurGap < GapTime) return;
        
        auto MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);
        IntervalCDTime = MarkUtil::GetMarkValueConfig().Duration;
        for(auto Elem : PlayerUID2ActorNameList)
        {
            int64 NowTime = MarkUtil::GetServerTime();
            int64 PlayerUID = Elem.GetKey();
            FPlayerMarkData PlayerMarkData = Elem.GetValue();

            if(PlayerMarkData.ActorNameList.Num() > 0 && PlayerMarkData.PlayerUID > 0 && NowTime >= PlayerMarkData.CreateTime + IntervalCDTime && (EmptyActorList.Num() > 0 || RealActorList.Num() > 0 ))
            {
                MarkComp.RemoveMark_Server(PlayerUID, true);
            }
        }

        CurGap = 0;
    }

    private void _CheckShowMarkTip()
    {
        bIsClient = Neon::IsClientOrStandalone(GetWorld());
        if(!bIsClient) return;

        if(EmptyActorList.Num() > 0 || RealActorList.Num() > 0 )
        {
            ViewUtil::ShowWnd(GameMainWndName::MarkTipContainer);
        }
        else
        {
            ViewUtil::HideWnd(GameMainWndName::MarkTipContainer);
        }
    }

    /**通过玩家UID清理空Actor缓存 */
    private void _ClearEmptyActorListByUID(int64 MarkPlayerUID)
    {
        if(EmptyActorList.IsEmpty()) return;

        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            TArray<FString> ActorNameList = PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList;
            for(auto TmpName : ActorNameList)
            {
                if(EmptyActorList.Contains(TmpName))
                {
                    EmptyActorList.Remove(TmpName);
                }
                _ClearTeamMateRepondData(TmpName);
            }
        }
    }

    /**通过玩家UID清理怪物Actor缓存 */
    private void _ClearRealActorListByUID(int64 MarkPlayerUID)
    {
        if(RealActorList.IsEmpty()) return;

        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            TArray<FString> ActorNameList = PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList;
            for(auto TmpName : ActorNameList)
            {
                if(RealActorList.Contains(TmpName))
                {
                    RealActorList.Remove(TmpName);
                }
                _ClearTeamMateRepondData(TmpName);
            }
        }
    }

    /**清理队友的响应记录 */
    private void _ClearTeamMateRepondData(FString ActorName)
    {
        if(RespondRecordList.IsEmpty()) return;

        if(RespondRecordList.Contains(ActorName))
             RespondRecordList.Remove(ActorName);
    }

    /**缓存玩家的标记数据 */
    private void _CachePlayerMarkData(int64 MarkPlayerUID, FString ActorName, EMarkActor InActorType, EMarkInput InputType, float InDistance, ENeonMonsterSizeType SizeType, FString InItemName ="", int32 SelectIndex=0)
    {
        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            int32 CacheNum = PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList.Num();
            //超过5条，清理首条
            if(CacheNum >= MaxCacheNum)
            {
                PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList.RemoveAt(0);
            }

            PlayerUID2ActorNameList[MarkPlayerUID].CreateTime = MarkUtil::GetServerTime();
            PlayerUID2ActorNameList[MarkPlayerUID].Distance = InDistance;
            PlayerUID2ActorNameList[MarkPlayerUID].PlayerUID = MarkPlayerUID;
            PlayerUID2ActorNameList[MarkPlayerUID].SelectIndex = SelectIndex;
            PlayerUID2ActorNameList[MarkPlayerUID].InputType = InputType;
            PlayerUID2ActorNameList[MarkPlayerUID].ActorType = InActorType;
            PlayerUID2ActorNameList[MarkPlayerUID].SizeType = SizeType;
            PlayerUID2ActorNameList[MarkPlayerUID].ItemName = InItemName;
            PlayerUID2ActorNameList[MarkPlayerUID].bFirstInItemRange = true;
            PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList.Add(ActorName);
        }
        else
        {
            FPlayerMarkData PlayerMarkData;
            PlayerMarkData.CreateTime = MarkUtil::GetServerTime();
            PlayerMarkData.Distance = InDistance;
            PlayerMarkData.PlayerUID = MarkPlayerUID;
            PlayerMarkData.SelectIndex = SelectIndex;
            PlayerMarkData.InputType = InputType;
            PlayerMarkData.ActorType = InActorType;
            PlayerMarkData.SizeType = SizeType;
            PlayerMarkData.ItemName = InItemName;
            PlayerMarkData.bFirstInItemRange = true;
            PlayerMarkData.ActorNameList.Add(ActorName);
            PlayerUID2ActorNameList.Add(MarkPlayerUID, PlayerMarkData);
        }
    }

    /**更新标记创建时间 */
    private void _UpdatePlayMarkDataCreateTime(int64 MarkPlayerUID)
    {
        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            PlayerUID2ActorNameList[MarkPlayerUID].CreateTime = MarkUtil::GetServerTime();
        }
    }

    /**更新标记创建时间 */
    void _UpdatePlayMarkDataFirstInRange(int64 MarkPlayerUID)
    {
        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            PlayerUID2ActorNameList[MarkPlayerUID].bFirstInItemRange = false;
        }
    }

    bool _GetTeamMateRespondData(FString ActorName, int64 RespondPlayerUID)
    {
        if(RespondRecordList.Contains(ActorName))
        {
            
            if(RespondRecordList[ActorName].PlayerUID2RespondResult.Contains(RespondPlayerUID))
            {
                return RespondRecordList[ActorName].PlayerUID2RespondResult[RespondPlayerUID];
            }
        }
        
        return false;
    }

    /**更新队友响应记录 */
    void _UpdateTeamMateRepondData(FString ActorName, int64 RespondPlayerUID, int32 InSelectIndex)
    {
        if(RespondRecordList.Contains(ActorName))
        {
            if(RespondRecordList[ActorName].PlayerUID2RespondResult.Contains(RespondPlayerUID))
            {
                RespondRecordList[ActorName].PlayerUID2RespondResult[RespondPlayerUID] = InSelectIndex == 0;
            }
            else
            {
                RespondRecordList[ActorName].PlayerUID2RespondResult.Add(RespondPlayerUID, true);
            }
        }
        else
        {
            FTeamRespondData RespondData;
            RespondData.PlayerUID2RespondResult.Add(RespondPlayerUID, true);
            RespondRecordList.Add(ActorName, RespondData);
        }
    }

    //可拾取物
    EMarkActor GetPickableActorType(FTableCfg_Item ItemCfg, EMarkActor DefaultActorType)
    {
        //武器
        if(ItemCfg.ItemType == EItemType::Weapon)
        {
            if(_TargetBulletType.Contains(ItemCfg.DetailType))
            {
                return EMarkActor::Ammo;
            }
            if(_TargetWeaponType.Contains(ItemCfg.DetailType))
            {
                return EMarkActor::Weapon;
            }
        }

        //药品
        if(ItemCfg.ItemType == EItemType::CureHp)
        {
            return EMarkActor::Medical;
        }

        //物资
        if(ItemCfg.ItemType == EItemType::Supply)
        {
            if(ItemCfg.DetailType == EItemDetailType::Basic_Supply)
            {
                return EMarkActor::Valueable;
            }

            if(ItemCfg.DetailType == EItemDetailType::Tactics_Supply)
            {
                return EMarkActor::Supplies;
            }
        }

        return DefaultActorType;
    }
//# region 标记处理

    /**客户端收到添加标记通知 */
    void AddMarkActor(int64 MarkPlayerUID, FString ActorName, AActor Actor, FVector Location, EMarkActor InActorType = EMarkActor::None, EMarkInput InputType = EMarkInput::MMBClick, float InDistance = 0, int32 SelectIndex = 0)
    {
        //每个标记玩家只允许有一条数据，其余需要移除
        _ClearEmptyActorListByUID(MarkPlayerUID);
        _ClearRealActorListByUID(MarkPlayerUID);
        RemoveIndicator(MarkPlayerUID);

        ENeonMonsterSizeType SizeType = ENeonMonsterSizeType::Tiny;
        FString ItemName = "";
        EMarkActor TmpActorType = InActorType;
        if(InActorType == EMarkActor::Enemy)
        {
            ANeonAICharacter MonsterActor = Cast<ANeonAICharacter>(Actor);
            if(!IsValid(MonsterActor)) return;
            if(!MonsterActor.IsAlive()) return;

            if(IsValid(MonsterActor) && MonsterActor.IsAlive())
            {
                RealActorList.Add(ActorName, Actor);
                FName TypeIDName = FName(String::Conv_IntToString(MonsterActor.TypeID));
                FMarkActorDesc Cfg = MarkUtil::GetMarkActorConfig(TypeIDName);
                SizeType = Cfg.SizeType;
                ItemName = Cfg.ActorNameTxt.ToString();
            }
        }
        else if(InActorType == EMarkActor::Pickable || InActorType == EMarkActor::Weapon)
        {
            RealActorList.Add(ActorName, Actor);
            ANeonItemInteract ItemInteractActor = Cast<ANeonItemInteract>(Actor);
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemInteractActor.GetID());
            ItemName = ItemCfg.Name.ToString();
            //可拾取物细分类型
            TmpActorType = GetPickableActorType(ItemCfg, InActorType);
        }
        else if(InActorType == EMarkActor::Box)
        {
            RealActorList.Add(ActorName, Actor);
            ANeonBoxContain BoxActor = Cast<ANeonBoxContain>(Actor);
            FBoxContainData ItemData = FBoxContainData();
            bool bHasGet = Neon::GetFBoxContainDataByID( BoxActor.GetID(), ItemData);
            if(bHasGet) 
            {
                ItemName = ItemData.Name.ToString();
            }
        }
        else
        {
            if(Actor == nullptr)
            {
                EmptyActorList.Add(ActorName, Location);
            }
            else
            {
                RealActorList.Add(ActorName, Actor);
            }
        }
        
        _CachePlayerMarkData(MarkPlayerUID, ActorName, TmpActorType, InputType, InDistance, SizeType, ItemName, SelectIndex);

        _CheckShowMarkTip();

        //播音频
        CurMarkPlayerUID = MarkPlayerUID;
        System::ClearAndInvalidateTimerHandle(AddMarkTimerHandler);
        AddMarkTimerHandler = System::SetTimerByName(this, n"_DeleyPlayAddMarkAudio", 0.5f, false);
    }

    UFUNCTION()
    private void _DeleyPlayAddMarkAudio()
    {
        FPlayerMarkData MarkData = GetPlayerMarkDataByUID(CurMarkPlayerUID);
        FString ActorName = "";
        int32 Num = MarkData.ActorNameList.Num();
        if(Num > 0)
        {
           ActorName =  MarkData.ActorNameList[Num - 1];
        }
        _PlayAddMarkAkAudio(CurMarkPlayerUID, ActorName, MarkData.InputType, MarkData.SelectIndex);
    }

    /**客户端收到移除标记通知 */
    void RemoveMarkActor(int64 MarkPlayerUID, bool bAutoRemove = false)
    {
        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            TArray<FString> ActorNameList = PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList;
            for(auto ActorName : ActorNameList)
            {
               _RemoveMarkActorByName(ActorName);
               _ClearTeamMateRepondData(ActorName);     
            }

            PlayerUID2ActorNameList[MarkPlayerUID].ActorNameList.Empty();
        }

        RemoveIndicator(MarkPlayerUID);

        _CheckShowMarkTip();

        //播音频
        if(!bAutoRemove)
        {
            PlaySound(MarkUtil::GetMarkVoiceConfig(FName("MarkCancel")).AkEvent);
            System::ClearAndInvalidateTimerHandle(RemoveMarkTierHandler);
            RemoveMarkTierHandler = System::SetTimerByName(this, n"_DeleyPlayRemoveMarkAudio", 0.5f, false);
            
        }
    }

    UFUNCTION()
    private void _DeleyPlayRemoveMarkAudio()
    {
        PlayPostEvent(MarkUtil::GetMarkVoiceConfig(FName("CancelMark_Female")));
    }

    private void _RemoveMarkActorByName(FString ActorName)
    {
        if(EmptyActorList.Contains(ActorName)) EmptyActorList.Remove(ActorName);

        if(RealActorList.Contains(ActorName)) RealActorList.Remove(ActorName);
    }

    void ClearMarkActor()
    {
        EmptyActorList.Empty();
        RealActorList.Empty();
        PlayerUID2ActorNameList.Empty();
        EmptyActorDic.Empty();
        if (System::TimerExistsHandle(AddMarkTimerHandler))
        {
            System::ClearAndInvalidateTimerHandle(AddMarkTimerHandler);
        }
        if (System::TimerExistsHandle(RemoveMarkTierHandler))
        {
            System::ClearAndInvalidateTimerHandle(RemoveMarkTierHandler);
        }
    }

    /**客户端收到更新标记通知 */
    void UpdateMarkActor(int64 OwnedMarkPlayerUID, int64 ResponMarkPlayerUID, FString ActorName, int32 InSelectIndex)
    {
        bIsClient = Neon::IsClientOrStandalone(GetWorld());
        if(!bIsClient) return;
        _CheckShowMarkTip();
        if(!ViewUtil::IsShowWnd(GameMainWndName::MarkTipContainer)) return;

        _UpdatePlayMarkDataCreateTime(OwnedMarkPlayerUID);
        _UpdateTeamMateRepondData(ActorName, ResponMarkPlayerUID, InSelectIndex);
        
        auto Widget = ViewUtil::GetWndBaseByWndName(GameMainWndName::MarkTipContainer);
        UMarkTipContain MarkTipContain = Cast<UMarkTipContain>(Widget);
        MarkTipContain.SetMarkResponData(OwnedMarkPlayerUID, ResponMarkPlayerUID, InSelectIndex);

        //播音频
        _PlayResponseMarkAkAudio(ResponMarkPlayerUID, InSelectIndex);
    }
//# endregion 标记处理
    bool IsPickable(AActor InActor)
    {
        bool bIsPickable = false;
        if(IsValid(InActor))
        {
            bIsPickable =  InActor.IsA(ANeonItemInteract);
        }

        return bIsPickable;
    }

    bool IsWeapon(AActor InActor)
    {
        bool bIsWeapon = false;
        if(IsValid(InActor))
        {
            bIsWeapon = InActor.IsA(ANeonItemInteract_Weapon_as);
        }
        return bIsWeapon;
    }

    bool IsBox(AActor InActor)
    {
        bool bBox = false;
        if(IsValid(InActor))
        {
            bBox = InActor.IsA(ANeonBoxContain);
        }
        return bBox;
    }

    bool IsBoxShowActor(AActor InActor)
    {
        bool bBoxShowActor = false;
        if(IsValid(InActor))
        {
            bBoxShowActor = InActor.IsA(ANeonBoxShowActor);
        }
        return bBoxShowActor;
    }

    //TODO 目前只处理敌对与空地点
    EMarkActor GetHitActorType(AActor InActor)
    {
        if(InActor == nullptr) return EMarkActor::None;

        //敌人
        if(Neon::IsMonster(InActor))
        {
            return EMarkActor::Enemy;
        }
        else if(IsPickable(InActor))
        {
            //武器
            if(IsWeapon(InActor))
            {
                return EMarkActor::Weapon;
            }
            else
            {
                return EMarkActor::Pickable;
            }
        }
        else if(IsBoxShowActor(InActor))
        {
            return EMarkActor::Box;
        }
        
        return EMarkActor::None;
    }

    /**屏幕中心点的位置 */
    FVector2D GetScreenCenterPosition()
    {
        auto PC = Gameplay::GetPlayerController(0);
        if (IsValid(PC))
		{
			int32 ViewportX = 0, ViewportY = 0;
			PC.GetViewportSize(ViewportX, ViewportY);
			FVector2D CrosshairScreenPosition(ViewportX / 2.f, ViewportY / 2.f);
            return CrosshairScreenPosition;
        }

        return FVector2D::ZeroVector;
    }

    //找到屏幕准心方向的hit
	FCrossHairHitActor FindCrossHairHit(float Distance = 20000.f)
    {
        FCrossHairHitActor HitActorInfo;
        auto PC = Gameplay::GetPlayerController(0);

        
		if (IsValid(PC))
		{
			int32 ViewportX = 0, ViewportY = 0;
			PC.GetViewportSize(ViewportX, ViewportY);

			FVector2D CrosshairScreenPosition(ViewportX / 2.f, ViewportY / 2.f);
			FVector WorldLocation;
			FVector WorldDirection;
			if (PC.DeprojectScreenPositionToWorld(CrosshairScreenPosition.X, CrosshairScreenPosition.Y, WorldLocation, WorldDirection))
			{
				FVector Start = WorldLocation;
        		FVector End = Start + (WorldDirection * Distance);

                //打射线
				// System::DrawDebugLine(Start, End, FLinearColor::Blue, 10.0f, 1);

				FHitResult Hit;
				FCollisionQueryParams Params;
				Params.AddIgnoredActor(PC.GetControlledPawn()); 

				if (System::LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params))
				{
					EMarkActor ActorType = GetHitActorType(Hit.GetActor());
                    
                    if(ActorType == EMarkActor::Enemy) 
                    {
                        HitActorInfo.ActorName = Hit.GetActor().GetName() + "";
                        HitActorInfo.Actor = Hit.GetActor();
                        HitActorInfo.Location = Hit.GetActor().GetActorLocation();
                        HitActorInfo.HitActorType = ActorType;
                    }
                    else if(ActorType == EMarkActor::Pickable || ActorType == EMarkActor::Weapon)
                    {
                        HitActorInfo.ActorName = Hit.GetActor().GetName() + "";
                        HitActorInfo.Actor = Hit.GetActor();
                        HitActorInfo.Location = Hit.GetActor().GetActorLocation();
                        HitActorInfo.HitActorType = ActorType;
                    }
                    else if(ActorType == EMarkActor::Box)
                    {
                        USceneComponent ParentComp  = Hit.GetActor().GetRootComponent();
                        AActor BoxActor =  ParentComp.GetAttachParent().GetOwner();

                        HitActorInfo.ActorName = BoxActor.GetName() + "";
                        HitActorInfo.Actor = BoxActor;
                        HitActorInfo.Location = BoxActor.GetActorLocation();
                        HitActorInfo.HitActorType = ActorType;
                    }
                    else
                    {
                        HitActorInfo.Location = Hit.Location;
                    }
				}
			}
		}

		return HitActorInfo;
    }

    /**呼出轮盘 */
    private void _OpenItemMarkWheel(EMarkItemWheel InItemWheelType = EMarkItemWheel::QuickMsg)
    {
        UItemMarkWheelWndData WidgetData = Cast<UItemMarkWheelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::MarkRingMenu));
        WidgetData.ItemWheelType = InItemWheelType;
        ViewUtil::ShowWnd(GameMainWndName::MarkRingMenu);
    }

    void CloseItemMarkWheel()
    {
        ViewUtil::HideWnd(GameMainWndName::MarkRingMenu, false, true);
    }

    //判断鼠标中键是否是对准队友的标记UI
    bool CheckCrossHairIsInTeammateRange()
    {
        ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LPS)) return false;
        
        if(!ViewUtil::IsShowWnd(GameMainWndName::MarkTipContainer)) return false;
        
        FVector2D ScreenCenterPos = GetScreenCenterPosition();
        int64 OwnedMarkPlayerUID = 0;
        int64 RespondPlayerUID = LPS.GetPlayerUID();
        FVector2D ItemPos = FVector2D::ZeroVector;
        auto Widget = ViewUtil::GetWndBaseByWndName(GameMainWndName::MarkTipContainer);
        UMarkTipContain MarkTipContain = Cast<UMarkTipContain>(Widget);
        MaxRespondDistance = MarkUtil::GetMarkValueConfig().MaxRespondRange;
        for(auto Elem : MarkTipContain.MarkItemList)
        {
            UUserWidget ItemWidget = Elem.GetValue();
            if(ItemWidget != nullptr)
            {
                UItemMarkBase Item = Cast<UItemMarkBase>(ItemWidget);
                OwnedMarkPlayerUID = Item.GetPlayerMarkData().PlayerUID;
                ItemPos = Item.GetPosition();
                float Distance = ItemPos.Distance(ScreenCenterPos);
                //瞄准的是队友的UI
                
                if(Distance <= MaxRespondDistance && OwnedMarkPlayerUID != 0 && OwnedMarkPlayerUID != RespondPlayerUID)
                {
                    return true;
                }
            }
        }

        return false;
    }

    /**根据模式记录地点 0标记中心点 1标记按下地点 */
    void SetModeLocation(int InMarkMode = 0)
    {
        int MarkMode = MarkUtil::GetMarkValueConfig().MarkMode;
        if (MarkMode == InMarkMode)
        {
           SetMarkLocation();
        }
    }

    /**按下时标记地点 */
    void SetMarkLocation()
    {
        LineTraceMaxDis = MarkUtil::GetMarkValueConfig().LineTraceMaxDis;
        PressBtnHitActorInfo = FindCrossHairHit(LineTraceMaxDis);
    }

    /**获取按下标记地点 */
    FCrossHairHitActor GetMarkLocation()
    {
        return PressBtnHitActorInfo;
    }

    /**长按轮盘时只标记空地点 */
    void UpdateMarkActorInfo()
    {
        FCrossHairHitActor OldHitActorInfo = GetMarkLocation();
        FCrossHairHitActor NewActorInfo;
        NewActorInfo.Location = OldHitActorInfo.Location;
        PressBtnHitActorInfo = NewActorInfo;
    }

    /**添加标记*/
    UFUNCTION()
    private void _SendAddMark(EMarkInput InputType, int32 SelectIndex)
    {
        SetModeLocation(0);
        //获取屏幕中心射线打中世界坐标位置
        if(InputType == EMarkInput::MMBLongPressed)
        {
            UpdateMarkActorInfo();
        }
        FCrossHairHitActor HitActorInfo = GetMarkLocation();
        FVector AimLocation = HitActorInfo.Location; //GlobalFunctionLibrary::FindCrossHairHit();
        // System::DrawDebugSphere(AimLocation, 100, 15, Duration = 2.f);
        // Log(f"UMarkMgr SendAddMark X:{AimLocation} Y:{AimLocation.Y} Z:{AimLocation.Z}");

        //生成空物体
        if(AimLocation != FVector::ZeroVector)
        {
            // MarkMgr.AddMarkActor(ActorName, EmptyActor, AimLocation, EMarkActor::None);
            ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(GetWorld());
            int64 PlayerUID = LPS.GetPlayerUID();
            auto MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);

            APlayerController PlayerController = Gameplay::GetPlayerController(0);
            FVector PlayerLoc = PlayerController.GetControlledPawn().GetActorLocation();
            float Len = PlayerLoc.Distance(AimLocation) / 100.0f;
            MarkComp.SendMark_Server(PlayerUID, HitActorInfo, InputType, Len, SelectIndex);
        }
    }

    /**检查玩家姿势是否是肩部射击 */
    bool CheckIfShoulderShooting()
    {
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);

            //是否持枪
            // USkeletalMeshComponent ActiveWeapon = LyraCharacter.GetActiveWeaponShowSkeletalMesh();
            // if(ActiveWeapon != nullptr)
            // {
            //     return true;
            // }
            UNeonWeaponStateComponent NeonWeaponStateComponent = LyraCharacter.GetWeaponStateComponent();
            if(NeonWeaponStateComponent != nullptr)
            {
                return NeonWeaponStateComponent.GetCurrentCrosshairVisible();
            }
        }
        return false;
    }

    //检测是否在UI的范围内
    bool CheckCrossHairInItemRange(UItemMarkBase ItemWidget)
    {
        FVector2D ScreenCenterPos = GetScreenCenterPosition();
        FVector2D ItemPos = ItemWidget.GetPosition();
        FVector2D FixedItemPos = FVector2D(ItemPos.X, ItemPos.Y);

        float Distance = ScreenCenterPos.Distance(FixedItemPos);
        MaxRespondDistance = MarkUtil::GetMarkValueConfig().MaxRespondRange;
        if(Distance <= MaxRespondDistance)
            return true;
        
        
        int64 OwnedMarkPlayerUID = ItemWidget.GetPlayerMarkData().PlayerUID;
        _UpdatePlayMarkDataFirstInRange(OwnedMarkPlayerUID);
        
        return false;
    }

    /**处理是添加还是移除，还是回应 */
    void HandleMark(EMarkInput InputType = EMarkInput::MMBClick, int32 SelectIndex = 0)
    {
        // Log(f"HandleMark InputType:{InputType} SelectIndex:{SelectIndex}");
        if(InputType == EMarkInput::MMBLongPressed && SelectIndex == -1)
            return;
        ALyraPlayerState LPS = MarkUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LPS)) return;

        int64 RespondPlayerUID = LPS.GetPlayerUID();

        if(!ViewUtil::IsShowWnd(GameMainWndName::MarkTipContainer) || InputType == EMarkInput::MMBDoubleClick) 
        {
            _SendAddMark(InputType, SelectIndex);
            return;
        }

        auto Widget = ViewUtil::GetWndBaseByWndName(GameMainWndName::MarkTipContainer);
        UMarkTipContain MarkTipContain = Cast<UMarkTipContain>(Widget);
        FVector2D ScreenCenterPos = GetScreenCenterPosition();
        int64 OwnedMarkPlayerUID = 0;
        FVector2D ItemPos = FVector2D::ZeroVector;
        auto MarkComp = LPS.GetComponentByClass(UGameMarkComponent_AS);

        MaxRespondDistance = MarkUtil::GetMarkValueConfig().MaxRespondRange;
        //响应记录
        for(auto Elem : MarkTipContain.MarkItemList)
        {
            FString Key = Elem.GetKey();
            UUserWidget ItemWidget = Elem.GetValue();
            if(ItemWidget != nullptr)
            {
                UItemMarkBase Item = Cast<UItemMarkBase>(ItemWidget);
                
                OwnedMarkPlayerUID = Item.GetPlayerMarkData().PlayerUID;
                ItemPos = Item.GetPosition();
                float Distance = ScreenCenterPos.Distance(ItemPos);
                //瞄准自己的UI(长按和双击时不移除)
                if(InputType == EMarkInput::MMBClick  &&  Distance <= MaxRespondDistance && OwnedMarkPlayerUID != 0 && OwnedMarkPlayerUID == RespondPlayerUID)
                {
                    //移除标记
                    MarkComp.RemoveMark_Server(RespondPlayerUID);
                    Log(f"UMarkMgr SendResponMark OwnerPlayerUID:{OwnedMarkPlayerUID}  ResponPlayerUID:{RespondPlayerUID} ItemPos:{ItemPos} ScreenCenterPos:{ScreenCenterPos} Distance:{Distance}");
                    return;
                }
                //瞄准别人的UI标记
                else if(Distance <= MaxRespondDistance && OwnedMarkPlayerUID != 0 && OwnedMarkPlayerUID != RespondPlayerUID)
                {
                    //响应标记
                    int32 TmpSelectIndex = SelectIndex;
                    bool bResponseResult = _GetTeamMateRespondData(Key, RespondPlayerUID);
                    if(InputType == EMarkInput::MMBClick)
                    {
                        bResponseResult = !bResponseResult;
                        TmpSelectIndex = bResponseResult ? 0 : 1;
                    }
                    MarkComp.ResponMark_Server(OwnedMarkPlayerUID, RespondPlayerUID, Key, TmpSelectIndex);
                    Log(f"ResponMark_Server OwnedMarkPlayerUID:{OwnedMarkPlayerUID} RespondPlayerUID:{RespondPlayerUID} ActorName:{Key} bResponseResult:{bResponseResult}");
                    Log(f"UMarkMgr SendResponMark OwnerPlayerUID:{OwnedMarkPlayerUID}  ResponPlayerUID:{RespondPlayerUID} ItemPos:{ItemPos} ScreenCenterPos:{ScreenCenterPos} Distance:{Distance}");
                    return;
                }
            }
        }

        //否则自己打标记
        _SendAddMark(InputType, SelectIndex);
    }

    /**获取玩家的UID通过缓存的标记ActorName*/
    int64 GetPlayerUIDByActorName(FString ActorName)
    {
        for(auto Ele :PlayerUID2ActorNameList)
        {
            int64 PlayerUID = Ele.GetKey();
            FPlayerMarkData MarkData = Ele.GetValue();
            for(auto TmpName : MarkData.ActorNameList)
            {
                if(TmpName == ActorName)
                {
                    return PlayerUID;
                }
            }
        }

        return 0;
    }

    /**获取标记信息，通过标记名 */
    FPlayerMarkData GetPlayerMarkDataByActorName(FString ActorName)
    {
        FPlayerMarkData MarkData;
        for(auto Ele :PlayerUID2ActorNameList)
        {
            MarkData = Ele.GetValue();
            for(auto TmpName : MarkData.ActorNameList)
            {
                if(TmpName == ActorName)
                {
                    return MarkData;
                }
            }
        }

        return MarkData;
    }

    /**获取标记信息，通过玩家名 */
    FPlayerMarkData GetPlayerMarkDataByUID(int64 MarkPlayerUID)
    {
        FPlayerMarkData MarkData;
        if(PlayerUID2ActorNameList.Contains(MarkPlayerUID))
        {
            MarkData = PlayerUID2ActorNameList[MarkPlayerUID];
        }

        return MarkData;
    }

    /**打开轮盘接口 */
    void HandleOpenItemMarkWheel()
    {
        if(CheckCrossHairIsInTeammateRange())
            _OpenItemMarkWheel(EMarkItemWheel::RespondTeamMate);
        else
            _OpenItemMarkWheel(EMarkItemWheel::QuickMsg);
    }



// #region 浮标相关
    void CreateEmptyActorByMarkPlayerUID(int64 MarkPlayerUID, FVector ActorLocation)
    {
        FName EmptyActorName = FName(FString::Format("EmptyActor{0}", MarkPlayerUID));
        if(!EmptyActorDic.Contains(MarkPlayerUID))
        {
            AActor Actor = SpawnActor(AActor, ActorLocation, FRotator::ZeroRotator, EmptyActorName);
            USceneComponent RootComponent = NewObject(this, USceneComponent);
            Actor.RootComponent = RootComponent;
            Actor.RootComponent.SetWorldLocation(ActorLocation);
            EmptyActorDic.Add(MarkPlayerUID, Actor);
        }
        else
        {
            if(EmptyActorDic[MarkPlayerUID] == nullptr)
            {
                AActor Actor = SpawnActor(AActor, ActorLocation, FRotator::ZeroRotator, EmptyActorName);
                USceneComponent RootComponent = NewObject(this, USceneComponent);
                Actor.RootComponent = RootComponent;
                Actor.RootComponent.SetWorldLocation(ActorLocation);
                EmptyActorDic[MarkPlayerUID] = Actor;
            }
        }
    }

    AActor GetEmptyActorByMarkPlayerUID(int64 MarkPlayerUID, FVector Location)
    {
        if(!EmptyActorDic.Contains(MarkPlayerUID) || EmptyActorDic[MarkPlayerUID] == nullptr)
        {
            CreateEmptyActorByMarkPlayerUID(MarkPlayerUID, Location);
        }
        else
        {
            EmptyActorDic[MarkPlayerUID].SetActorLocation(Location);
        }

        return EmptyActorDic[MarkPlayerUID];
    }

    /**获取指标描述器 */
    TWeakObjectPtr<UIndicatorDescriptor> GetIndicatorByPlayerUID(UObject Outer, int64 MarkPlayerUID)
    {
        TWeakObjectPtr<UIndicatorDescriptor> Indicator = nullptr;
        if (!IndicatorArr.Contains(MarkPlayerUID) || IndicatorArr[MarkPlayerUID] == nullptr)
        {
            Indicator = NewObject(Outer, UIndicatorDescriptor);
            IndicatorArr.Add(MarkPlayerUID, Indicator);
        }
        Indicator = IndicatorArr[MarkPlayerUID];
        return Indicator;
    }

    /**创建指示器UI */
    void CreateIndicatorWidget(TSoftClassPtr<UUserWidget> IndicatorWidgetClass, int64 MarkPlayerUID, FString ActorName, FVector Location, EMarkActor HitType = EMarkActor::None, AActor Actor = nullptr)
    {
        if(IndicatorWidgetClass.IsNull()) return;
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC)) return;

        ULyraIndicatorManagerComponent IndicatorManager =  LyraPC.GetComponent(ULyraIndicatorManagerComponent);
        if (!IsValid(IndicatorManager)) return;
        
        TWeakObjectPtr<UIndicatorDescriptor> Indicator =  GetIndicatorByPlayerUID(IndicatorManager, MarkPlayerUID);

        //TODO实体对象(分敌人，拾取物， 武器，设备等)
        FName BoneName = FName("Default");
        if(IsValid(Actor))
        {
            USceneComponent RootComponent = Actor.GetRootComponent();

            if(RootComponent == nullptr) return;
            if(Neon::IsMonster(Actor))
            {
                ANeonAICharacter Monster = Cast<ANeonAICharacter>(Actor);
                if(!Monster.IsAlive()) return;

                FName TypeIDName = FName(String::Conv_IntToString(Monster.TypeID));
                FMarkActorDesc Cfg = MarkUtil::GetMarkActorConfig(TypeIDName);
                IndicatorScreenSpaceOffset = FVector2D(Cfg.OffsetX, Cfg.OffsetY);
                BoneName = Cfg.BoneName;
                RootComponent = Monster.Mesh;
            }

            Indicator.Get().SetSceneComponent(RootComponent);
            CurHitActorInfo.Actor = Actor;
        }
        else
        {
            //空对象
            AActor EmptyActor = GetEmptyActorByMarkPlayerUID(MarkPlayerUID, Location);
            Indicator.Get().SetSceneComponent(EmptyActor.GetRootComponent());

            CurHitActorInfo.Actor = EmptyActor;
        }

        //碰撞信息
        CurHitActorInfo.ActorName = ActorName;
        CurHitActorInfo.HitActorType = HitType;
        CurHitActorInfo.Location = Location;

        Indicator.Get().SetIndicatorClass(IndicatorWidgetClass);
        Indicator.Get().SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
        Indicator.Get().SetBoundingBoxAnchor(FVector(0.5f, 0.5f, 0.5f));
        Indicator.Get().SetDataObject(this);
        Indicator.Get().SetVAlign(EVerticalAlignment::VAlign_Bottom);
        Indicator.Get().SetAutoRemoveWhenIndicatorComponentIsNull(true);
        Indicator.Get().SetClampToScreen(true);

        if (BoneName != FName("Default") && Indicator.Get().GetSceneComponent() !=nullptr && Indicator.Get().GetSceneComponent().DoesSocketExist(BoneName))
        {
            Indicator.Get().SetComponentSocketName(BoneName);
        }

        Indicator.Get().SetScreenSpaceOffset(IndicatorScreenSpaceOffset);

        IndicatorManager.AddIndicator(Indicator.Get());
    }

    /**创建指示器UI成功回调 */
    void OnCreateIndicatorWidget(UUserWidget Widget, TMap<FString, UUserWidget>& MarkItemList)
    {
        MarkItemList.Add(CurHitActorInfo.ActorName, Widget);
        if(Widget != nullptr)
        {
            ViewUtil::SetActive(Widget, true);
            UItemMarkBase Item = Cast<UItemMarkBase>(Widget);
            if(Item != nullptr)
            {
                Item.SetOwnerActor(CurHitActorInfo.Actor);
                FPlayerMarkData OwnerMarkData = GetPlayerMarkDataByActorName(CurHitActorInfo.ActorName);
                Item.SetPlayerMarkData(OwnerMarkData);
                PlayAddMarkPreAkAudio(OwnerMarkData);

                Item.PlayAnimIn();
            }
        }
    }

    /**释放Indicator */
    void FreeIndicator()
    {
        IndicatorArr.Empty();
    }

    bool RemoveIndicator(int64 MarkPlayerUID)
    {
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC)) return false;

        ULyraIndicatorManagerComponent IndicatorManager = LyraPC.GetComponent(ULyraIndicatorManagerComponent);
        if (!IsValid(IndicatorManager)) return false;

        if(IndicatorArr.Contains(MarkPlayerUID))
        {
            IndicatorManager.RemoveIndicator(IndicatorArr[MarkPlayerUID]);
            IndicatorArr[MarkPlayerUID].Get().UnregisterIndicator();
            IndicatorArr[MarkPlayerUID] = nullptr;
            IndicatorArr.Remove(MarkPlayerUID);
            return true;
        }

        return false;
    }
// #endregion 浮标相关  


// #region #音频相关
    //播放音效或人声
    void PlayPostEvent(FMarkVoiceCfg VoiceCfg)
    {
        // if(VoiceCfg.EventID > 0)
        // {
        //     PlayVoice(VoiceCfg.EventID);
        // }
        // else
        // {
        //     PlaySound(VoiceCfg.AkEvent);
        // }
        PlaySound(VoiceCfg.AkEvent);
    }

    //播人声
    private void PlayVoice(int EventID)
    {
        if(EventID <= 0) return;
        UGameAudioSubsystem AudioSubSys = UGameAudioSubsystem::Get();
        AudioSubSys.PostEvent(EventID);
    }

    //播音效
    void PlaySound(TSoftObjectPtr<UAkAudioEvent> InAkEvent)
    {
        if (!InAkEvent.IsNull() && InAkEvent.IsPending())
        {
            InAkEvent.LoadAsync(FOnSoftObjectLoaded(this, n"PlayAKSound"));
        }
        else
        {
            PlayAKSound(InAkEvent.Get());
        }
    }

    UFUNCTION()
    private void PlayAKSound(UObject LoadedObject)
    {
        UAkAudioEvent AudioEvent = Cast<UAkAudioEvent>(LoadedObject);
		if (AudioEvent == nullptr)
			return;
        AkGameplay::PostEvent(AudioEvent, nullptr, 0);    
    }

    /**播放添加标记前置音效 */
    void PlayAddMarkPreAkAudio(FPlayerMarkData MarkData)
    {
        PlaySound(MarkUtil::GetAKAudioEventByMarkActorType(MarkData));
    }

    /**播放添加标记语音 */
    private void _PlayAddMarkAkAudio(int64 MarkPlayerUID, FString ActorName,  EMarkInput InputType, int32 SelectIndex)
    {
        // int64 LocalPlayerUID = HUDUtil::GetLocalPlayerUIDByWorld(GetWorld());
        // Log(f"_PlayAddMarkAkAudio MarkPlayerUID:{MarkPlayerUID} LocalPlayerUID:{LocalPlayerUID}");
        ALyraPlayerState LPlayerState = MarkUtil::GetPlayerStateByPlayerUID(MarkPlayerUID);
        if(!IsValid(LPlayerState)) return;

        FName HeroID = LPlayerState.GetHeroID();
        if(InputType == EMarkInput::MMBLongPressed)
        {
            PlayPostEvent(GetWheelPanelAKAudioEvent(HeroID, EMarkItemWheel::QuickMsg, SelectIndex));
        }
        else
        {   
            FPlayerMarkData InMarkData = GetPlayerMarkDataByActorName(ActorName);
            PlayPostEvent(MarkUtil::GetAKAudioEventByMarkData(InMarkData));
        }
    }

    /**播回应标记语音 */
    private void _PlayResponseMarkAkAudio(int64 MarkPlayerUID, int32 SelectIndex)
    {
        ALyraPlayerState LPlayerState = MarkUtil::GetPlayerStateByPlayerUID(MarkPlayerUID);
        if(!IsValid(LPlayerState)) return;

        FName HeroID = LPlayerState.GetHeroID();
        bool bIsLocalPlayer = MarkUtil::IsLocalPlayer(MarkPlayerUID, GetWorld());
        if(!bIsLocalPlayer)
        {
            PlayPostEvent(GetWheelPanelAKAudioEvent(HeroID, EMarkItemWheel::RespondTeamMate, SelectIndex));
        }
    }

    /**根据HeroID获取角色性别 */
    private FString _GetHeroSexStr(FName HeroID)
    {
        FNeonHeroConfig HeroConfig = MarkUtil::GetHeroConfig(HeroID);
        FString SubKey = HeroConfig.bHeroSexIsMale ? "Male" : "Female";
        return SubKey;
    }

    /**获取轮盘语音配置 */
    FMarkVoiceCfg GetWheelPanelAKAudioEvent(FName HeroID, EMarkItemWheel ItemWheelStyle, int32 Index)
    {
        if(Index < 0 ) return FMarkVoiceCfg();
        
        if(ItemWheelStyle == EMarkItemWheel::QuickMsg)
        {
            if(QuickMsgAudioKeyArr.IsValidIndex(Index))
            {
                FName AudioKey = FName(QuickMsgAudioKeyArr[Index] + "_" + _GetHeroSexStr(HeroID));
                Log(f"ItemWheel QuickMsgAudioKeyArr AudioKey:{AudioKey} ");
                return MarkUtil::GetMarkVoiceConfig(AudioKey);
            }
        }
        else if(ItemWheelStyle == EMarkItemWheel::RespondTeamMate)
        {
            if(RespondTeamMateAudioKeyArr.IsValidIndex(Index))
            {
                FName AudioKey = FName(RespondTeamMateAudioKeyArr[Index] + "_" +  _GetHeroSexStr(HeroID));
                Log(f"ItemWheel RespondTeamMateAudioKeyArr AudioKey:{AudioKey} ");
                return MarkUtil::GetMarkVoiceConfig(AudioKey);
            }
        }
        
        return FMarkVoiceCfg();
    }
// #endregion

}