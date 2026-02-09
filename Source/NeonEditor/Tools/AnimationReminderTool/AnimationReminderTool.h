#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"
#include "Widgets/Notifications/SNotificationList.h"

/**
 * 动画长度变化监测工具（监听Reimport事件）
 */
class NEONEDITOR_API FAnimationReminderTool
{
public:
	FAnimationReminderTool();
	~FAnimationReminderTool();

	void Initialize();
	void Shutdown();

	bool IsInitialized() const { return bIsInitialized; }

private:
	bool bIsInitialized = false;

	/** 委托句柄 */
	FDelegateHandle PreReimportDelegateHandle;
	FDelegateHandle PostReimportDelegateHandle;

	/** 动画信息缓存结构 */
	struct FAnimationLengthInfo
	{
		float Length;  // 秒数
		int32 Frames;  // 帧数
	};

	/** 重新导入期间的长度缓存 <ObjectPath, AnimInfo> */
	TMap<FSoftObjectPath, FAnimationLengthInfo> ReimportLengthCache;

	/** 当前通知的弱指针 */
	TWeakPtr<SNotificationItem> CurrentNotificationPtr;

	/** 注册Reimport回调 */
	void RegisterReimportCallbacks();

	/** Reimport 事件回调 */
	void OnAssetPreReimport(UObject* InObject);
	void OnAssetPostReimport(UObject* InObject, bool bSuccess);

	/** 显示长度变化警告 */
	void ShowLengthChangeWarning(const FString& AnimName, const FSoftObjectPath& AnimPath, int32 OldFrames, int32 NewFrames, float OldLength, float NewLength);
};



