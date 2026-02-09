enum EFuncEnum
{
    None,
	TaskMgr_GMSetTaskDone,
    TaskMgr_GMSetTaskTargetDone,
    TaskMgr_GMResetCurTask,
    TaskMgr_GMDoneAllTask,

    GMMgr_SetRepeatChatMsgNum,              //设置重复聊天消息数量

    GMMgr_GetCharacterInvincibility,        //无敌
    GMMgr_SetCharacterInvincibility,        //无敌
    GMMgr_GetaddBagItemInput,
    GMMgr_GMaddBagItem,
    GMMgr_AddTaskBag,
    GMMgr_RegisterPlayerInputKey,
    GMMgr_UnRegisterPlayerInputKey,
    GMMgr_CallMonster,
    GMMgr_GetUnlimitEnergy,                 //无限精力
    GMMgr_GMUnlimitEnergy,                  //无限精力
    
    GMMgr_GetGlobalShootWeaponUnlimitBullet,      //全局无限子弹
    GMMgr_GMGlobalShootWeaponUnlimitBullet,       //全局无限子弹
    GMMgr_GetPersonalShootWeaponUnlimitBullet,      //单人无限子弹
    GMMgr_GMPersonalShootWeaponUnlimitBullet,       //单人无限子弹
    GMMgr_GMOpenWeaponDebugPanel,           //打开武器调试绘制
    GMMgr_GetGlobalShootWeaponUnlimitSpareBullet, //全局无限备弹
    GMMgr_GMGlobalShootWeaponUnlimitSpareBullet,  //全局无限备弹
    GMMgr_GetPersonalShootWeaponUnlimitSpareBullet, //单人无限备弹
    GMMgr_GMPersonalShootWeaponUnlimitSpareBullet,  //单人无限备弹
    GMMgr_GMToggleCrossHairPredictLogic,
    GMMgr_GMToggleCrossHairNoAimSpecialLogic,
    GMMgr_GetUnlimitSkillItemCost,          //无限技能道具
    GMMgr_GMUnlimitSkillItemCost,           //无限技能道具
    GMMgr_GetWeaponHolsterAnim,             //收枪动画
    GMMgr_SetWeaponHolsterAnim,             //收枪动画
    GMMgr_GetWeaponSpawnEffect,             //武器生成特效
    GMMgr_SetWeaponSpawnEffect,             //武器生成特效
    GMMgr_GetSlideEnabled,                  //滑铲功能
    GMMgr_SetSlideEnabled,                  //滑铲功能

    GMMgr_ResetSkillCooldown,               //重置技能CD
    GMMgr_ChangeHeroID,                     //切换角色技能组
    GMMgr_AddUltimateCharges,               //增加战略大招使用次数
    GMMgr_GetCooldownState,                 //获取技能冷却模式
    GMMgr_EnableInfiniteCooldownAndCharges, //技能无限CD
    GMMgr_SwitchReplaceSkill,               //选择替换技能
    GMMgr_GetPassiveSkillStatus,            //获取被动技能启闭状态
    GMMgr_TogglePassiveSkill,               //启用或禁用被动技能

    GMMgr_SwitchQuality,
    GMMgr_SwitchDefaultQuality,
    GMMgr_GetTopDownMode,                   //TopDown模式
    GMMgr_SetTopDownMode,                   //TopDown模式
    GMMgr_SetAutoSkipCG,                    //自动跳过CG
    GMMgr_GetAutoSkipCG,                    //自动跳过CG
    GMMgr_GetDLSS,                          //启用DLSS
    GMMgr_GetDLSSG,                         //启用DLSSG
    GMMgr_SetDLSS,                          //启用DLSS
    GMMgr_SetDLSSG,                         //启用DLSSG
    GMMgr_GetFSR,                           //是否启用FSR
    GMMgr_GetFSRG,                          //是否启用FSR帧生成
    GMMgr_SetFSR,                           //启用FSR
    GMMgr_SetFSRG,                          //启用FSR帧生成
    GMMgr_GetXeSS,                          //是否启用XESS
    GMMgr_GetXeFG,                          //是否启用XESS帧生成
    GMMgr_SetXeSS,                          //启用XESS
    GMMgr_SetXeFG,                          //启用XESS帧生成    
    GMMgr_ShowWeatherController,            //显示天气控制器
    GMMgr_GetNeonAIDebugUIPanelVisibility,  //开关AIDebug面板
    GMMgr_SetNeonAIDebugUIPanelVisibility,  //开关AIDebug面板
    GMMgr_GetNeonAIEnableSpawn,             //获取AI生成状态
    GMMgr_SetNeonAIEnableSpawn,             //是否开启AI生成
    GMMgr_GetNeonAIEnableHatredSelection,   //获取AI仇恨选择状态
    GMMgr_SetNeonAIEnableHatredSelection,   //是否开启AI仇恨选择
    GMMgr_GetNeonAIEnableLogic,             //获取AI逻辑状态
    GMMgr_SetNeonAIEnableLogic,             //是否开启AI逻辑
    GMMgr_SetNeonAISpawnMaxNum,             //设置AI生成最大数目
    GMMgr_SetSprintMode,                    //冲刺模式
    GMMgr_GetSprintMode,                    //冲刺模式
    GMMgr_GMButtonVisible,                  //GM入口按钮显隐
    GMMgr_MainUIVisible,                    //主UI显隐
    GMMgr_ImproveMonsterLogPriority,         //提高怪物日志优先级

	GMMgr_SetScreenPercentage20,
	GMMgr_SetScreenPercentage60,
	GMMgr_SetScreenPercentage75,
	GMMgr_SetScreenPercentage100,
	
	GMMgr_SetTranslucencyScreenPercentage60,
	GMMgr_SetTranslucencyScreenPercentage70,
	GMMgr_SetTranslucencyScreenPercentage80,
	GMMgr_SetTranslucencyScreenPercentage100,

	GMMgr_LocalDS,                             //本地拉起DS
	GMMgr_SetPIERunDS,                         //用PIE运行DS
    GMMgr_ReportCharacterInfo,              //上报角色信息
    GMMgr_QuitMatch,                      //退出当前对局，返回大厅

    GMMgr_ST_GetTaskList,
    GMMgr_ST_SetTaskDone,
    GMMgr_ST_SetTaskTargetDone,
    GMMgr_ST_ResetCurTask,
    GMMgr_ST_DoneAllTask,
    GMMgr_KillSelf,                  //自杀
    GMMgr_ST_TPTaskPOI,

    GMMgr_Weather_EffectSpawn,
    GMMgr_MapSystem_HigtLightAllPOI, //点亮所有POI
};


