// AnimTimelineTrack_Montage.h
#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"    
#include "UObject/WeakObjectPtrTemplates.h"

class UAnimMontage;

/**
 * 一个非常轻量的“蒙太奇轨道”数据结构
 * 不继承任何引擎私有基类，只是帮你存：哪个 Montage、起始时间、结束时间
 */
class FAnimTimelineTrack_Montage
{
public:
	FAnimTimelineTrack_Montage();

	/** 绑定要显示的蒙太奇 */
	void SetMontage(UAnimMontage* InMontage);

	/** 获取绑定的蒙太奇 */
	UAnimMontage* GetMontage() const { return Montage.Get(); }

	/** 设置这条轨道在时间轴上的范围（秒） */
	void SetTimeRange(float InStartTime, float InEndTime);

	float GetStartTime() const { return TrackStartTime; }
	float GetEndTime()   const { return TrackEndTime; }
	float GetLength()    const { return TrackEndTime - TrackStartTime; }

	/** 简单平移整条轨道（比如拖拽时用） */
	void Offset(float DeltaTime);

private:
	/** 这里用弱指针，避免编辑器里资产被删导致悬空 */
	TWeakObjectPtr<UAnimMontage> Montage;

	/** 这条轨道在“全局时间轴”中的起止时间（秒） */
	float TrackStartTime = 0.f;
	float TrackEndTime   = 0.f;
};
