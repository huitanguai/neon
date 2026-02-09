// AnimTimelineTrack_Montage.cpp

#include "AnimTimelineTrack_Montage.h"
#include "Animation/AnimMontage.h"

FAnimTimelineTrack_Montage::FAnimTimelineTrack_Montage()
	: TrackStartTime(0.f)
	, TrackEndTime(0.f)
{
}

void FAnimTimelineTrack_Montage::SetMontage(UAnimMontage* InMontage)
{
	Montage = InMontage;

	if (InMontage)
	{
		// 默认轨道范围就用 0 ~ 播放长度
		TrackStartTime = 0.f;
		TrackEndTime   = InMontage->GetPlayLength();
	}
	else
	{
		TrackStartTime = TrackEndTime = 0.f;
	}
}

void FAnimTimelineTrack_Montage::SetTimeRange(float InStartTime, float InEndTime)
{
	TrackStartTime = InStartTime;
	TrackEndTime   = FMath::Max(InEndTime, InStartTime);
}

void FAnimTimelineTrack_Montage::Offset(float DeltaTime)
{
	TrackStartTime += DeltaTime;
	TrackEndTime   += DeltaTime;
}
