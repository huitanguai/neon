// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonCharacterAnimDataAsset.h"

FNeonCharacterAnimMotionData* UNeonCharacterAnimMotionDataAsset::GetNeonCharacterMotionData(int CharacterType)
{
	if (NenoCharacterAnimMotionDatas.Num() > 0)
	{
		return &NenoCharacterAnimMotionDatas[0];
	}
	return nullptr;
}
