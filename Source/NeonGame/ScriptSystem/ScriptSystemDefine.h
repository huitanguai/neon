#pragma once

#include "CoreMinimal.h"


#include "ScriptSystemDefine.generated.h"

// 定义需要在C++中访问的ScriptSystem的类型，方便C++代码中ScriptSystemMgr中根据此类型查找到对应的Sys实例
// 有C++类型的ScriptSystem才需要在此处定义类型，纯as类型的则不需要。
UENUM(Blueprintable)
enum class EScriptSysType : uint8
{
	// 默认的匿名类型，不参与索引。
	eNone, 
	
	eClientOnlineSys,
	eConnectSys,
	eLoginSys,
	ePbHelperSys,
	
	eDsLogicSys,
	eInteractDeviceSys,
	e3DModelShowSys,
};



