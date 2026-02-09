#include "CameraPostProcessPlayerFall.h"

#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "UMGExtCore/GameMainWndMgr.h"

void UCameraPostProcessPlayerFall::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);
}

int32 UCameraPostProcessPlayerFall::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	if (!IsHas)
	{
		UGameMainWndMgr* WndMgr = UGameMainWndMgr::GetInst(this);
		if (IsValid(WndMgr))
		{
			WndMgr->ShowWndAsync(FallDamageHudName);
		}
	}
	CumeTime = 0.0f;
	IsHas = true;
	return 1;
}

void UCameraPostProcessPlayerFall::EndCameraPostProcess()
{
	IsHas = false;

	UGameMainWndMgr* WndMgr = UGameMainWndMgr::GetInst(this);
	if (IsValid(WndMgr))
	{
		WndMgr->HideWnd(FallDamageHudName);
	}
	CumeTime = 0.0f;
}

void UCameraPostProcessPlayerFall::Tick(float DeltaTime)
{
	if (!IsHas)
	{
		return;
	}

	if ((PostProcessTime >= 0 && CumeTime >= PostProcessTime))
	{
		EndCameraPostProcess();
		return;
	}
	// 累计时间
	CumeTime += DeltaTime;
}

void UCameraPostProcessPlayerFall::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CumeTime = 0.0f;
	IsHas = false;
	UGameMainWndMgr* WndMgr = UGameMainWndMgr::GetInst(this);
	if (IsValid(WndMgr))
	{
		WndMgr->HideWnd(FallDamageHudName);
	}
}