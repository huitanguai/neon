// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Subsystems/WorldSubsystem.h"
#include "System/GameBIStatReportSubSystem.h"
#include "NeonDataReportSubsystem.generated.h"

// 统计数据的唯一标识结构
USTRUCT()
struct FStatIdentifier
{
	GENERATED_BODY()

	UPROPERTY()
	FString PlayerID;

	UPROPERTY()
	FString ModuleName;

	bool operator==(const FStatIdentifier& Other) const
	{
		return PlayerID == Other.PlayerID && 
			   ModuleName == Other.ModuleName;
	}

	friend uint32 GetTypeHash(const FStatIdentifier& ID)
	{
		uint32 Hash = 0;
		Hash = HashCombine(Hash, GetTypeHash(ID.PlayerID));
		Hash = HashCombine(Hash, GetTypeHash(ID.ModuleName));
		return Hash;
	}
};

// 单条统计数据结构
USTRUCT()
struct FStatData
{
    GENERATED_BODY()

	// 存储 JSON 对象
	TSharedPtr<FJsonObject> JsonValue;

	UPROPERTY()
	FDateTime LastUpdateTime;

	FStatData()
	{
		JsonValue = MakeShareable(new FJsonObject());
		LastUpdateTime = FDateTime::MinValue();
	}
};


/**
 * 
 */
UCLASS()
class  UNeonDataReportSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
    
	// 更新单条统计数据
	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void UpdateStat(const FString& PlayerID, const FString& ModuleName, const FString& FieldKey, const FString& FieldValue);
    
	// 批量更新统计数据
	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void UpdateStats(const FString& PlayerID, const FString& ModuleName, const TMap<FString, FString>& Stats);
    
	// 获取统计数据
	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	bool GetStat(const FString& PlayerID, const FString& ModuleName, const FString& Key, FString& OutValue);
    
	// 自动保存到文件
	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void AutoSaveToFile();

	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void WeaponBattleDetailReport(EBIDataType DataType,int64 PlayerUID,UBILogFlowObject* LogFlow);

	// 游戏结束时保存并清空记录
	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void SaveAndClearStats();
private:
	// 存储所有统计记录 (标识符 -> 数据)
	TMap<FStatIdentifier, FStatData> StatsMap;

	FTimerHandle AutoSaveTimerHandle;
    
	void SaveToFile(bool bClearRecords);
	FString GetSavePath(bool bClearRecords) const;
};
