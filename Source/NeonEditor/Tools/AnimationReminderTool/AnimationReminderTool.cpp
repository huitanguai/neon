#include "AnimationReminderTool.h"

#include "EditorReimportHandler.h"
#include "Animation/AnimSequence.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "NeonEditor.h"
#include "Editor.h"
#include "TimerManager.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "AssetRegistry/AssetData.h"

FAnimationReminderTool::FAnimationReminderTool()
{
	bIsInitialized = false;
}

FAnimationReminderTool::~FAnimationReminderTool()
{
	Shutdown();
}

void FAnimationReminderTool::Initialize()
{
	if (bIsInitialized)
	{
		return;
	}

	// 延迟注册回调，确保系统完全初始化
	if (GEditor)
	{
		GEditor->GetTimerManager()->SetTimerForNextTick([this]()
		{
			RegisterReimportCallbacks();
		});
	}
	else
	{
		RegisterReimportCallbacks();
	}

	bIsInitialized = true;
	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationReminderTool] Initialized"));
}

void FAnimationReminderTool::RegisterReimportCallbacks()
{
	if (bIsInitialized)
	{
		return;
	}
	// 检查 FReimportManager 是否可用
	if (!FReimportManager::Instance())
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[FAnimationReminderTool] FReimportManager not available"));
		return;
	}

	// 清理已有的绑定
	if (PreReimportDelegateHandle.IsValid())
	{
		FReimportManager::Instance()->OnPreReimport().Remove(PreReimportDelegateHandle);
	}
	if (PostReimportDelegateHandle.IsValid())
	{
		FReimportManager::Instance()->OnPostReimport().Remove(PostReimportDelegateHandle);
	}

	// 绑定Reimport事件
	PreReimportDelegateHandle = FReimportManager::Instance()->OnPreReimport().AddRaw(this, &FAnimationReminderTool::OnAssetPreReimport);
	PostReimportDelegateHandle = FReimportManager::Instance()->OnPostReimport().AddRaw(this, &FAnimationReminderTool::OnAssetPostReimport);

	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationReminderTool] Reimport callbacks registered"));
}

void FAnimationReminderTool::Shutdown()
{
	if (!bIsInitialized)
	{
		return;
	}

	bIsInitialized = false;

	// 解绑事件
	if (FReimportManager::Instance())
	{
		if (PreReimportDelegateHandle.IsValid())
		{
			FReimportManager::Instance()->OnPreReimport().Remove(PreReimportDelegateHandle);
			PreReimportDelegateHandle.Reset();
		}
		if (PostReimportDelegateHandle.IsValid())
		{
			FReimportManager::Instance()->OnPostReimport().Remove(PostReimportDelegateHandle);
			PostReimportDelegateHandle.Reset();
		}
	}

	ReimportLengthCache.Empty();
	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationReminderTool] Shutdown completed"));
}

void FAnimationReminderTool::OnAssetPreReimport(UObject* InObject)
{
	if (!bIsInitialized)
	{
		return;
	}

	// 只处理动画序列
	UAnimSequence* AnimSequence = Cast<UAnimSequence>(InObject);
	if (!AnimSequence)
	{
		return;
	}

	// 获取稳定的对象路径作为缓存键
	const FSoftObjectPath ObjectPath(AnimSequence);

	// 记录重新导入前的长度和帧数
	FAnimationLengthInfo Info;
	Info.Length = AnimSequence->GetPlayLength();
	Info.Frames = AnimSequence->GetNumberOfSampledKeys();  // 正确的获取帧数方法

	ReimportLengthCache.Add(ObjectPath, Info);

	UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationReminderTool] Pre-reimport: %s (%.3f sec, %d frames)"),
		*AnimSequence->GetName(), Info.Length, Info.Frames);
}

