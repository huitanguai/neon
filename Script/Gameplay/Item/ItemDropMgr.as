// 道具掉落管理
class UItemDropMgr : UScriptWorldSubsystem
{

    TMap<int64, FPlayerDeathDropBox> PlayerDeathDropBoxs;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("UItemDropMgr Initialized!");

    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {

    }

    UFUNCTION(BlueprintOverride)
    void OnWorldBeginPlay()
    {
        UNeonAIManager AIManager = UNeonAIManager::Get();
        if (!IsValid(AIManager))
        {
            Log("UItemDropMgr::OnWorldBeginPlay: 未找到AIManager");
            return;
        }
        AIManager.CharacterDeadDelegate.AddUFunction(this, n"OnAICharacterDead");
    }

    UFUNCTION()
    void OnAICharacterDead(ANeonCharacterBase Character, FGameplayTag Type, int32 TypeId)
    {
        if(!IsValid(Character)) return;
        auto _World = FAngelscriptGameThreadScopeWorldContext(Character.GetWorld());
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(!IsValid(TableMgr)) return;

        ENetMode mynetMode = GetWorld().GetNetMode();
        if(mynetMode == ENetMode::NM_Client) return;
        
        FName KeyName =  FName(String::Conv_IntToString(TypeId));

        FMonsterItemDropConfig MonsterItemDropData;
        bool bHas = TableMgr.GetMonsterItemDropItemsCfgByKey(KeyName, MonsterItemDropData);  
        if(!bHas)
        {
            Log(f"UItemDropMgr.OnAICharacterDead FMonsterItemDropConfig Invalid !! KeyName = {KeyName}");
            return;
        }

        if(!MonsterItemDropData.SpawnGroupName.IsNone())
        {
            CreateMonsterDropItem(Character, MonsterItemDropData);
        }
        if(MonsterItemDropData.BoxContainID > 0)
        {
            CreateMonsterDropBox(Character, MonsterItemDropData);
        }
        //PlayAuioOnDropItem(ItemID);
        
    }

    void CreateMonsterDropItem(ANeonCharacterBase Character, const FMonsterItemDropConfig & MonsterItemDropData)
    {
        if(!IsValid(Character)) return;
        auto _World = FAngelscriptGameThreadScopeWorldContext(Character.GetWorld());
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(!IsValid(TableMgr)) return;
        FSpawnItemConfig SpawnItemData;
        int32 DifficultyLevel = int32(Neon::GetGameDifficultyLevel());
        FName SpawnRowName = FName(FString::Format("{0}_Difficulty{1}", MonsterItemDropData.SpawnGroupName.ToString(), DifficultyLevel));
        bool bHas = TableMgr.GetSpawnItemCfgByKey(SpawnRowName, SpawnItemData);
        if(!bHas)
        {
            Log(f"UItemDropMgr.CreateMonsterDropItem FSpawnItemConfig Invalid !! SpawnRowName = {SpawnRowName}");
            return;
        }
        int32 ItemID = GetInteractItemIDByWeight(SpawnItemData);
        if(ItemID <= 0)
        {
            return;           
        }
        FTransform Transform = Character.GetActorTransform();
        FVector pos = Transform.GetLocation();

        Transform.SetLocation(pos + MonsterItemDropData.DropStartOffset);
        Transform.SetRotation(Transform.Rotator() + MonsterItemDropData.DropStartDirOffset);
        ANeonItemInteract ItemInteract = Neon::CreateItemInteractByID(this, ItemID, Transform);
        if(!IsValid(ItemInteract)) return;
        UCapsuleComponent CapsuleComp = Character.CapsuleComponent;
        pos.Z =  pos.Z - CapsuleComp.CapsuleHalfHeight;
        FVector RandomPos;
        bool hasRandom = GetDropRandomPoint(pos, MonsterItemDropData.DropInnerRadius, MonsterItemDropData.DropOuterRadius, RandomPos);
        FVector GroundPos;
        SetGroundPos(Character, RandomPos, GroundPos);
        float InitVelocityZ  = Math::RandRange(MonsterItemDropData.InitVelocityZLower, MonsterItemDropData.InitVelocityZUpper);
        ItemInteract.ProjectileToPos(GroundPos, Transform.Rotator(), MonsterItemDropData.GravityScale, InitVelocityZ);
    }

