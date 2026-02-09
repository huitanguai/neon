event void FCommonUIDataChangedEvent_int32_int32(int32 IntMoneyType, int32 CurMoneyCnt);

enum EUIDataEventType
{
	eMainPlayerMoneyChanged,
}

class UUIDataObserveSystem : UScriptSystemBase
{
	private FCommonUIDataChangedEvent_int32_int32 _OnMainplayerMoneyDataChanged; // 玩家金币发生变化

	private TArray<EUIDataEventType> _AllPendingNotityType; // 此帧内所有的需要Notify的type。

	UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
		SetEnableTick(true);
	}

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		_OnMainplayerMoneyDataChanged.Clear();
	}

	UFUNCTION(BlueprintOverride)
	private void OnTick(float DeltaTimeSec)
	{
		if(_AllPendingNotityType.Num() > 0)
		{
			for(auto NotifyType : _AllPendingNotityType)
			{
				_DoNotity(NotifyType);
			}
			_AllPendingNotityType.Empty();
		}
	}

	// 注册对某个类型的事件的监听。注意：1，注册时会立即回调一次；2，注意回调函数的签名;
	void AddListenerWithDataType(EUIDataEventType eEventType, UObject ListenerObj, const FName& CallBackUFuncName)
	{
		if(!IsValid(ListenerObj))
		{
			Error("UUIDataObserveSystem.RegisterObserveUIDataChangeEvent, ListenerObj is invalid!!!");
			return;
		}
		if(eEventType == EUIDataEventType::eMainPlayerMoneyChanged)
		{
			auto CommonMoneyCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
			auto bSuccCallback = NeonCallUFunc::CallObjectFunction_int32_int32(ListenerObj, CallBackUFuncName, int32(EMoneyType::Common), CommonMoneyCount); // Reg时立即回调一次
			if(bSuccCallback)
			{
				_OnMainplayerMoneyDataChanged.AddUFunction(ListenerObj, CallBackUFuncName);
			}
			else
			{
				Error(f"UUIDataObserveSystem.RegisterObserveUIDataChangeEvent,EventType:{eEventType}, 注册监听失败: 请检查对象有效性及回调函数签名！");
			}
		}
		else
		{
			// todo: 按需添加类型
			Error(f"UUIDataObserveSystem.RegisterObserveUIDataChangeEvent,暂时未受支持的EventType:{eEventType}, 需要程序补充对应的处理逻辑");
		}
	}

	// 取消对某个类型事件的监听。
	void RemoveListenerWithDataType(EUIDataEventType eEventType, UObject ListenerObj)
	{
		if(eEventType == EUIDataEventType::eMainPlayerMoneyChanged)
		{
			_OnMainplayerMoneyDataChanged.UnbindObject(ListenerObj);
		}
		else
		{
			// todo: 按需添加类型
			Error(f"UUIDataObserveSystem.CancelObserveUIDataChangeEvent,暂时未受支持的EventType:{eEventType}, 需要程序补充对应的处理逻辑");
		}
	}

	// 标记某个类型的Data已经发生变更。暂时先暂存起来，在帧尾OnTick时统一执行Notify。
	void MarkUIDataIsChanged(EUIDataEventType eEventType)
	{
		_AllPendingNotityType.AddUnique(eEventType);
	}

	private void _DoNotity(EUIDataEventType eEventType)
	{
		if(eEventType == EUIDataEventType::eMainPlayerMoneyChanged)
		{
			auto CommonMoneyCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
			_OnMainplayerMoneyDataChanged.Broadcast(int32(EMoneyType::Common), CommonMoneyCount);
		}
		else
		{
			Error(f"UUIDataObserveSystem._DoNotity,暂时未受支持的EventType:{eEventType}, 需要程序补充对应的处理逻辑");
		}
	}


	/*
	// 单元测试代码
	UFUNCTION()
	private void TestF()
	{
		Warning(f"call TestF");
	}

	UFUNCTION()
	private void TestF_byte(uint8 P1)
	{
		Warning(f"call TestF_byte:{P1}");
	}

	UFUNCTION()
	private void TestF_bool(bool&in P1)
	{
		Warning(f"call TestF_bool:{P1}");
	}

	UFUNCTION()
	private void TestF_Int(const int32&out P1)
	{
		Warning(f"call TestF_Int:{P1}");
	}

	UFUNCTION()
	private void TestF_Int64(int64 P1)
	{
		Warning(f"call TestF_Int64:{P1}");
	}

	UFUNCTION()
	private void TestF_Float(float32 P1)
	{
		Warning(f"call TestF_Float:{P1}");
	}

	UFUNCTION()
	private void TestF_Double(float64&in P1)
	{
		Warning(f"call TestF_Double:{P1}");
	}

	UFUNCTION()
	private void TestF_String(FString&out P1)
	{
		Warning(f"call TestF_String:{P1}");
		P1 = "ZZZZZZZZZ";
	}

	UFUNCTION()
	private void TestF_Name(const FName&in P1)
	{
		Warning(f"call TestF_Name:{P1.ToString()}");
	}

	UFUNCTION()
	private void TestF_Text(const FText& P1)
	{
		Warning(f"call TestF_Text:{P1.ToString()}");
	}

	UFUNCTION()
	private void TestF_Int_Int(int32 P1, const int32& P2)
	{
		Warning(f"call TestF_Int_Int:{P1}, {P2}");
	}

	UFUNCTION()
	private void TestF_Str_Str(const FString& P1, const FString& P2)
	{
		Warning(f"call TestF_Str_Str:{P1}, {P2}");
	}

	UFUNCTION()
	private void TestF_int_int_int32(const int32& P1, const int32& P2, const int32& P3)
	{
		Warning(f"call TestF_int_int_int32:{P1}, {P2}, {P3}");
		auto GameInst = Gameplay::GetGameInstance();
	}

	UFUNCTION()
	private void TestF_bool_int_FString(const bool& P1, const int32& P2, const FString& P3)
	{
		Warning(f"call TestF_bool_int_FString:{P1}, {P2}, {P3}");
	}

	UFUNCTION()
	private void TestF_int_int_int32_int(const int32& P1, const int32& P2, const int32& P3, const int32& P4)
	{
		Warning(f"call TestF_int_int_int32_int:{P1}, {P2}, {P3}, {P4}");
	}

	void TestCallUFunctionFromObject()
	{
		NeonCallUFunc::CallObjectFunction(this, n"TestF");

		NeonCallUFunc::CallObjectFunction_uint8(this, n"TestF_byte", 255);
		NeonCallUFunc::CallObjectFunction_bool(this, n"TestF_bool", true);
		NeonCallUFunc::CallObjectFunction_int32(this, n"TestF_Int", 123456789);
		NeonCallUFunc::CallObjectFunction_int64(this, n"TestF_Int64", 123456789987654321);
		NeonCallUFunc::CallObjectFunction_float(this, n"TestF_Float", 123456.87654321f);
		NeonCallUFunc::CallObjectFunction_double(this, n"TestF_Double", 1234567899876543234.87654321);
		NeonCallUFunc::CallObjectFunction_FString(this, n"TestF_String", "abcdefg");
		NeonCallUFunc::CallObjectFunction_FName(this, n"TestF_Name", n"abcdefg-name");
		NeonCallUFunc::CallObjectFunction_FText(this, n"TestF_Text", FText::FromString("abcdefg-text"));

		NeonCallUFunc::CallObjectFunction_int32_int32(this, n"TestF_Int_Int", 123456789, 987654321);
		NeonCallUFunc::CallObjectFunction_FString_FString(this, n"TestF_Str_Str", "123", "321");

		NeonCallUFunc::CallObjectFunction_int32_int32_int32(this, n"TestF_int_int_int32", 123, 132, 321);
		NeonCallUFunc::CallObjectFunction_bool_int32_FString(this, n"TestF_bool_int_FString", false, 456, "789");

		NeonCallUFunc::CallObjectFunction_int32_int32_int32_int32(this, n"TestF_int_int_int32_int", 1, 2, 3, 4);

		// 异常测试
		NeonCallUFunc::CallObjectFunction(this, n"TestFFFFFF");						// 函数名错误
		NeonCallUFunc::CallObjectFunction_int32(this, n"TestF_Int_Int", 54);		// 少传参数
		NeonCallUFunc::CallObjectFunction_int32_int32(this, n"TestF_Int", 12, 34); // 多传参数
		NeonCallUFunc::CallObjectFunction_int32(this, n"TestF_byte", 987654321);	// 参数类型不匹配
		NeonCallUFunc::CallObjectFunction_FString(nullptr, n"TestF_Name", "abcdefg"); // 对象非法
	}
	*/
}