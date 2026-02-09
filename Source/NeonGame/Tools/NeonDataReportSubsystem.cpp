// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonDataReportSubsystem.h"
#include "JsonObjectConverter.h"
#include "TimerManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameModes/LyraGameState.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFileManager.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"

bool UNeonDataReportSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		// 只在服务器上创建
		return World->GetNetMode() != NM_Client;
	}
	return false;
}

void UNeonDataReportSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 设置自动保存定时器
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AutoSaveTimerHandle,
			this,
			&UNeonDataReportSubsystem::AutoSaveToFile,
			600.0f, // 10分钟自动保存
			true
		);
	}
	// if (UGameInstance* GI = GetWorld()->GetGameInstance())
	// {
	// 	if (UGameBIStatReportSubSystem* BISubsystem = GI->GetSubsystem<UGameBIStatReportSubSystem>())
	// 	{
	//
	// 		BISubsystem->OnCollectGameEndBIData.AddDynamic(this, &UNeonDataReportSubsystem::WeaponBattleDetailReport);
	// 	}
	// }
}

void UNeonDataReportSubsystem::Deinitialize()
{
	SaveAndClearStats();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoSaveTimerHandle);
	}
	// if (UGameInstance* GI = GetWorld()->GetGameInstance())
	// {
	// 	if (UGameBIStatReportSubSystem* BISubsystem = GI->GetSubsystem<UGameBIStatReportSubSystem>())
	// 	{
	//
	// 		BISubsystem->OnCollectGameEndBIData.RemoveDynamic(this, &UNeonDataReportSubsystem::WeaponBattleDetailReport);
	// 	}
	// }
	Super::Deinitialize();
}

void UNeonDataReportSubsystem::UpdateStat(const FString& PlayerID, const FString& ModuleName, const FString& FieldKey,
	const FString& FieldValue)
{
	FStatIdentifier Identifier;
	Identifier.PlayerID = PlayerID;
	Identifier.ModuleName = ModuleName;

	FStatData& StatData = StatsMap.FindOrAdd(Identifier);

	// 1. 确保 Json 对象已初始化
	if (!StatData.JsonValue.IsValid())
	{
		StatData.JsonValue = MakeShareable(new FJsonObject());
	}

	// 2. 将传入的 Key-Value 写入 JSON
	StatData.JsonValue->SetStringField(FieldKey, FieldValue);

	// 3. 更新时间（推荐使用 UtcNow，对后台统计更友好）
	StatData.LastUpdateTime = FDateTime::UtcNow();
}

void UNeonDataReportSubsystem::UpdateStats(const FString& PlayerID, const FString& ModuleName,
	const TMap<FString, FString>& Stats)
{
	for (const auto& Pair : Stats)
	{
		UpdateStat(PlayerID, ModuleName, Pair.Key, Pair.Value);
	}
}

bool UNeonDataReportSubsystem::GetStat(const FString& PlayerID, const FString& ModuleName, const FString& Key,
	FString& OutValue)
{
	FStatIdentifier Identifier;
	Identifier.PlayerID = PlayerID;
	Identifier.ModuleName = ModuleName;

	if (const FStatData* StatData = StatsMap.Find(Identifier))
	{
		// 2. 检查 Json 对象是否有效
		if (StatData->JsonValue.IsValid())
		{
			// 3. 从 Json 中尝试获取指定 Key 的字符串字段
			// 使用 TryGetStringField 可以在字段不存在时安全返回 false
			return StatData->JsonValue->TryGetStringField(Key, OutValue);
		}
	}
    
	return false;
}

void UNeonDataReportSubsystem::AutoSaveToFile()
{
	SaveToFile(false);
}

void UNeonDataReportSubsystem::WeaponBattleDetailReport(EBIDataType DataType, int64 PlayerUID,
	UBILogFlowObject* LogFlow)
{
	//武器模块上报内容较大，挪到自己的模块内进行上报了
	// if (DataType != EBIDataType::BattleDetail)
	// {
	// 	return;
	// }
	// if (!LogFlow) return;
	//
	// // 1. 将 PlayerUID 转换为字符串以匹配 Map 的 Key
	// FString PlayerIDStr = FString::Printf(TEXT("%lld"), PlayerUID);
 //    
	// // 2. 定义你要提取的模块名（需与 UpdateStat 时保持一致）
	// const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	// if (!GlobalSettings) return;
	// FString ModuleName = GlobalSettings->TotalShootBulletNumKey; 
	//
	// FStatIdentifier Identifier;
	// Identifier.PlayerID = PlayerIDStr;
	// Identifier.ModuleName = ModuleName;
	//
	// // 3. 查找保存的数据
	// FString JsonString = TEXT("{}"); // 默认空 JSON
	// if (FStatData* StatData = StatsMap.Find(Identifier))
	// {
	// 	if (StatData->JsonValue.IsValid())
	// 	{
	// 		// 4. 将 JsonObject 序列化为字符串
	// 		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
	// 		FJsonSerializer::Serialize(StatData->JsonValue.ToSharedRef(), Writer);
	// 		Writer->Close();
	// 	}
	// }
	// // 5. 填充到上报对象中
	//
	// if (UBILogParamObject* LogParamObject = LogFlow->AddParams())
	// {
	// 	LogParamObject->SetKey(TEXT("weapon_detail"));
	// 	LogParamObject->SetValue(JsonString); 
	// 	LogParamObject->SetValueType(1);
	// 	UE_LOG(LogTemp, Display, TEXT("weapon_detail Report: %s"), *JsonString);
	// }
}

void UNeonDataReportSubsystem::SaveAndClearStats()
{
	SaveToFile(true);
}

void UNeonDataReportSubsystem::SaveToFile(bool bClearRecords)
{
	if (StatsMap.Num() == 0) return;

	TArray<TSharedPtr<FJsonValue>> JsonArray;

	for (const auto& Pair : StatsMap)
	{
		TSharedPtr<FJsonObject> RecordObject = MakeShared<FJsonObject>();
		RecordObject->SetStringField(TEXT("PlayerID"), Pair.Key.PlayerID);
		RecordObject->SetStringField(TEXT("ModuleName"), Pair.Key.ModuleName);
		RecordObject->SetStringField(TEXT("LastUpdate"), Pair.Value.LastUpdateTime.ToString());

		// 直接把存好的 JsonValue 塞进去
		if (Pair.Value.JsonValue.IsValid())
		{
			RecordObject->SetObjectField(TEXT("Stats"), Pair.Value.JsonValue);
		}

		JsonArray.Add(MakeShared<FJsonValueObject>(RecordObject));
	}

    // 5. 序列化为字符串
    FString OutputString;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
    if (FJsonSerializer::Serialize(JsonArray, Writer))
    {
        // 6. 确保目录存在
        FString FilePath = GetSavePath(bClearRecords);
        FString DirectoryPath = FPaths::GetPath(FilePath);
        IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

        if (!PlatformFile.DirectoryExists(*DirectoryPath))
        {
            PlatformFile.CreateDirectoryTree(*DirectoryPath);
        }

        // 7. 保存到文件
        FFileHelper::SaveStringToFile(OutputString, *FilePath);
    }

    // 8. 如果需要清空记录
    if (bClearRecords)
    {
        StatsMap.Empty();
    }
}

FString UNeonDataReportSubsystem::GetSavePath(bool bClearRecords) const
{
	FString BaseFilename = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	if (bClearRecords)
	{
		BaseFilename += TEXT("_endplay");
	}
    
	return FPaths::Combine(
		FPaths::ProjectSavedDir(), 
		TEXT("NeonStats"), 
		BaseFilename + TEXT(".json")
	);
}