    void CreateMonsterDropBox(ANeonCharacterBase Character, const FMonsterItemDropConfig & MonsterItemDropData)
    {
        if(!IsValid(Character)) return;
        auto _World = FAngelscriptGameThreadScopeWorldContext(Character.GetWorld());
        FTransform Transform = Character.GetActorTransform();
        FVector pos = Transform.GetLocation();

        Transform.SetLocation(pos + MonsterItemDropData.DropStartOffset);
        Transform.SetRotation(Transform.Rotator() + MonsterItemDropData.DropStartDirOffset);
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(Neon::CreateBoxContainByID(this, MonsterItemDropData.BoxContainID, Transform));
        if(nullptr == BoxContain) return;
        UCapsuleComponent CapsuleComp = Character.CapsuleComponent;
        pos.Z =  pos.Z - CapsuleComp.CapsuleHalfHeight;
        FVector RandomPos;
        bool hasRandom = GetDropRandomPoint(pos, MonsterItemDropData.DropInnerRadius, MonsterItemDropData.DropOuterRadius, RandomPos);
        float InitVelocityZ  = Math::RandRange(MonsterItemDropData.InitVelocityZLower, MonsterItemDropData.InitVelocityZUpper);
        BoxContain.ProjectileToPos(RandomPos, Transform.Rotator(), MonsterItemDropData.GravityScale, InitVelocityZ);
    }

    int32 GetInteractItemIDByWeight( FSpawnItemConfig &SpawnItemData)
    {
        int32 total_weight  = 0;
        for(TMapIterator<int32,int32> i : SpawnItemData.ItemIDToWeightMap)
        {
            total_weight += i.GetValue();
        }
        int32 Random = Math::RandRange(0, total_weight);
        for(TMapIterator<int32,int32> i : SpawnItemData.ItemIDToWeightMap)
        {
            if(Random <= i.GetValue())
            {
                return i.GetKey();
            }
            Random -= i.GetValue();
        }

        Log(f"AItemSpawnPoint_as.GetInteractItemIDByWeight cant find itemid by Weight !! SpawnGroupName = {SpawnItemData.GroupName}");
        return -1;
    }


    bool GetDropRandomPoint(const FVector & Center, float InnerRadius, float OuterRadius, FVector & OutPoint, int MaxAttempts = 10)
    {
        if(GetRandomNavPointInRing(Center, InnerRadius, OuterRadius, OutPoint, MaxAttempts))
        {
            return true;
        }
        if(UNavigationSystemV1::GetRandomReachablePointInRadius(Center, OutPoint, OuterRadius,))
        {
            return true;
        }
        OutPoint = Center;
        return false;
    }

    bool GetRandomNavPointInRing(const FVector & Center, float InnerRadius, float OuterRadius, FVector & OutPoint, int MaxAttempts = 10)
    {
        for(int32 i = 0; i < MaxAttempts; ++i)
        {   
            float RandomAngle = Math::RandRange(0.f, 2 * PI);
            float RandomRadius  = Math::RandRange(InnerRadius, OuterRadius);
            FVector RandomPoint = Center + FVector(RandomRadius * Math::Cos(RandomAngle), RandomRadius * Math::Sin(RandomAngle), 0.f);
            bool bProjectSuccess = UNavigationSystemV1::ProjectPointToNavigation(RandomPoint, OutPoint, nullptr, nullptr);
            if(bProjectSuccess) return true;
            
        }
        return false;
    }


