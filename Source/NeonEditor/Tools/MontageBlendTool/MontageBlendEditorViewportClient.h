#pragma once

#include "CoreMinimal.h"
#include "EditorViewportClient.h"
#include "CoreMinimal.h"
#include "EditorViewportClient.h"
#include "AdvancedPreviewScene.h"
#include "Animation/AnimInstance.h"
class FPreviewScene;
class USkeletalMeshComponent;
class UAnimMontage;
class UAnimBlueprint;

struct FMBERuntimeClip
{
	TWeakObjectPtr<UAnimMontage> Montage;
	float StartTime = 0.f;     // 全局时间轴：秒
	float Duration  = 0.f;     // 片段长度：秒（默认 Montage->GetPlayLength）
	float PlayRate  = 1.f;     // 每个片段独立速率
	FName SlotName  = NAME_None; // 调试字段：真正能否走该 Slot 取决于 Montage 资产本身是否包含该 Slot
	bool  bEnabled  = true;
};

class FMontageBlendEditorViewportClient : public FEditorViewportClient
{
public:
	FMontageBlendEditorViewportClient(
		FPreviewScene* InPreviewScene,
		const TSharedRef<SEditorViewport>& InEditorViewportWidget
	);

	// 初始化预览 SkeletalMesh + AnimBP + Montage
	void InitializePreviewContent();
	
	// void SetPreviewMontage(UAnimMontage* InMontage);    // ✅ 新增，用于外部换蒙太奇
	virtual void Tick(float DeltaSeconds) override;
	virtual void Draw(FViewport* InViewport, FCanvas* Canvas) override;

	// --- SETPOSITION 为核心驱动模式 ---
	float GetPreviewMontageLength() const;
	// float GetPreviewMontagePosition() const;
	void  SetPreviewMontagePositionSeconds(float Seconds);

	// 由 Tool 把所有 Clip 的数据同步进来
	void SetRuntimeClips(const TArray<FMBERuntimeClip>& InClips);

	// 由 Tool 每帧 / 拖 Slider 时调用，用一个“全局时间”驱动所有蒙太奇
	// void ApplyTimelineAtTime(float GlobalTimeSeconds);

	bool bTimelinePlaying = false;
	void SetTimelinePlaying(bool bInPlaying) { bTimelinePlaying = bInPlaying; }


	void  SetIsPlaying(bool bInPlaying);
	bool  IsPlaying() const { return bPlaying; }

	void  SetPreviewTimeSeconds(float InSeconds); // 全局时间轴
	float GetPreviewTimeSeconds() const { return CurrentTimeSeconds; }
	
	void SetPreviewMontage(UAnimMontage* InMontage);


private:
	// ======== 内部：多 clip 播放/评估 ========
	// void EnsurePreviewMeshAndAnimInstance();
	void ApplyTimelineAtTime(float GlobalTimeSeconds, bool bForceEvaluatePose);
	void EnsureMontageInstancePlaying(UAnimInstance* AnimInstance, UAnimMontage* Montage);
	void ForceEvaluatePoseThisFrame(); // 关键：Scrub 后立即对齐 pose
	
private:
	FAdvancedPreviewScene* AdvancedScene = nullptr;
	FPreviewScene*         PreviewScene  = nullptr;

	UPROPERTY()
	USkeletalMeshComponent* PreviewMeshComponent = nullptr;

	UPROPERTY()
	UAnimMontage* CurrentPreviewMontage = nullptr; // 兼容你旧逻辑

	TArray<FMBERuntimeClip> RuntimeClips;

	// 时间轴
	float CurrentTimeSeconds = 0.f;
	float TotalRangeSeconds  = 1.f;

	// 播放控制
	bool  bPlaying = false;
	bool  bLoop    = true;

	// 播放积累
	double Accumulated = 0.0;
private:
	// FPreviewScene* PreviewScene = nullptr;
	// USkeletalMeshComponent* PreviewMeshComponent = nullptr;
	//
	// UAnimMontage* CurrentPreviewMontage = nullptr;
	//
	// TArray<FRuntimeMontageClip> RuntimeClips;
public:
	/** 设置预览网格体 */
	void SetPreviewMesh(USkeletalMesh* NewMesh);
    
	/** 获取预览网格体名称 */
	FString GetPreviewMeshName() const;

};

