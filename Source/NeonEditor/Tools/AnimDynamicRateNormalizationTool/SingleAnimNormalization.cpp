// 本文件实现了单个动画序列的缩放速率归一化处理

#include "SingleAnimNormalization.h"
#include "Animation/AnimSequence.h"
#include "Library/VAT_Library.h"
#include "Library/VAT_Curve.h"
#include "AnimPose.h"
#include "NeonEditor.h"

// 传入单个动画序列
bool USingleAnimNormalization::NormalizeDynamicRate(UAnimSequence* theAnimSequence)
{
	// 获取动画内是否有DynamicRate曲线
	const FName dynamicCurveName = FName("dynamicrate");
	bool bIsHaveDynamicRateCurve = theAnimSequence->HasCurveData(dynamicCurveName, true);
	if (!bIsHaveDynamicRateCurve)
	{
		return true;  // 如果没有曲线，则不需要处理
	}  // 如果有这条曲线，则进行归一化处理
	
	UAnimSequenceBase* AnimSequence = theAnimSequence;
	// 计算原始帧对应的新时间
	float SourceFrameTime = UVAT_Library::GetFrameTime(AnimSequence);  // 获取动画一帧的时间
	float SourceAnimLength = theAnimSequence->GetPlayLength();  // 获取动画总长度
	int32 SourceAnimFrames = UVAT_Library::GetNumberOfFrames(theAnimSequence);  // 获取动画的帧数
	float SourceFPS = 1.f / SourceFrameTime;  // 计算FPS
	// 以1秒60 FPS为例 参数如下
	// SourceFrameTime: 0.016667, SourceAnimLength: 1.0, SourceAnimFrames: 30.0, SourceFPS: 30.0

	
	TArray<float> SourceTimes; // 存储所有帧对应的旧时间
	TArray<float> TargetTimes; // 存储所有帧对应的新时间
	float SourceTime = 0.f;
	float TargetTime = 0.f;
	SourceTimes.Add(SourceTime); // 提前积分，第一帧的新时间为0
	TargetTimes.Add(TargetTime); // 提前积分，第一帧的新时间为0
	for (int32 SourceFrameIndex = 0; SourceFrameIndex < SourceAnimFrames; SourceFrameIndex++)
	{
		// 遍历每一帧的DynamicRate值，储存该帧的新时间
		float DynamicRate = theAnimSequence->EvaluateCurveData(dynamicCurveName, SourceFrameIndex / SourceFPS);  // 获取当前帧的DynamicRate值
		if (SourceFrameIndex == SourceAnimFrames - 1)
		{
			float dynamicTime = SourceAnimLength - SourceTime;
			SourceTime += dynamicTime;  // 时间积分
			TargetTime += dynamicTime / DynamicRate;  // 时间积分
		}
		else
		{
			SourceTime += SourceFrameTime;  // 时间积分
			TargetTime += SourceFrameTime / DynamicRate;  // 时间积分
		}
		SourceTimes.Add(SourceTime); // 提前积分，第一帧的新时间为0
		TargetTimes.Add(TargetTime); // 提前积分，第一帧的新时间为0
	}
	


	// 通过遍历原动画所有帧数，获取到帧对应的缩放倍率，从而计算出新倍率的时间，最后一帧单独计算
	// 如第一帧得出的时间为0.016667，但实际上这是第二帧开始的时间，所以时间总长度为1.0，时间有31个，FPS为30.0
	// 则DynamicRate曲线为0.5时，一帧时间为0.016667 / 0.5 = 0.033334，总长度为1 * 0.5 = 0.5
	// 当DynamicRate曲线为2.0时，一帧时间为0.016667 / 2.0 = 0.008333，总长度为1 * 2.0 = 2.0
	

	// 拿Anim Notify，计算新notify时间
	TArray<FAnimNotifyTrack> NotifyTracks = theAnimSequence->AnimNotifyTracks;
	TArray<TTuple<FAnimNotifyEvent*, float, float>> AllNotifyStEdTimes;
	for (int32 TrackIndex = 0; TrackIndex < NotifyTracks.Num(); TrackIndex++)
	{
		FAnimNotifyTrack* Track = &NotifyTracks[TrackIndex];
		TArray<FAnimNotifyEvent*> notifies = Track->Notifies;
		for (FAnimNotifyEvent* notifyEvent : notifies)
		{		
			float triggerSourceTime = notifyEvent->GetTime();  // 拿notify的时间
			float triggerTargetTime;
			bool hasStartTime = false;
			float triggerSourceEndTime = triggerSourceTime + notifyEvent->Duration;
			float triggerTargetEndTime;
			bool hasEndTime = false;
			//通过遍历旧帧获取notify对应的新时间
			for (int32 SourceTimeIndex = 0; SourceTimeIndex < SourceTimes.Num(); SourceTimeIndex++)
			{
				if (TargetTimes.IsValidIndex(SourceTimeIndex + 1))  // 如果有下一帧Pose的话
				{
					const float fSourceTime = SourceTimes[SourceTimeIndex];  // 计算原始帧的时间
					const float fTargetTime = TargetTimes[SourceTimeIndex];  // 映射后的时间
					const float fSourceNextTime = SourceTimes[SourceTimeIndex + 1];  // 计算下一帧Pose的时间
					const float fTargetNextTime = TargetTimes[SourceTimeIndex + 1];  //映射后下一帧Pose的时间
					// 如果triggerTime 在两个data time之间，取pose
					if (FMath::IsWithinInclusive(triggerSourceTime, fSourceTime, fSourceNextTime) and triggerSourceTime != fSourceNextTime)
					{
						// 拿两个Pose的Blend值
						const float theBlendWeight = (triggerSourceTime - fSourceTime) / (fSourceNextTime - fSourceTime);
						triggerTargetTime = FMath::Lerp(fTargetTime, fTargetNextTime, theBlendWeight);
						hasStartTime = true;
					}
					if (FMath::IsWithinInclusive(triggerSourceEndTime, fSourceTime, fSourceNextTime) and triggerSourceTime != fSourceNextTime)
					{
						// 拿两个Pose的Blend值
						const float theBlendWeight = (triggerSourceEndTime - fSourceTime) / (fSourceNextTime - fSourceTime);
						triggerTargetEndTime = FMath::Lerp(fTargetTime, fTargetNextTime, theBlendWeight);
						hasEndTime = true;
					}
				}
			}
			if (hasStartTime and hasEndTime)
			{
				TTuple<FAnimNotifyEvent*, float, float> notifyStEdTime(notifyEvent, triggerTargetTime, triggerTargetEndTime);
				AllNotifyStEdTimes.Add(notifyStEdTime);
			}
		}
	}
	// 用旧时间的id匹配映射之后的id

	
	// 拿取动画资产的原始轨迹数据
	IAnimationDataModel* SourceAnimDataModel = theAnimSequence->GetDataModel();
	if (!SourceAnimDataModel)
	{
		return false;
	}

	TArray<FName> boneTrackNames;  // 存储所有骨骼轨迹的名称
	TArray<FRawAnimSequenceTrack> SourceAnimationData;  // 存储所有骨骼轨迹的原始数据

	// 遍历每一个骨骼轨迹
	SourceAnimDataModel->GetBoneTrackNames(boneTrackNames);  // 获取所有骨骼轨迹的名称
	for (const FName& boneTrackName : boneTrackNames)
	{
		TArray<FTransform> boneTrackSourceTransforms; // 骨骼变换
		SourceAnimDataModel->GetBoneTrackTransforms(boneTrackName, boneTrackSourceTransforms);

		FRawAnimSequenceTrack theRawTrack = FRawAnimSequenceTrack();
		for (const FTransform& theBoneTransform : boneTrackSourceTransforms)
		{
			theRawTrack.PosKeys.Add(FVector3f(theBoneTransform.GetLocation()));
			theRawTrack.RotKeys.Add(FQuat4f(theBoneTransform.GetRotation()));
			theRawTrack.ScaleKeys.Add(FVector3f(theBoneTransform.GetScale3D()));
		}
		SourceAnimationData.Add(theRawTrack);
	}
	// 检查骨骼轨迹名称与数据是否匹配
	if (boneTrackNames.Num() != SourceAnimationData.Num())
	{
		return false;  // 如果名称与数据不匹配，则返回失败
	}


	// 拿所有除了DynamicRate曲线以外的轨迹
	TArray<struct FFloatCurve> theFloatCurves = SourceAnimDataModel->GetFloatCurves();
	theFloatCurves.RemoveAll([](const FFloatCurve& theFloatCurve) { return theFloatCurve.GetName() == "dynamicrate"; });

	// 遍历帧数拿每条曲线的数值
	TArray<FName> CurveTrackNames;
	TArray<TArray<float>> theCurvesFloatValue;
	for (const FFloatCurve& theFloatCurve : theFloatCurves)
	{
		TArray<float> theFloatValues;
		for (float fSourceTime : SourceTimes)
		{
			float theFloatValue = theFloatCurve.Evaluate(fSourceTime);  // 获取当前时间的Float值
			theFloatValues.Add(theFloatValue);
		}
		CurveTrackNames.Add(theFloatCurve.GetName());
		theCurvesFloatValue.Add(theFloatValues);
	}

	
	// 拿所有Transform曲线
	TArray<struct FTransformCurve> theTransformCurves = SourceAnimDataModel->GetTransformCurves();

	// 遍历帧数拿每条曲线的数值
	TArray<FName> TransCurveTrackNames;
	TArray<TArray<FTransform>> theTransCurvesValue;
	for (const FTransformCurve& theTransformCurve : theTransformCurves)  // 遍历所有Transform曲线
	{
		TArray<float> theSourceKeyTimes;
		TArray<FTransform> theSourceTransformKeyValues;
		theTransformCurve.GetKeys(theSourceKeyTimes, theSourceTransformKeyValues);
		
		TArray<FTransform> theSourceTransformValues;
		for (float fSourceTime : SourceTimes)
		{
			FTransform theTransformValue;
			for (int32 KeyTimeIndex = 0; KeyTimeIndex < theSourceKeyTimes.Num(); KeyTimeIndex++)
			{
			if (theSourceKeyTimes.IsValidIndex(KeyTimeIndex + 1))  // 如果有下一帧Pose的话
			{
				if (FMath::IsWithinInclusive(fSourceTime, theSourceKeyTimes[KeyTimeIndex], theSourceKeyTimes[KeyTimeIndex + 1]) and fSourceTime != theSourceKeyTimes[KeyTimeIndex + 1])
				{
					const float theBlendWeight = (fSourceTime - theSourceKeyTimes[KeyTimeIndex]) / (theSourceKeyTimes[KeyTimeIndex + 1] - theSourceKeyTimes[KeyTimeIndex]);
					theTransformValue.Blend(theSourceTransformKeyValues[KeyTimeIndex], theSourceTransformKeyValues[KeyTimeIndex + 1], theBlendWeight);
				}
			}
			else
			{
				theTransformValue = theTransformCurve.Evaluate(fSourceTime, 1);
			}
			}
			theSourceTransformValues.Add(theTransformValue);
		}
		TransCurveTrackNames.Add(theTransformCurve.GetName());
		theTransCurvesValue.Add(theSourceTransformValues);
	}
	
	// 改动画长度
	int32 newFrames = FMath::RoundToInt(TargetTime * SourceFPS);
	theAnimSequence->GetController().ResizeInFrames(FFrameNumber(newFrames), FFrameNumber(0), FFrameNumber(newFrames), false);

	
	// 修改骨骼Pose
	for (int32 boneTrackIndex = 0; boneTrackIndex < boneTrackNames.Num(); boneTrackIndex++)
	{
		const FRawAnimSequenceTrack& theSourceBoneRawTrack = SourceAnimationData[boneTrackIndex];
		FRawAnimSequenceTrack theNewBoneTrackData;
		// 遍历新长度的帧
		for (int32 newFrameIndex = 0; newFrameIndex <= newFrames; newFrameIndex++)
		{
			const float newPlayTime = newFrameIndex == newFrames  // 新的播放时间
			? TargetTime : FMath::Clamp(newFrameIndex * SourceFrameTime, 0.f, TargetTime);
			
			// 查找Pose，尝试插值
			for (int32 SourcePoseIndex = 0; SourcePoseIndex < SourceTimes.Num(); SourcePoseIndex++)
			{
				// 拿旧帧的数据
				const float fTargetTime = TargetTimes[SourcePoseIndex];  // 拿映射帧的时间
				FTransform SourcePoseTransform = FTransform();
				if (theSourceBoneRawTrack.PosKeys.IsValidIndex(SourcePoseIndex))
				{
					SourcePoseTransform.SetTranslation(FVector(theSourceBoneRawTrack.PosKeys[SourcePoseIndex]));
				}
				if (theSourceBoneRawTrack.RotKeys.IsValidIndex(SourcePoseIndex))
				{
					SourcePoseTransform.SetRotation(FQuat(theSourceBoneRawTrack.RotKeys[SourcePoseIndex]));
				}
				if (theSourceBoneRawTrack.ScaleKeys.IsValidIndex(SourcePoseIndex))
				{
					SourcePoseTransform.SetScale3D(FVector(theSourceBoneRawTrack.ScaleKeys[SourcePoseIndex]));
				}
				FTransform NewPoseTransform = SourcePoseTransform;
				if (TargetTimes.IsValidIndex(SourcePoseIndex + 1))  // 如果有下一帧Pose的话
				{
					const float fTargetNextTime = TargetTimes[SourcePoseIndex + 1];  // 下一帧Pose的时间
					// 如果play time 在两个data time之间，取pose 
					if (FMath::IsWithinInclusive(newPlayTime, fTargetTime, fTargetNextTime) and newPlayTime != fTargetNextTime)
					{
						
						FTransform SourcePoseNextTransform = FTransform();
						if (theSourceBoneRawTrack.PosKeys.IsValidIndex(SourcePoseIndex))
						{
							SourcePoseNextTransform.SetTranslation(FVector(theSourceBoneRawTrack.PosKeys[SourcePoseIndex + 1]));
						}
						if (theSourceBoneRawTrack.RotKeys.IsValidIndex(SourcePoseIndex))
						{
							SourcePoseNextTransform.SetRotation(FQuat(theSourceBoneRawTrack.RotKeys[SourcePoseIndex + 1]));
						}
						if (theSourceBoneRawTrack.ScaleKeys.IsValidIndex(SourcePoseIndex))
						{
							SourcePoseNextTransform.SetScale3D(FVector(theSourceBoneRawTrack.ScaleKeys[SourcePoseIndex + 1]));
						}
						// 拿两个Pose的Blend值
						const float theBlendWeight = (newPlayTime - fTargetTime) / (fTargetNextTime - fTargetTime);
						NewPoseTransform.Blend(SourcePoseTransform, SourcePoseNextTransform, theBlendWeight);
					}
					else
					{
						continue;
					}
				}
				else if (newPlayTime < fTargetTime)
				{
					continue;
				}
				theNewBoneTrackData.PosKeys.Add(FVector3f(NewPoseTransform.GetTranslation()));
				theNewBoneTrackData.RotKeys.Add(FQuat4f(NewPoseTransform.GetRotation()));
				theNewBoneTrackData.ScaleKeys.Add(FVector3f(NewPoseTransform.GetScale3D()));
			}
		}
		UVAT_Library::SetBoneTrackData(theAnimSequence, boneTrackNames[boneTrackIndex], &theNewBoneTrackData);
	}

	// 遍历修改曲线数据
	for (int32 curveIndex = 0; curveIndex < CurveTrackNames.Num(); curveIndex++)
	{
		FName curveName = CurveTrackNames[curveIndex];
		TArray<FRichCurveKey> NewCurveKeys;
		// 遍历新长度的帧
		for (int32 newFrameIndex = 0; newFrameIndex <= newFrames; newFrameIndex++)
		{
			const float newPlayTime = newFrameIndex / SourceFPS;  // 新的播放时间

			// 查找浮点值，尝试插值
			for (int32 SourceValueIndex = 0; SourceValueIndex < theCurvesFloatValue[curveIndex].Num(); SourceValueIndex++)
			{
				// 拿旧帧的数据
				if (TargetTimes.IsValidIndex(SourceValueIndex + 1))  // 如果有下一帧Pose的话
				{
					const float SourceValueTargetTime = TargetTimes[SourceValueIndex];  // 拿原始帧的时间
					const float SourceValueNextTargetTime = TargetTimes[SourceValueIndex + 1];  // 下一帧Pose的时间
					// 如果play time 在两个data time之间，取pose 
					if (FMath::IsWithinInclusive(newPlayTime, SourceValueTargetTime, SourceValueNextTargetTime) and newPlayTime != SourceValueNextTargetTime)
					{
						const float SourceCurveValue = theCurvesFloatValue[curveIndex][SourceValueIndex];
						const float SourcePoseNextCurveValue = theCurvesFloatValue[curveIndex][SourceValueIndex + 1];
						// 拿两个Pose的Blend值
						float NewValue = 0.f;
						const float theBlendWeight = (newPlayTime - SourceValueTargetTime) / (SourceValueNextTargetTime - SourceValueTargetTime);
						NewValue = FMath::Lerp(SourceCurveValue, SourcePoseNextCurveValue, theBlendWeight);

						NewCurveKeys.Add(FRichCurveKey(newPlayTime, NewValue));
					}
				}
			}
		}
		UVAT_Curve::AddFloatCurveKeys(theAnimSequence, curveName, NewCurveKeys);
	}
	
	// 遍历修改Transform曲线数据
	for (int32 curveIndex = 0; curveIndex < TransCurveTrackNames.Num(); curveIndex++)
	{
		TArray<FTransform> NewCurveKeys;
		// 遍历新长度的帧
		for (int32 newFrameIndex = 0; newFrameIndex <= newFrames; newFrameIndex++)
		{
			const float newPlayTime = newFrameIndex / SourceFPS;  // 新的播放时间

			// 查找时间值，尝试插值
			for (int32 SourceValueIndex = 0; SourceValueIndex < theTransCurvesValue[curveIndex].Num(); SourceValueIndex++)
			{
				const float SourceValueTargetTime = TargetTimes[SourceValueIndex];  // 拿原始帧的时间
				const FTransform SourceCurveValue = theTransCurvesValue[curveIndex][SourceValueIndex];
				FTransform NewTransform = SourceCurveValue;
				// 拿旧帧的数据
				if (TargetTimes.IsValidIndex(SourceValueIndex + 1))  // 如果有下一帧Pose的话
				{
					const float SourceValueNextTargetTime = TargetTimes[SourceValueIndex + 1];  // 下一帧Pose的时间
					// 如果play time 在两个data time之间，取pose 
					if (FMath::IsWithinInclusive(newPlayTime, SourceValueTargetTime, SourceValueNextTargetTime) and newPlayTime != SourceValueNextTargetTime)
					{
						const FTransform SourcePoseNextCurveValue = theTransCurvesValue[curveIndex][SourceValueIndex + 1];
						// 拿两个Pose的Blend值
						const float theBlendWeight = (newPlayTime - SourceValueTargetTime) / (SourceValueNextTargetTime - SourceValueTargetTime);
						NewTransform.Blend(SourceCurveValue, SourcePoseNextCurveValue, theBlendWeight);
					}
				}
				NewCurveKeys.Add(NewTransform);
			}
		}
		for (int32 i = 0; i < TargetTimes.Num(); i++)
		{
			theAnimSequence->AddKeyToSequence(TargetTimes[i], TransCurveTrackNames[curveIndex], NewCurveKeys[i]);
		}
	}
	
	
	// 遍历修改Notify
	//for (int32 notifyIndex = 0; notifyIndex < AllNotifyStEdTimes.Num(); notifyIndex++)
	for (TTuple<FAnimNotifyEvent*, float, float> notifyStEdTime : AllNotifyStEdTimes)
	{
		FAnimNotifyEvent* notify = notifyStEdTime.Get<0>();
		float notifyNewStartTime = notifyStEdTime.Get<1>();
		float notifyNewEndTime = notifyStEdTime.Get<2>();
		EAnimEventTriggerOffsets::Type OffsetType = AnimSequence->CalculateOffsetForNotify(notify->GetTime());
		notify->SetTime(notifyNewStartTime);
		notify->SetDuration(notifyNewEndTime - notifyNewStartTime);
		notify->RefreshTriggerOffset(OffsetType);
		if (notify->GetDuration() > 0.0f)
		{
			notify->RefreshEndTriggerOffset(AnimSequence->CalculateOffsetForNotify(notify->GetTime() + notify->GetDuration()));
		}
	}
	
	// 删掉dynamicRate曲线
	const ERawCurveTrackTypes CurveType = ERawCurveTrackTypes::RCT_Float;
	if (CurveType != ERawCurveTrackTypes::RCT_MAX)
	checkf(AnimSequence != nullptr, TEXT("Invalid Animation Sequence ptr"));
	
	IAnimationDataController& Controller = AnimSequence->GetController();
	const FAnimationCurveIdentifier CurveId(dynamicCurveName, CurveType);
	Controller.RemoveCurve(CurveId);
	
	// 将资产标记为脏
	theAnimSequence->RefreshCacheData();
	if (!theAnimSequence->MarkPackageDirty())
	{
		return false;
	}
	return true;
}
