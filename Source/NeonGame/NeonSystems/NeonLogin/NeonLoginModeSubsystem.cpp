// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonLoginModeSubsystem.h"

#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Tools/NeonLogSetting.h"

void UNeonLoginModeSubsystem::LoadJsonConfig(int32& InLoginMode, FString& InIp, int32& InPort)
{
	const FString FilePath = FPaths::ProjectConfigDir() + "LoginConfig.json";

	if (!IFileManager::Get().FileExists(*FilePath))
	{
		NEON_UE_LOG(this, LogLyra, Display, TEXT("LoadJsonConfig File IsNot Exist! file: %s"), *FilePath);
		return;
	}
	
	if (FString JsonString; FFileHelper::LoadFileToString(JsonString, *FilePath))
	{
		TSharedPtr<FJsonObject> JsonObject;
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
		if (FJsonSerializer::Deserialize(Reader, JsonObject))
		{
			JsonObject->TryGetNumberField(TEXT("LoginMode"), InLoginMode);
			JsonObject->TryGetStringField(TEXT("Ip"), InIp);
			JsonObject->TryGetNumberField(TEXT("Port"), InPort);
		}
	}
}