void FAnimationReminderTool::OnAssetPostReimport(UObject* InObject, bool bSuccess)
{
	if (!bIsInitialized || !bSuccess)
	{
		return;
	}

	// 只处理动画序列
	UAnimSequence* AnimSequence = Cast<UAnimSequence>(InObject);
	if (!AnimSequence)
	{
		return;
	}

	// 获取对象路径
	const FSoftObjectPath ObjectPath(AnimSequence);

	// 查找旧的动画信息
	const FAnimationLengthInfo* OldInfoPtr = ReimportLengthCache.Find(ObjectPath);
	if (!OldInfoPtr)
	{
		// 没有记录旧信息（可能是首次导入）
		UE_LOG(LogNeonEditor, Log, TEXT("[FAnimationReminderTool] No pre-reimport record for: %s (first import?)"),
			*AnimSequence->GetName());
		return;
	}

	// 获取新的长度和帧数
	const FAnimationLengthInfo OldInfo = *OldInfoPtr;
	const int32 NewFrames = AnimSequence->GetNumberOfSampledKeys();  // 正确的获取帧数方法
	const float NewLength = AnimSequence->GetPlayLength();

	constexpr float Tolerance = 0.01f;

	// 检测帧数变化（主要判断条件）
	if (OldInfo.Frames != NewFrames)
	{
		UE_LOG(LogNeonEditor, Warning, TEXT("[FAnimationReminderTool] Frame count changed: %s (%d -> %d frames)"),
			*AnimSequence->GetName(), OldInfo.Frames, NewFrames);

		ShowLengthChangeWarning(AnimSequence->GetName(), ObjectPath, OldInfo.Frames, NewFrames, OldInfo.Length, NewLength);
	}
	// 如果帧数相同，再检查秒数是否变化（作为辅助检测）
	else if (FMath::Abs(NewLength - OldInfo.Length) > Tolerance)
	{
		UE_LOG(LogNeonEditor, Warning, TEXT("[FAnimationReminderTool] Length changed (same frames): %s (%.2f -> %.2f sec)"),
			*AnimSequence->GetName(), OldInfo.Length, NewLength);

		ShowLengthChangeWarning(AnimSequence->GetName(), ObjectPath, OldInfo.Frames, NewFrames, OldInfo.Length, NewLength);
	}

	// 立即清除缓存（避免内存泄漏）
	ReimportLengthCache.Remove(ObjectPath);
}

void FAnimationReminderTool::ShowLengthChangeWarning(const FString& AnimName, const FSoftObjectPath& AnimPath, int32 OldFrames, int32 NewFrames, float OldLength, float NewLength)
{
	const int32 FrameDiff = FMath::Abs(NewFrames - OldFrames);

	// 创建通知信息 - 不包含动画名称，用 Hyperlink 代替
	FNotificationInfo Info(FText::FromString(FString::Printf(
		TEXT("⚠️ 动画长度变化警告\n\n")
		TEXT("原始帧数: %d 帧 → 新的帧数: %d 帧 (差异 %d)\n")
		TEXT("⚠️ 请联系TA程序处理!"),
		OldFrames,
		NewFrames,
		FrameDiff
	)));

	// 关闭已有通知
	TSharedPtr<SNotificationItem> ExistingNotification = CurrentNotificationPtr.Pin();
	if (ExistingNotification.IsValid())
	{
		ExistingNotification->ExpireAndFadeout();
	}

	// 添加关闭按钮
	Info.ButtonDetails.Add(FNotificationButtonInfo(
		FText::FromString(TEXT("知道了")),
		FText(),
		FSimpleDelegate::CreateLambda([this]()
		{
			TSharedPtr<SNotificationItem> Notification = CurrentNotificationPtr.Pin();
			if (Notification.IsValid())
			{
				Notification->SetCompletionState(SNotificationItem::CS_Success);
				Notification->ExpireAndFadeout();
			}
		}),
		SNotificationItem::CS_None
	));

	// 设置通知样式
	//未实现按钮 后面实现
	Info.bFireAndForget = true;  //需要手动关闭
	Info.bUseLargeFont = false;
	Info.bUseThrobber = false;
	Info.bUseSuccessFailIcons = false;
	// Info.Image = FAppStyle::GetBrush(TEXT("NotificationList.WarningIcon"));
	Info.FadeInDuration = 0.5f;
	Info.FadeOutDuration = 0.5f;
	Info.ExpireDuration = 5.0f;   //通知持续时间 

	// 显示通知并保存引用
	CurrentNotificationPtr = FSlateNotificationManager::Get().AddNotification(Info);
	if (TSharedPtr<SNotificationItem> NotificationItem = CurrentNotificationPtr.Pin())
	{
		NotificationItem->SetCompletionState(SNotificationItem::CS_Pending);

		// 添加 Hyperlink 用于跳转到资源
		NotificationItem->SetHyperlink(
			FSimpleDelegate::CreateLambda([AnimPath]()
			{
				// 跳转到资源
				if (AnimPath.IsValid())
				{
					UObject* Asset = AnimPath.TryLoad();
					if (Asset)
					{
						TArray<UObject*> Assets;
						Assets.Add(Asset);
						GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAssets(Assets);
					}
				}
			}),
			FText::FromString(FString::Printf(TEXT("动画名称: %s"), *AnimName))
		);
	}
}