    void PlayerDeathDropBox(UBackpackComponent BackpackComp, TArray<int32> &RemoveList)
    {
        if(nullptr == BackpackComp) return;
        ALyraPlayerState Lps  = Cast<ALyraPlayerState>(BackpackComp.GetOwner());
        if(nullptr == Lps) return;
        ALyraCharacter Lc =  Cast<ALyraCharacter>(Lps.GetPawn());
        if(nullptr == Lc) return;
        FTransform Transform = Lc.GetActorTransform();


        if(!HasChooseBoundaryLocation(Lc, Transform))
        {
            FVector NavigationPos;
            if(HasFindNavigationPos(Transform.GetLocation(), NavigationPos))
            {   
                Transform.SetLocation(NavigationPos);
                BackpackComp.SetNeedRespawnDrop(false);
            }
            else
            {
                BackpackComp.SetNeedRespawnDrop(true);
                Log(f"UItemDropMgr.PlayerDeathDropBox cant find  DeathDropBox pos !!");
                return;
            }
        }


        FVector pos = Transform.GetLocation();
        FVector GroundPos;
        SetGroundPos(Lc, pos,GroundPos);
        Transform.SetLocation(GroundPos);


        DoCreatePlayerDeathDropBox(BackpackComp, Transform, RemoveList);
    }

    void DoCreatePlayerDeathDropBox(UBackpackComponent BackpackComp, const FTransform &Transform,  TArray<int32> &RemoveList)
    {
        if(nullptr == BackpackComp) return;
        ALyraPlayerState Lps  = Cast<ALyraPlayerState>(BackpackComp.GetOwner());
        if(nullptr == Lps) return;
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return;
        FPlayerDeathDropConfig PlayerDeathDropData;
        bool bHas = TableMgr.GetPlayerDeathDropCfg(PlayerDeathDropData);  
        if(!bHas)
        {
            Log(f"UItemDropMgr.PlayerDeathDropBox FPlayerDeathDropConfig Invalid !!");
            return;
        }
        int64 PlayerUID = Lps.GetPlayerUID();
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(Neon::CreateBoxContainByID(this, PlayerDeathDropData.DeathDropBoxID, Transform));
        if(nullptr == BoxContain) return;
        UBoxDeathDropComponent_as BoxLootComponent = Cast<UBoxDeathDropComponent_as>(BoxContain.GetBoxLootComponent());
        if(nullptr == BoxLootComponent) return;
        BoxLootComponent.SetOwnerInfo(PlayerUID);
        
        int32 BagItemNum = BackpackComp.Bags[EItemSourceType::Type_Bag].BagMap.Num();
        int32 percent = 0;
        int32 BoxMaxNum = 1;
        EGameDifficultyLevel DifficultyLevel = Neon::GetGameDifficultyLevel();
        if(PlayerDeathDropData.DifficultyLevelDeathDropConfig.Contains(DifficultyLevel))
        {
            percent = PlayerDeathDropData.DifficultyLevelDeathDropConfig[DifficultyLevel].DropBagCapacityPercent;
            BoxMaxNum = PlayerDeathDropData.DifficultyLevelDeathDropConfig[DifficultyLevel].DeathDropBoxMaxNum;
        }
        KeepDeathDropBoxAmount(PlayerUID, BoxMaxNum, BoxContain);
        int32 DropNum = int32(BagItemNum * percent / 100.0 + 0.5);
        for(auto i:BackpackComp.Bags[EItemSourceType::Type_Bag].BagMap)
        {
            if(DropNum <= 0) return;
            int32 Random = Math::RandRange(0, 100); 
            int32 Percent = i.GetValue().GetDeathDropPercent();
            if(Percent  < Random) continue;
            int32 itemID = i.GetValue().GetItemID();
            int32 StackCount = i.GetValue().GetEntryStackCount();
            BoxLootComponent.AddItemToDeathDropBox(itemID, StackCount);
            Log(f"UItemDropMgr.PlayerDeathDropBox PlayerUID = {PlayerUID}, ItemID = {itemID},  ItemNum = {StackCount}");
            RemoveList.Add(i.GetValue().GetUID());
            DropNum -= 1;
        }
    }

    void KeepDeathDropBoxAmount(int64 PlayerUID, int32 BoxMaxNum, ANeonBoxContain BoxContain)
    {
        if(!PlayerDeathDropBoxs.Contains(PlayerUID))
        {
            PlayerDeathDropBoxs.Add(PlayerUID, FPlayerDeathDropBox());
        }
        PlayerDeathDropBoxs[PlayerUID].Boxs.Add(BoxContain);
        if(PlayerDeathDropBoxs[PlayerUID].Boxs.Num() > BoxMaxNum)
        {
            Log(f"UItemDropMgr.KeepDeathDropBoxAmount Destory overflow box PlayerUID = {PlayerUID}, BoxMaxNum = {BoxMaxNum},  BoxContain = {BoxContain}");
            if(PlayerDeathDropBoxs[PlayerUID].Boxs[0].IsValid())
            {
                PlayerDeathDropBoxs[PlayerUID].Boxs[0].Get().DestroyBoxContain();
            }
            PlayerDeathDropBoxs[PlayerUID].Boxs.RemoveAt(0);
        }
    }


