// Fill out your copyright notice in the Description page of Project Settings.

#include "PostProcess/PostProcessMaterialsData.h"

FPostProcessMissionInfo::FPostProcessMissionInfo(const FPostProcessMaterialsData& Data, const int32 Priority)
	: Priority(Priority)
{
	Material = Data.Material;
	WeightMode = Data.WeightMode;
	bRepeatable = Data.bRepeatable;
	bInterruptible = Data.bInterruptible;
	Times = Data.Times;
	Weights = Data.Weights;
	Curve = Data.Curve;
	DynamicChangeValues = Data.DynamicChangeValues;
}

FPostProcessMissionInfo FPostProcessMissionInfo::GenerateMissionInfo(UDataTable* DataTable, FName RowName)
{
	const TArray<FName> RowNames = DataTable->GetRowNames();
	int32 Index = 0;
	for (int32 i = 0; i < RowNames.Num(); i++)
	{
		if (RowName == RowNames[i])
		{
			Index = i;
			break;
		}
	}
	return FPostProcessMissionInfo(*DataTable->FindRow<FPostProcessMaterialsData>(RowName, TEXT("")), Index + 1);
}