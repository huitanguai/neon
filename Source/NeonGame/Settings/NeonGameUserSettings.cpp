// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameUserSettings.h"

#include "AudioModulationStatics.h"
#include "Audio/LyraAudioSettings.h"
#include "Engine/Engine.h"

UNeonGameUserSettings* UNeonGameUserSettings::Get()
{
	if (GEngine)
	{
		return CastChecked<UNeonGameUserSettings>(GEngine->GetGameUserSettings());
	}

	return nullptr;
}

void UNeonGameUserSettings::ApplySettings(bool bCheckForCommandLineOverrides)
{
	Super::ApplySettings(bCheckForCommandLineOverrides);
	
	ReapplyLobbyScalabilityIfEnabled();	// 在应用设置后重新应用大厅画质挡位
}

void UNeonGameUserSettings::ReapplyLobbyScalabilityIfEnabled()
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LobbyScalability.Enable")))
	{
		if (Var->GetInt() != 0)
		{
			Var->Set(0, ECVF_SetByConsole);
			Var->Set(1, ECVF_SetByConsole);
		}
	}
}

bool UNeonGameUserSettings::IsPackagedBuild()
{
	const bool bIsInEditor = GIsEditor || GIsPlayInEditorWorld;

	return !bIsInEditor;
}

bool UNeonGameUserSettings::DisabledInbIsWindowedFullscreen()
{
	const bool bIsWindowedFullscreen = GetFullscreenMode() == EWindowMode::WindowedFullscreen;

	return !bIsWindowedFullscreen;
}

bool UNeonGameUserSettings::IsFullScreenMode()
{
	return GetFullscreenMode() == EWindowMode::Fullscreen;
}

double UNeonGameUserSettings::GetMouseSensitivity() const
{
	return MouseSensitivity;
}

void UNeonGameUserSettings::SetMouseSensitivity(double InSensitivity)
{
	MouseSensitivity = FMath::Clamp(InSensitivity, 0.01, 10.0);
	
	// 更新实际生效值（输入系统会通过反射读取这些值）
	MouseSensitivityX = FMath::Clamp(MouseSensitivityBaseX * MouseSensitivity, 0.01, 10.0);
	MouseSensitivityY = FMath::Clamp(MouseSensitivityBaseY * MouseSensitivity, 0.01, 10.0);
}

double UNeonGameUserSettings::GetMouseSensitivityX() const
{
	// 返回基础值，供 UI 显示
	return MouseSensitivityBaseX;
}

void UNeonGameUserSettings::SetMouseSensitivityX(double InSensitivityX)
{
	MouseSensitivityBaseX = FMath::Clamp(InSensitivityX, 0.01, 10.0);
	
	// 更新实际生效值
	MouseSensitivityX = FMath::Clamp(MouseSensitivityBaseX * MouseSensitivity, 0.01, 10.0);
}

double UNeonGameUserSettings::GetMouseSensitivityY() const
{
	// 返回基础值，供 UI 显示
	return MouseSensitivityBaseY;
}

void UNeonGameUserSettings::SetMouseSensitivityY(double InSensitivityY)
{
	MouseSensitivityBaseY = FMath::Clamp(InSensitivityY, 0.01, 10.0);
	
	// 更新实际生效值
	MouseSensitivityY = FMath::Clamp(MouseSensitivityBaseY * MouseSensitivity, 0.01, 10.0);
}

void UNeonGameUserSettings::SetWindowMode(const FString& InWindowModeString)
{
	if (InWindowModeString.Equals(FString("Windowed"))) 
	{
		SetFullscreenMode(EWindowMode::Windowed);
	}
	else if (InWindowModeString.Equals(FString("WindowedFullscreen"))) 
	{
		SetFullscreenMode(EWindowMode::WindowedFullscreen);
	}
	else if (InWindowModeString.Equals(FString("Fullscreen"))) 
	{
		SetFullscreenMode(EWindowMode::Fullscreen);
	}
}

FString UNeonGameUserSettings::GetWindowMode()
{
	switch (EWindowMode::Type CurrentMode = GetFullscreenMode())
	{
	case EWindowMode::Windowed:
		return FString("Windowed");
	case EWindowMode::WindowedFullscreen:
		return FString("WindowedFullscreen");
	case EWindowMode::Fullscreen:
		return FString("Fullscreen");
	default:
		return FString("Unknown");
	}
}

float UNeonGameUserSettings::GetCurrentDisplayGamma() const
{
	if (GEngine)
	{
		return GEngine->GetDisplayGamma();
	}

	return 0.0f;
}

void UNeonGameUserSettings::SetCurrentDisplayGamma(float InNewGamma)
{
	if (GEngine)
	{
		GEngine->DisplayGamma = InNewGamma;
	}
}

float UNeonGameUserSettings::GetOverallVolume() const
{
	return OverallVolume;
}

void UNeonGameUserSettings::SetOverallVolume(float InVolume)
{
	// Cache the incoming volume value
	OverallVolume = InVolume;

}

float UNeonGameUserSettings::GetMusicVolume() const
{
	return MusicVolume;
}

void UNeonGameUserSettings::SetMusicVolume(float InVolume)
{
	// Cache the incoming volume value
	MusicVolume = InVolume;
	
}

float UNeonGameUserSettings::GetUIVolume() const
{
	return UIVolume;
}

void UNeonGameUserSettings::SetUIVolume(float InVolume)
{
}

float UNeonGameUserSettings::GetDialogueVolume() const
{
	return DialogueVolume;
}

void UNeonGameUserSettings::SetDialogueVolume(float InVolume)
{
	// Cache the incoming volume value
	DialogueVolume = InVolume;
	
}

float UNeonGameUserSettings::GetSFXVolume() const
{
	return SFXVolume;
}

void UNeonGameUserSettings::SetSFXVolume(float InVolume)
{
	SFXVolume = InVolume;
}

void UNeonGameUserSettings::SetAudioOutputDeviceId(const FString& InAudioOutputDeviceId)
{
	AudioOutputDeviceId = InAudioOutputDeviceId;
	OnAudioOutputDeviceChanged.Broadcast(InAudioOutputDeviceId);
}

float UNeonGameUserSettings::GetVoiceChannel001Volume() const
{
	return VoiceChannel001Volume;
}

void UNeonGameUserSettings::SetVoiceChannel001Volume(float InVolume)
{
}

float UNeonGameUserSettings::GetVoiceChannel002Volume() const
{
	return VoiceChannel002Volume;
}

void UNeonGameUserSettings::SetVoiceChannel002Volume(float InVolume)
{
}

float UNeonGameUserSettings::GetVoiceChannel003Volume() const
{
	return VoiceChannel003Volume;
}

void UNeonGameUserSettings::SetVoiceChannel003Volume(float InVolume)
{
}

void UNeonGameUserSettings::SetAudioInputDeviceId(const FString& InAudioInputDeviceId)
{
	
}