    void SetGroundPos(AActor Character, const FVector &CurPos, FVector &GroundPos, float TraceDist = -1.f)
    {   
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UItemDropMgr::SetGroundPos ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        GroundPos = CurPos;
        FCollisionObjectQueryParams ObjectTypes;
        ObjectTypes.ObjectTypesToQuery = 0;
        for(auto i : ItemGlobalGameSetting.ItemGround0bjectTypeQueries)
        {
            ObjectTypes.AddObjectTypesToQuery(Neon::ObjectTypeConvertToChannel(i));
        }
        ObjectTypes.IgnoreMask = 0;

        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(Character);
        FHitResult HitResult;
        System::LineTraceSingleByObjectType(HitResult, CurPos + FVector(0.f, 0.f, 100.f), CurPos - FVector(0.f, 0.f, TraceDist > 0 ? TraceDist: ItemGlobalGameSetting.ItemDropLineTraceDist), ObjectTypes, QueryParams);
        //System::DrawDebugLine(CurPos + FVector(0.f, 0.f, 100.f), CurPos - FVector(0.f, 0.f, ItemGlobalGameSetting.ItemDropLineTraceDist), FLinearColor::Green, 20.f, 1.f);
        if (HitResult.GetbBlockingHit())
        {
           GroundPos = HitResult.ImpactPoint;
        }
    }

    bool HasChooseBoundaryLocation(ALyraCharacter Lc, FTransform &Transform)
    {
        ALyraPlayerController PC = Lc.GetLyraPlayerController();
        if(PC == nullptr) return false;
        UNeonPlayerRespawnComponent PlayerRespawnComp = PC.GetComponentByClass(UNeonPlayerRespawnComponent);
        if(PlayerRespawnComp == nullptr)
        {
            return false;
        }
        const FNeonRespawnRuntimeParams RuntimeParams = PlayerRespawnComp.GetRespawnRuntimeParams();
        if(RuntimeParams.DeathReason == EDeathReason::Boundary || RuntimeParams.DeathReason == EDeathReason::WaterBoundary)
        {
            Transform.SetLocation(RuntimeParams.BoundaryLocation);
            return true;
        }
        return false;
    }

    bool HasFindNavigationPos(const FVector & Center, FVector & OutPoint)
    {
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UItemDropMgr::HasFindNavigationPos ItemGlobalGameSetting Is Null!!!!");
            return false;
        }
        bool bProjectSuccess = UNavigationSystemV1::ProjectPointToNavigation(Center, OutPoint, nullptr, nullptr, ItemGlobalGameSetting.BoxDropNavigationQueryExtent);
        return bProjectSuccess;
    }

    // 保护处理，如果死亡时掉落选不到合适点，就在刚复活时选个复活点掉落(有可能这时候玩家的位置还是不正确)
    void PlayerDeathRespawnDropBox(UBackpackComponent BackpackComp, TArray<int32> &RemoveList)
    {
        if(nullptr == BackpackComp) return;
        ALyraPlayerState Lps  = Cast<ALyraPlayerState>(BackpackComp.GetOwner());
        if(nullptr == Lps) return;
        ALyraCharacter Lc =  Cast<ALyraCharacter>(Lps.GetPawn());
        if(nullptr == Lc) return;
        FTransform Transform = Lc.GetActorTransform();

        FVector pos = Transform.GetLocation();
        FVector GroundPos;
        SetGroundPos(Lc, pos,GroundPos);
        Transform.SetLocation(GroundPos);
        DoCreatePlayerDeathDropBox(BackpackComp, Transform, RemoveList);
        BackpackComp.SetNeedRespawnDrop(false);
        Log(f"UItemDropMgr::PlayerDeathRespawnDropBox GroundPos Is {GroundPos}");
    }
};
