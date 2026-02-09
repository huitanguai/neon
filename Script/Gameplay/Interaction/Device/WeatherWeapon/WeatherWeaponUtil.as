namespace WeatherWeaponUtil
{
//#region REGION 天气权限卡
    const int32 PermissionCard = 50504000;//天气权限卡
    
    /**检查背包是否有天气武器卡 */
    bool CheckHasPermissionCard()
    {
        APlayerState PlayerState = BagUtil::GetLyraPlayerState();
		if (!IsValid(PlayerState)) return false;
			
        ULyraInventoryManagerComponent IMC=  PlayerState.GetComponentByClass(ULyraInventoryManagerComponent);
	    if (!IsValid(IMC)) return false;
		
        int32 CardCount = IMC.GetTotalItemCountByConfigID(PermissionCard);
        
        return CardCount > 0 ;
    }

    /**消耗天气卡 */
    bool ConsumePermissionCard()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            return BackpackComponent.ConsumeItemsByConfigID(PermissionCard, 1, EInventoryChangeReason::Task);
        }

        return false;
    }
//#endregion REGION 天气权限卡

//#region REGION 天气码
    const int32 WeatherCodeNum = 4;         //一个天气码由多少个插槽码组成
    const int32 SocketCodeBitNum = 4;       //每个插槽码占用的位数
    const int32 SocketPinTypeNum = 2;       //插销类型数量（0 ~ SocketPinTypeNum-1）

    /** 获取索引对应偏移量 */
    int32 GetSocketCodeOffsetByIndex(const int32& InIndex)
    {
        return InIndex * SocketCodeBitNum;
    }

    /** 生成一个天气码 */
    uint64 GenerateWeatherCode()
    {
        uint64 Res = 0;

        for (int32 i = 0; i < WeatherCodeNum; ++i)
        {
            // 随机SocketCode值
            const int64 RandomVal = Math::RandRange(0, SocketPinTypeNum - 1);

            // 获取SocketCode偏移量
            const int32 BitOffset = GetSocketCodeOffsetByIndex(i);

            // 将SocketCode的值左移到正确的位置，合到天气码中
            // 当前只用到底16位【...1000 0000 1000 1000】
            Res |= (RandomVal << BitOffset);
        }

        return Res;
    }

    /** 生成InCount个独一无二的天气码 */
    TArray<uint64> GenerateUniqueWeatherCodes(FString InDebugStr, const int32& InCount)
    {
        TArray<uint64> OutWeatherCodes = TArray<uint64>();
        int32 TryCount = 0;
        const int32 MaxTryCount = InCount * 10;//防止死循环
        while (OutWeatherCodes.Num() < InCount && TryCount < MaxTryCount)
        {
            uint64 NewWeatherCode = GenerateWeatherCode();
            OutWeatherCodes.AddUnique(NewWeatherCode);
            ++TryCount;
        }
        PrintWeatherCodes(InDebugStr, OutWeatherCodes);
        return OutWeatherCodes;
    }

    /** 天气码转化为二进制字符串 */
    FString WeatherCodeToBinaryString(uint64 InValue)
    {   
        FString BinaryString;
        BinaryString.Reserve(79);

        for (int32 i = 63; i >= 0; --i)
        {
            // 第i位是 0/1
            const uint64 Mask = uint64(1) << i;
            BinaryString += (InValue & Mask > 0) ? "1" : "0";

            // 每SocketCodeBitNum位加个空格
            if (i % SocketCodeBitNum == 0 && i > 0)
            {
                BinaryString += " ";
            }
        }

        return BinaryString;
    }

    /** 打印一组天气码到日志 */
    void PrintWeatherCodes(FString InDebugStr, const TArray<uint64>& InCodes)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"---------------------------{InDebugStr}-------------------------");
        for(uint64 WeatherCode : InCodes)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{InDebugStr} WeatherCode:{WeatherCode} [{WeatherWeaponUtil::WeatherCodeToBinaryString(WeatherCode)}]");
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"---------------------------{InDebugStr}-------------------------");
    }

    /** 检查天气码是否存在 */
    bool IsHasWeatherCode(const TArray<uint64>& InCodes, uint64 InCode)
    {
        return InCodes.Contains(InCode);
    }

    /** 获取一组插座组合成的天气码 */
    uint64 GetWeatherBySocketActors(TArray<TWeakObjectPtr<AWeatherSocketInteractDevice_AS>> InActors)
    {
        TArray<FWeatherSocketData> SocketDatas;
        for(auto& SocketDevice : InActors)
        {
            if(SocketDevice.IsValid())
                SocketDatas.Add(SocketDevice.Get().SocketData);
            else
                SocketDatas.Add(FWeatherSocketData());
        }
        return GetWeatherBySocketDatas(SocketDatas);
    }

    uint64 GetWeatherBySocketDatas(const TArray<FWeatherSocketData>& InSocketDatas)
    {
        uint64 Res = 0;
        for(int32 i = 0; i < InSocketDatas.Num(); i++)
        {
            const int32 BitOffset = GetSocketCodeOffsetByIndex(i);
            int32 PinType = InSocketDatas[i].GetPinType();
            if(PinType >= 0)
                Res |= (PinType << BitOffset);
            else
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"WeatherWeaponUtil::GetWeatherBySocketDatas Error PinType:{PinType}");
        }
        return Res;
    }

    /** 
    *   获取一个天气码的检测结果
    *   逐槽判断：InCurrentCode 的每个插槽码是否与 InActiveWeatherCodes 对应插槽匹配
    *   匹配返回 true，否则 false
    */
    TArray<bool> CheckResultByWeatherCode(const uint64& InActiveWeatherCodes, const uint64& InCurrentCode)
    {
        TArray<bool> Res;
        Res.Reserve(WeatherCodeNum);

        // 每个插槽占 SocketCodeBitNum 位
        const uint64 SlotMask = (1 << SocketCodeBitNum) - 1;

        for (int32 i = 0; i < WeatherCodeNum; ++i)
        {
            const int32 BitOffset = GetSocketCodeOffsetByIndex(i);

            const uint64 ActiveSlot  = (InActiveWeatherCodes >> BitOffset) & SlotMask;
            const uint64 CurrentSlot = (InCurrentCode        >> BitOffset) & SlotMask;

            Res.Add(ActiveSlot == CurrentSlot);
        }

        return Res;
    }

    /** 天气码按插槽拆成数组：每个元素是对应插槽的 PinType 值 */
    TArray<int32> SplitWeatherCodeToArray(const uint64 InWeatherCode)
    {
        TArray<int32> Out;
        Out.Reserve(WeatherCodeNum);

        // 每个插槽占 SocketCodeBitNum 位
        const uint64 SlotMask = (uint64(1) << SocketCodeBitNum) - 1;

        for (int32 i = 0; i < WeatherCodeNum; ++i)
        {
            const int32 BitOffset = GetSocketCodeOffsetByIndex(i);
            const uint64 SlotValue = (InWeatherCode >> BitOffset) & SlotMask;
            Out.Add(int32(SlotValue));
        }

        return Out;
    }

    /** 获取本地化的天气码文本 */
    FText GetWeatherCodeText(const uint64 InWeatherCode, TMap<int32, FSocketPinTypeDesc> InTypeToDescDic)
    {
        TArray<int32> PinTypes = SplitWeatherCodeToArray(InWeatherCode);

        FString CodeStr = "";
        for(const int32& PinType : PinTypes)
        {
            if(InTypeToDescDic.Contains(PinType))
                CodeStr += NeonL10N::GetCodeText(InTypeToDescDic[PinType].TextKey);
        }
        return Text::Conv_StringToText(CodeStr);
    }
//#endregion REGION 天气码

//#region REGION 插销
    /** 获取指定玩家拾取的插销（服务器，没有拾取返回nullptr） */
    AWeatherPin_PickItem GetPlayerHasPin(int64 InPlayerUID, FVector InOrigin, int32 InSocketPinActorID)
    {
        TArray<AActor> AllActorList = TaskUtil_ST::GetNearLocationActorList(InOrigin, InSocketPinActorID, UPickItemMgr::Get().ActorDistance);
        APickItemBase HasItem = UPickItemMgr::Get().PlayerHasPickItem(AllActorList, InPlayerUID);
        AWeatherPin_PickItem SocketPinItem = IsValid(HasItem) ? Cast<AWeatherPin_PickItem>(HasItem) : nullptr;
        return SocketPinItem;
    }
//#endregion REGION 插销

}
