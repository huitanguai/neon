event void FSelectedHeroChanged();
event void FOwnedRoleChanged();
event void FMoneyDataChangeEvent();

// 货币类型
enum EMoneyType
{
	None = 0,
	Common = 1,
} 

// 管理角色数据，贯穿局内局外
class UNeonCharDataSubSystem : UScriptSystemBase
{

	FSelectedHeroChanged OnSelectedHeroChanged;
	FOwnedRoleChanged OnOwnedRoleChanged;

	// 玩家当前用的角色配置ID.
	private int32 CurHeroConfigID = -1;
	private int32 CurSelectRoleIDIndex = 0;
	// Lobby角色外观上次已应用的角色配置ID（用于避免重复Apply导致Update函数总返回true）
	private int32 LastAppliedLobbyHeroConfigID = -1;
	private TArray<int32> _AllRoleCfgID;
	// 当前已拥有的角色配置ID列表（由服务器同步/增量更新）
	private TArray<int32> _OwnedRoleCfgID;
	private bool bHasSetSkillInfo = false;
	private bool bIsShowSkillInfo = false;

	// 玩家的货币数据
	private TMap<EMoneyType, int32> _MoneyType2Count;

	// Lobby 角色外观资源异步加载（避免 TryLoad 阻塞）
	private bool bLobbyAppearanceLoading = false;
	private bool bLobbyAppearanceQueued = false;
	private int32 LobbyAppearancePendingCount = 0;
	private int32 LobbyAppearanceInFlightHeroCfgID = -1;
	private ANeonLobbyCharacter LobbyAppearanceInFlightTargetChar = nullptr;
	private FNeonHeroLobby LobbyAppearanceInFlightLobby;
	private int32 LobbyAppearanceQueuedHeroCfgID = -1;
	private ANeonLobbyCharacter LobbyAppearanceQueuedTargetChar = nullptr;
	private FNeonHeroLobby LobbyAppearanceQueuedLobby;

	// Lobby 角色蓝图类异步加载（避免 TryLoadClass 阻塞）
	private TSoftClassPtr<ANeonLobbyCharacter> LobbyCharacterBPClass;
	private bool bLobbyCharacterClassLoading = false;
	private bool bLobbyCharacterSpawnQueued = false;
	private int32 LobbyCharacterQueuedHeroCfgID = -1;
	private FNeonHeroLobby LobbyCharacterQueuedLobby;

	TArray<FString> HeadGroomName;

	FString LOBBY_BP_PATH = "/Game/Gameplay/Character/BP_NeonHeroLobbyCharacter.BP_NeonHeroLobbyCharacter_C";
	FString HEAD_MESH_COMPONENT_NAME = "SK_Head";

	UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
		Log("UNeonCharDataSubSystem, OnInit");

		HeadGroomName.Add("Hair");
		HeadGroomName.Add("EyesBrows");