struct FTabInfo
{
    UPROPERTY()
    int32 TabIndex = -1;

    UPROPERTY()
    FString TabName = "";

    UPROPERTY()
    TArray<FSubTabInfo> ItemList;

    FTabInfo(int32 InTabIndex, FString InTabName, TArray<FSubTabInfo> InItemList)
    {
        TabIndex = InTabIndex;
        TabName = InTabName;
        ItemList = InItemList;
    }
}

struct FSubTabInfo_Item
{
    UPROPERTY()
    FString NameStr = "";

    // UPROPERTY()
    // int32 Type = 1;

    //蓝图样式
    UPROPERTY()
    TSubclassOf<UUserWidget> BpPath;

    UPROPERTY()
    FString ToolTip = "";

    // UPROPERTY()
    // EFuncEnum InputFuc;

    // UPROPERTY()
    // EFuncEnum DoFuc;

    UPROPERTY()
    FName InputFuncName;

    UPROPERTY()
    FName DoFuncName;

    FSubTabInfo_Item(FString InNameStr, TSubclassOf<UUserWidget> InBpPath, FString InToolTip, EFuncEnum InInputFuc, EFuncEnum InDoFunc)
    {
        NameStr = InNameStr;
        BpPath = InBpPath;
        ToolTip = InToolTip;
        // InputFuc = InInputFuc;
        // DoFuc = InDoFunc;
    }
}

struct FSubTabInfo
{
    UPROPERTY()
    int32 TabIndex = -1;

    UPROPERTY()
    int32 SubTabIndex = -1;

    UPROPERTY()
    FString TabName = "";

    UPROPERTY()
    TArray<FSubTabInfo_Item> ItemList;

    FSubTabInfo(int32 InTabIndex, int32 InSubTabIndex, FString InTabName, TArray<FSubTabInfo_Item> InItemList)
    {
        TabIndex = InTabIndex;
        SubTabIndex = InSubTabIndex;
        TabName = InTabName;
        ItemList = InItemList;
    }
}