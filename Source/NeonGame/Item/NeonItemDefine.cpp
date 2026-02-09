// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonItemDefine.h"


TAutoConsoleVariable<int32> CvarnUnlimitSkillItemCost(
	TEXT("Item.UnlimitSkillItemCost"), 
	0, 
	TEXT("无限技能道具消耗 关:0:开: > 0"),
	EConsoleVariableFlags::ECVF_Default
);