		LobbyCharacterBPClass = TSoftClassPtr<ANeonLobbyCharacter>(FSoftObjectPath(LOBBY_BP_PATH));
	}

	// UFUNCTION(BlueprintOverride)
	// private void OnTick(float32 DeltaSeconds)
	// {
	//     Log(f"UNeonCharDataSubSystem, OnTick, {DeltaSeconds}");
	// }

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		Log("UNeonCharDataSubSystem, OnShutdown");
		bLobbyAppearanceLoading = false;
		bLobbyAppearanceQueued = false;
		LobbyAppearancePendingCount = 0;
		bLobbyCharacterClassLoading = false;
		bLobbyCharacterSpawnQueued = false;
		OnSelectedHeroChanged.Clear();
		OnOwnedRoleChanged.Clear();
	}

	// 【登录时】将服务器上纪录的HeroCfgID同步到sys。
	void SetInitHeroCfgID(int32 InitHeroCfgID)
	{
		//根据创角基础表初始化角色ID列表
		_AllRoleCfgID.Reset();
		TArray<FName> AllRowNames = DTConfigUtil::GetAllRowNames(DTConfigUtil::BasicSetupTableName);
		for(int32 i = 0; i < AllRowNames.Num(); i++)
		{
			FTableCfg_BasicSetup BasicSetup;
			UDTAccessSystem::Get().FindRow(DTConfigUtil::BasicSetupTableName, AllRowNames[i], BasicSetup);
			if(BasicSetup.AllowType == EItemDetailType::Basic_Character)
			{
				_AllRoleCfgID.Add(BasicSetup.ID);
			}
		}
		check(_AllRoleCfgID.Num() > 0);

		CurSelectRoleIDIndex = _AllRoleCfgID.FindIndex(InitHeroCfgID);
		check(CurSelectRoleIDIndex != -1); // 服务器给的InitHeroCfgID必须是合法的。

		CurHeroConfigID = _AllRoleCfgID[CurSelectRoleIDIndex];

		// 保险处理：确保初始角色在已拥有列表中
		if (_OwnedRoleCfgID.FindIndex(CurHeroConfigID) == -1)
		{
			_OwnedRoleCfgID.Add(CurHeroConfigID);
		}
	}

	void OnReceiveS2CCharacterSelectMsg(US2CCharacterSelectMsgObject InMsgObj)
	{
		int32 ErrorCode = InMsgObj.GetErrorCode();
		Log(f"UNeonCharDataSubSystem, OnReceiveS2CCharacterSelectMsg, errorCode:{ErrorCode}");
		if(ErrorCode == UProtoErrorCode::Success())
		{
			auto NewIndex = _AllRoleCfgID.FindIndex(InMsgObj.GetCharacterConfigID());
			check(NewIndex != -1);
			if(NewIndex != CurSelectRoleIDIndex)
			{
				Log(f"OnReceiveS2CCharacterSelectMsg, Index: {CurSelectRoleIDIndex} -> {NewIndex}, HeroCfgID: {CurHeroConfigID} -> {_AllRoleCfgID[NewIndex]}");
				CurSelectRoleIDIndex = NewIndex;
				CurHeroConfigID = _AllRoleCfgID[NewIndex];
				OnSelectedHeroChanged.Broadcast();
				UpdateOnRoleIndexChanged();
			}
		}
		else
		{
			Log(f"UNeonCharDataSubSystem, OnReceiveS2CCharacterSelectMsg, errorCode:{ErrorCode}");
		}
	}
	//endregion REGION 角色相关协议

	int32 GetCurHeroConfigID()
	{
		return CurHeroConfigID;
	}

	// 获取所有角色配置ID列表（用于UI展示）
	TArray<int32> GetAllRoleCfgIDs() const
	{
		return _AllRoleCfgID;
	}

	// 获取当前已拥有的角色配置ID列表
	TArray<int32> GetOwnedRoleCfgIDs() const
	{
		return _OwnedRoleCfgID;
	}

	// 判断是否已拥有指定角色
	bool HasOwnedRole(int32 RoleCfgID) const
	{
		if (RoleCfgID <= 0) return false;
		return _OwnedRoleCfgID.FindIndex(RoleCfgID) != -1;
	}

	// 添加已拥有角色（客户端本地缓存）。返回是否新增成功。
	bool AddOwnedRole(int32 RoleCfgID, bool bNotify = true)
	{
		if (RoleCfgID <= 0) return false;
		if (_OwnedRoleCfgID.FindIndex(RoleCfgID) != -1) return false;
		_OwnedRoleCfgID.Add(RoleCfgID);
		if (bNotify)
		{
			OnOwnedRoleChanged.Broadcast();
		}
		return true;
	}

	// 设置已拥有角色列表（用于服务器全量同步）
	void SetOwnedRoleList(const TArray<int32>& RoleCfgIDs, bool bNotify = true)
	{
		_OwnedRoleCfgID = RoleCfgIDs;
		// 保险处理：确保当前角色也在已拥有列表中
		if (CurHeroConfigID > 0 && _OwnedRoleCfgID.FindIndex(CurHeroConfigID) == -1)
		{
			_OwnedRoleCfgID.Add(CurHeroConfigID);
		}
		if (bNotify)
		{
			OnOwnedRoleChanged.Broadcast();
		}
	}

	// --- S2C 占位符：从服务器同步已拥有角色列表 ---
	// TODO: 后续替换为真实 S2C 协议对象解析
	void OnReceiveS2COwnedRoleListPlaceholder(const TArray<int32>& RoleCfgIDs)
	{
		SetOwnedRoleList(RoleCfgIDs, true);
	}

	// --- S2C 占位符：服务器通知新增已拥有角色 ---
	// TODO: 后续替换为真实 S2C 协议对象解析
	void OnReceiveS2CAddRolePlaceholder(int32 RoleCfgID)
	{
		AddOwnedRole(RoleCfgID, true);
	}

	int32 GetPlayerMoney(EMoneyType eType) const
	{
		int32 MoneyCnt = 0;
		if(_MoneyType2Count.Find(eType, MoneyCnt))
		{
			return MoneyCnt;
		}
		return 0;
	}

	private void _OnMoneyDataChanged(int32 MoneyItemCfgID, int32 MoneyCount, bool bNotify=true)
    {
        Log(f"_OnMoneyDataChanged, CfgID:{MoneyItemCfgID}, NewNum:{MoneyCount}");
        if(MoneyItemCfgID == DTConfigUtil::CommonMoneyItemCfgID)
        {
            _MoneyType2Count.Add(EMoneyType::Common, MoneyCount);
        }
        else
        {
            check(false); //未支持的类型
        }

        if(bNotify)
        {
			UNeonClientSysMgr::Get().UIDataObserveSys.MarkUIDataIsChanged(EUIDataEventType::eMainPlayerMoneyChanged);
        }
    }

	void RequestAllPlayerInitData()
	{
		// 金库数据
		UC2SInventoryItemListReadMsgObject MsgObject = NewObject(nullptr, UC2SInventoryItemListReadMsgObject);
        MsgObject.SetType(UProtoInventoryType::MoneyHouse()); // Money
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void OnReceiveInitPlayerMoneyDataMsgObj(US2CInventoryItemListReadMsgObject MsgObj)
	{
		auto ContainerType = MsgObj.GetType();
		check(ContainerType == UProtoInventoryType::MoneyHouse());
		int32 ItemCount = MsgObj.SizeInventoryItemList();
        for (int32 i = 0; i < ItemCount; ++i)
        {
            UInventoryItemInfoObject ItemInfo = MsgObj.GetInventoryItemList(i);
			_OnMoneyDataChanged(ItemInfo.GetItemCfgID(), ItemInfo.GetItemNum(), false);
        }
	}

	void OnReceivePlayerMoneyDataNotityMsg(US2CInventoryItemListNotifyObject MsgObj)
	{
		auto ContainerType = MsgObj.GetType();
		check(ContainerType == UProtoInventoryType::MoneyHouse());
		int32 ItemCount = MsgObj.SizeInventoryItemList();
        for (int32 i = 0; i < ItemCount; ++i)
        {
            UInventoryItemInfoObject ItemInfo = MsgObj.GetInventoryItemList(i);
            _OnMoneyDataChanged(ItemInfo.GetItemCfgID(), ItemInfo.GetItemNum(), true);
        }
	}

	FNeonHeroConfig GetCurHeroConfig()
	{
		FNeonHeroConfig HeroCfg;
		CurHeroConfigID= _AllRoleCfgID[CurSelectRoleIDIndex];
		return DTConfigUtil::GetHeroConfigByID(CurHeroConfigID);
	}

	//获取当前玩家用的角色
	ANeonLobbyCharacter GetPerformerChar()
	{
		ANeonLobbyCharacter PerformerChar = nullptr;
		TArray<AActor> ActorList;
		Gameplay::GetAllActorsOfClass(ANeonLobbyCharacter, ActorList);
		for (AActor& SceneActor : ActorList)
		{
			auto CharActor = Cast<ANeonLobbyCharacter>(SceneActor);
			if (CharActor != nullptr && CharActor.GetName().ToString().StartsWith("BP_NeonHero"))
			{
				PerformerChar = CharActor;
				break;
			}
		}
		return PerformerChar;
	}

// #region REGION Lobby角色外观应用相关
	void PauseMeshPauseAnims(USkeletalMeshComponent& MeshComp, bool InPauseAnims)
	{
		if (MeshComp == nullptr) return;
		MeshComp.bPauseAnims = InPauseAnims;
		if(InPauseAnims)
		{
			MeshComp.SetAnimation(nullptr);
			MeshComp.SetAnimInstanceClass(nullptr);
		}
	}

	private void ApplyLobbyBodySync(USkeletalMeshComponent& MeshComp, const FNeonHeroLobby& Lobby)
	{
		if (Lobby.BodySkeletalMeshAsset.IsNull())
		{
			MeshComp.SetSkeletalMeshAsset(nullptr);
			return;
		}

		MeshComp.SetSkeletalMeshAsset(Lobby.BodySkeletalMeshAsset.Get());
	}

	private void ApplyLobbyAnimationSync(USkeletalMeshComponent& MeshComp, const FNeonHeroLobby& Lobby)
	{
		MeshComp.SetAnimationMode(Lobby.AnimationMode);
		if (Lobby.AnimationMode == EAnimationMode::AnimationSingleNode)
		{
			if (Lobby.AnimationAsset.IsNull())
			{
				MeshComp.SetAnimation(nullptr);
				return;
			}

			UAnimationAsset AnimationAsset = Lobby.AnimationAsset.Get();
			MeshComp.SetAnimation(AnimationAsset);
			if (AnimationAsset != nullptr)
				MeshComp.Play(true);
			else
				MeshComp.SetAnimation(nullptr);
			return;
		}
		else if (Lobby.AnimationMode == EAnimationMode::AnimationBlueprint)
		{
			if (Lobby.AnimClass.IsNull())
			{
				MeshComp.SetAnimInstanceClass(nullptr);
				return;
			}

			UClass AnimClass = Lobby.AnimClass.Get();
			MeshComp.SetAnimInstanceClass(AnimClass);
			if (AnimClass == nullptr)
				MeshComp.SetAnimInstanceClass(nullptr);
			return;
		}

		MeshComp.SetAnimation(nullptr);
		MeshComp.SetAnimInstanceClass(nullptr);
	}

	private void ApplyLobbyHeadAndGroomSync(ANeonLobbyCharacter TargetChar, const FNeonHeroLobby& Lobby)
	{
		if (TargetChar == nullptr) return;
		auto HeadMesh = Cast<USkeletalMeshComponent>(TargetChar.GetComponentByName(HEAD_MESH_COMPONENT_NAME));
		if (HeadMesh == nullptr) return;

		// Prevent groom remnants when switching heroes.
		ClearHeadGroomMap(TargetChar);

		if (Lobby.HeadSkeletalMeshAsset.IsNull())
		{
			HeadMesh.SetSkeletalMeshAsset(nullptr);
			return;
		}

		USkeletalMesh HeadSK = Lobby.HeadSkeletalMeshAsset.Get();
		HeadMesh.SetSkeletalMeshAsset(HeadSK);
		if (HeadSK == nullptr) return;

		for (auto& Pairs : Lobby.HeadGroomMap)
		{
			FString LobbyName = Pairs.GetKey();
			if (LobbyName.Len() <= 0) continue;

			auto GroomComponent = Cast<UGroomComponent>(TargetChar.GetComponentByName(LobbyName));
			if (GroomComponent == nullptr) continue;

			FNeonHeroLobbyGroom LobbyGroom = Pairs.GetValue();
			if(!LobbyGroom.GroomAsset.IsNull())
			{
				GroomComponent.SetGroomAsset(LobbyGroom.GroomAsset.Get());
			}
			if(!LobbyGroom.BindingAsset.IsNull())
			{
				GroomComponent.SetBindingAsset(LobbyGroom.BindingAsset.Get());
			}
		}
	}

	void ApplyHeroLobbyToCharacterLoaded(ANeonLobbyCharacter TargetChar, const FNeonHeroLobby& Lobby)
	{
		if (TargetChar == nullptr) return;
		auto MeshComp = TargetChar.Mesh;
		if (MeshComp == nullptr) return;

		PauseMeshPauseAnims(MeshComp, true);
		ApplyLobbyBodySync(MeshComp, Lobby);
		ApplyLobbyAnimationSync(MeshComp, Lobby);
		ApplyLobbyHeadAndGroomSync(TargetChar, Lobby);
		PauseMeshPauseAnims(MeshComp, false);
	}

	private void RequestApplyLobbyAppearanceAsync(ANeonLobbyCharacter TargetChar, const FNeonHeroLobby& Lobby, int32 TargetHeroCfgID)
	{
		if (!IsValid(TargetChar)) return;

		// 若已有加载在途，则只保留最新一次请求。
		if (bLobbyAppearanceLoading)
		{
			bLobbyAppearanceQueued = true;
			LobbyAppearanceQueuedHeroCfgID = TargetHeroCfgID;
			LobbyAppearanceQueuedTargetChar = TargetChar;
			LobbyAppearanceQueuedLobby = Lobby;
			return;
		}

		StartApplyLobbyAppearanceAsync(TargetChar, Lobby, TargetHeroCfgID);
	}

	private void StartApplyLobbyAppearanceAsync(ANeonLobbyCharacter TargetChar, const FNeonHeroLobby& Lobby, int32 TargetHeroCfgID)
	{
		bLobbyAppearanceLoading = true;
		LobbyAppearancePendingCount = 0;
		LobbyAppearanceInFlightHeroCfgID = TargetHeroCfgID;
		LobbyAppearanceInFlightTargetChar = TargetChar;
		LobbyAppearanceInFlightLobby = Lobby;

		// Body
		if (!LobbyAppearanceInFlightLobby.BodySkeletalMeshAsset.IsNull() && LobbyAppearanceInFlightLobby.BodySkeletalMeshAsset.IsPending())
		{
			LobbyAppearancePendingCount++;
			LobbyAppearanceInFlightLobby.BodySkeletalMeshAsset.LoadAsync(FOnSoftObjectLoaded(this, n"OnLobbyAppearanceAssetLoaded"));
		}

		// Animation asset / class
		if (LobbyAppearanceInFlightLobby.AnimationMode == EAnimationMode::AnimationSingleNode)
		{
			if (!LobbyAppearanceInFlightLobby.AnimationAsset.IsNull() && LobbyAppearanceInFlightLobby.AnimationAsset.IsPending())
			{
				LobbyAppearancePendingCount++;
				LobbyAppearanceInFlightLobby.AnimationAsset.LoadAsync(FOnSoftObjectLoaded(this, n"OnLobbyAppearanceAssetLoaded"));
			}
		}
		else if (LobbyAppearanceInFlightLobby.AnimationMode == EAnimationMode::AnimationBlueprint)
		{
			if (!LobbyAppearanceInFlightLobby.AnimClass.IsNull() && LobbyAppearanceInFlightLobby.AnimClass.IsPending())
			{
				LobbyAppearancePendingCount++;
				LobbyAppearanceInFlightLobby.AnimClass.LoadAsync(FOnSoftClassLoaded(this, n"OnLobbyAppearanceClassLoaded"));
			}
		}

		// Head + grooms
		if (!LobbyAppearanceInFlightLobby.HeadSkeletalMeshAsset.IsNull() && LobbyAppearanceInFlightLobby.HeadSkeletalMeshAsset.IsPending())
		{
			LobbyAppearancePendingCount++;
			LobbyAppearanceInFlightLobby.HeadSkeletalMeshAsset.LoadAsync(FOnSoftObjectLoaded(this, n"OnLobbyAppearanceAssetLoaded"));
		}

		for (auto& Pairs : LobbyAppearanceInFlightLobby.HeadGroomMap)
		{
			FNeonHeroLobbyGroom LobbyGroom = Pairs.GetValue();
			if (!LobbyGroom.GroomAsset.IsNull() && LobbyGroom.GroomAsset.IsPending())
			{
				LobbyAppearancePendingCount++;
				LobbyGroom.GroomAsset.LoadAsync(FOnSoftObjectLoaded(this, n"OnLobbyAppearanceAssetLoaded"));
			}
			if (!LobbyGroom.BindingAsset.IsNull() && LobbyGroom.BindingAsset.IsPending())
			{
				LobbyAppearancePendingCount++;
				LobbyGroom.BindingAsset.LoadAsync(FOnSoftObjectLoaded(this, n"OnLobbyAppearanceAssetLoaded"));
			}
		}

		if (LobbyAppearancePendingCount <= 0)
		{
			FinishApplyLobbyAppearanceAsync();
		}
	}

	UFUNCTION()
	private void OnLobbyAppearanceAssetLoaded(UObject LoadedObject)
	{
		if (!bLobbyAppearanceLoading) return;
		if (LobbyAppearancePendingCount > 0) LobbyAppearancePendingCount--;
		if (LobbyAppearancePendingCount <= 0) FinishApplyLobbyAppearanceAsync();
	}

	UFUNCTION()
	private void OnLobbyAppearanceClassLoaded(UClass LoadedClass)
	{
		if (!bLobbyAppearanceLoading) return;
		if (LobbyAppearancePendingCount > 0) LobbyAppearancePendingCount--;
		if (LobbyAppearancePendingCount <= 0) FinishApplyLobbyAppearanceAsync();
	}

	private void FinishApplyLobbyAppearanceAsync()
	{
		if (!bLobbyAppearanceLoading) return;
		if (LobbyAppearancePendingCount > 0) return;
		bLobbyAppearanceLoading = false;

		if (bLobbyAppearanceQueued)
		{
			bLobbyAppearanceQueued = false;
			const int32 NextHeroCfgID = LobbyAppearanceQueuedHeroCfgID;
			auto NextChar = LobbyAppearanceQueuedTargetChar;
			FNeonHeroLobby NextLobby = LobbyAppearanceQueuedLobby;

			LobbyAppearanceQueuedHeroCfgID = -1;
			LobbyAppearanceQueuedTargetChar = nullptr;

			if (IsValid(NextChar) && NextHeroCfgID != -1 && NextHeroCfgID != LastAppliedLobbyHeroConfigID)
			{
				StartApplyLobbyAppearanceAsync(NextChar, NextLobby, NextHeroCfgID);
			}
		}
		else
		{
			if (UNeonClientSysMgr::Get().IsInLobbySceneNow() && IsValid(LobbyAppearanceInFlightTargetChar))
			{
				ApplyHeroLobbyToCharacterLoaded(LobbyAppearanceInFlightTargetChar, LobbyAppearanceInFlightLobby);
				LastAppliedLobbyHeroConfigID = LobbyAppearanceInFlightHeroCfgID;
			}
		}
	}

	private void QueueLobbyCharacterSpawn(const FNeonHeroLobby& Lobby, int32 TargetHeroCfgID)
	{
		bLobbyCharacterSpawnQueued = true;
		LobbyCharacterQueuedHeroCfgID = TargetHeroCfgID;
		LobbyCharacterQueuedLobby = Lobby;
	}

	UFUNCTION()
	private void OnLobbyCharacterClassLoaded(UClass LoadedClass)
	{
		bLobbyCharacterClassLoading = false;
		if (!UNeonClientSysMgr::Get().IsInLobbySceneNow()) return;
		if (!bLobbyCharacterSpawnQueued) return;

		bLobbyCharacterSpawnQueued = false;
		const int32 TargetHeroCfgID = LobbyCharacterQueuedHeroCfgID;
		FNeonHeroLobby Lobby = LobbyCharacterQueuedLobby;
		LobbyCharacterQueuedHeroCfgID = -1;

		auto PerformerChar = GetPerformerChar();
		if (!IsValid(PerformerChar))
		{
			UClass CharBpClass = LobbyCharacterBPClass.IsNull() ? nullptr : LobbyCharacterBPClass.Get();
			if (CharBpClass != nullptr)
			{
				PerformerChar = Cast<ANeonLobbyCharacter>(SpawnActor(CharBpClass, FVector(-226, -21, 108), FRotator::MakeFromEuler(FVector(0, 0, -169.3))));
			}
			else
			{
				Error("OnLobbyCharacterClassLoaded, LobbyCharacterBPClass is null");
				return;
			}
		}

		if (IsValid(PerformerChar))
		{
			PerformerChar.SetActorHiddenInGame(false);
			RequestApplyLobbyAppearanceAsync(PerformerChar, Lobby, TargetHeroCfgID);
		}
	}

	void ClearHeadGroomMap(ANeonLobbyCharacter TargetChar)
	{
		if (TargetChar == nullptr) return;

		// Prefer clearing by class to avoid remnants when switching heroes.
		TArray<UGroomComponent> GroomComponents = TargetChar.GetComponentsByClass(UGroomComponent);
		if (GroomComponents.Num() > 0)
		{
			for (auto GroomComponent : GroomComponents)
			{
				if (GroomComponent == nullptr) continue;
				GroomComponent.SetGroomAsset(nullptr);
				GroomComponent.SetBindingAsset(nullptr);
			}
			return;
		}

		// Fallback: clear known groom component names.
		for (const FString& Name : HeadGroomName)
		{
			auto GroomComponent = Cast<UGroomComponent>(TargetChar.GetComponentByName(Name));
			if (GroomComponent != nullptr)
			{
				GroomComponent.SetGroomAsset(nullptr);
				GroomComponent.SetBindingAsset(nullptr);
			}
		}
	}

	void CollectLobbyPaths(const FNeonHeroLobby& L, TArray<FSoftObjectPath>& Paths)
	{
		if (!L.BodySkeletalMeshAsset.IsNull())
			Paths.Add(L.BodySkeletalMeshAsset.ToSoftObjectPath());
		if (L.AnimationMode == EAnimationMode::AnimationSingleNode && !L.AnimationAsset.IsNull())
			Paths.Add(L.AnimationAsset.ToSoftObjectPath());
		if (L.AnimationMode == EAnimationMode::AnimationBlueprint && !L.AnimClass.IsNull())
			Paths.Add(L.AnimClass.ToSoftObjectPath());
		if (!L.HeadSkeletalMeshAsset.IsNull())
		{
			Paths.Add(L.HeadSkeletalMeshAsset.ToSoftObjectPath());
			for (auto& Pairs : L.HeadGroomMap)
			{
				FNeonHeroLobbyGroom LobbyGroom = Pairs.GetValue();
				if (!LobbyGroom.GroomAsset.IsNull())
					Paths.Add(LobbyGroom.GroomAsset.ToSoftObjectPath());
				if (!LobbyGroom.BindingAsset.IsNull())
					Paths.Add(LobbyGroom.BindingAsset.ToSoftObjectPath());
			}
		}
	}
// #endregion REGION Lobby角色外观应用相关

	bool UpdateOnRoleIndexChanged()
	{
		if(!UNeonClientSysMgr::Get().IsInLobbySceneNow()) return false;

		FNeonHeroConfig HeroCfg = GetCurHeroConfig();
		const int32 TargetHeroCfgID = CurHeroConfigID;
		auto PerformerChar = GetPerformerChar();
		bool bSpawnedNewChar = false;

		Log(f"UpdateOnRoleIndexChanged, index:{CurSelectRoleIDIndex},LOBBY_BP_PATH:{LOBBY_BP_PATH}");
		if (!IsValid(PerformerChar))
		{
			if (LobbyCharacterBPClass.IsNull())
				LobbyCharacterBPClass = TSoftClassPtr<ANeonLobbyCharacter>(FSoftObjectPath(LOBBY_BP_PATH));

			if (!LobbyCharacterBPClass.IsNull() && LobbyCharacterBPClass.IsPending())
			{
				QueueLobbyCharacterSpawn(HeroCfg.HeroLobby, TargetHeroCfgID);
				if (!bLobbyCharacterClassLoading)
				{
					bLobbyCharacterClassLoading = true;
					LobbyCharacterBPClass.LoadAsync(FOnSoftClassLoaded(this, n"OnLobbyCharacterClassLoaded"));
				}
				return true;
			}

			UClass CharBpClass = LobbyCharacterBPClass.IsNull() ? nullptr : LobbyCharacterBPClass.Get();
			if (CharBpClass != nullptr)
			{
				PerformerChar = Cast<ANeonLobbyCharacter>(SpawnActor(CharBpClass, FVector(-226, -21, 108), FRotator::MakeFromEuler(FVector(0, 0, -169.3))));
				bSpawnedNewChar = IsValid(PerformerChar);
			}
			else
			{
				Error(f"Can't get char bp by hero id:{HeroCfg.ID}");
			}
		}

		if(IsValid(PerformerChar))
		{
			PerformerChar.SetActorHiddenInGame(false);

			// 没有切换角色（且不是新生成的角色）时，不重复Apply，也不返回true。
			if (!bSpawnedNewChar && LastAppliedLobbyHeroConfigID == TargetHeroCfgID)
			{
				return false;
			}

			RequestApplyLobbyAppearanceAsync(PerformerChar, HeroCfg.HeroLobby, TargetHeroCfgID);
			return true;
		}

		return false;
	}

	private bool EquipWeapon()
	{
		auto PerformerChar = GetPerformerChar();

		if (IsValid(PerformerChar))
		{
			auto WeaponMesh = Neon::AddSTMeshToSocket(PerformerChar.Mesh, "itemR", 2201, n"SM_Shotgun_W201");
			FHitResult Result;
			WeaponMesh.SetRelativeRotation(FRotator(0, 0, -90), false, Result, false);
			return true;
		}
		else
		{
			Error("error:can't found character from world!");
		}
		return false;
	}


	// 切换角色按钮点击事件
	void OnChangeHeroButtonClicked(bool bLeft)
	{
		auto NewSelectIDIndex = CurSelectRoleIDIndex;
		if(bLeft)
		{
			NewSelectIDIndex = (CurSelectRoleIDIndex - 1 + _AllRoleCfgID.Num()) % _AllRoleCfgID.Num();
		}
		else
		{
			NewSelectIDIndex = (CurSelectRoleIDIndex + 1) % _AllRoleCfgID.Num();
		}

		if(NewSelectIDIndex != CurSelectRoleIDIndex)
		{
			auto NewHeroCfgID = _AllRoleCfgID[NewSelectIDIndex];

			Log(f"UNeonCharDataSubSystem, RequestC2SCharacterSelectMsg, NewRoleID:{NewHeroCfgID}");
			UC2SCharacterSelectMsgObject MsgObj = NewObject(nullptr, UC2SCharacterSelectMsgObject);
			MsgObj.SetCharacterConfigID(NewHeroCfgID);
			ClientGameUitls::SendPbMesgToGameServer(MsgObj);
		}		
	}

	// 选择指定角色（用于角色列表点击）
	void RequestSelectHeroByCfgID(int32 TargetHeroCfgID)
	{
		if (TargetHeroCfgID <= 0) return;
		if (TargetHeroCfgID == CurHeroConfigID) return;
		if (_AllRoleCfgID.FindIndex(TargetHeroCfgID) == -1) return;

		Log(f"UNeonCharDataSubSystem, RequestSelectHeroByCfgID, HeroCfgID:{TargetHeroCfgID}");
		UC2SCharacterSelectMsgObject MsgObj = NewObject(nullptr, UC2SCharacterSelectMsgObject);
		MsgObj.SetCharacterConfigID(TargetHeroCfgID);
		ClientGameUitls::SendPbMesgToGameServer(MsgObj);
	}


}