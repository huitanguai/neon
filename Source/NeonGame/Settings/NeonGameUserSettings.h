// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "NeonGameUserSettings.generated.h"

class USoundControlBusMix;
class USoundControlBus;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()
	
public:
	static UNeonGameUserSettings* Get();
	
	virtual void ApplySettings(bool bCheckForCommandLineOverrides) override;
	
	static void ReapplyLobbyScalabilityIfEnabled();
	
	// ====================== EditCondition ====================== //
public:
	UFUNCTION()
	bool IsPackagedBuild();
	
	UFUNCTION()
	bool DisabledInbIsWindowedFullscreen();
	
	UFUNCTION()
	bool IsFullScreenMode();
	
	
	
	// ====================== Controls - Mouse ====================== //
public:
	UFUNCTION()
	double GetMouseSensitivity() const;
	UFUNCTION()
	void SetMouseSensitivity(double InSensitivity);
	
	UFUNCTION()
	double GetMouseSensitivityX() const;
	UFUNCTION()
	void SetMouseSensitivityX(double InSensitivityX);
	
	UFUNCTION()
	double GetMouseSensitivityY() const;
	UFUNCTION()
	void SetMouseSensitivityY(double InSensitivityY);
	
	UFUNCTION(BlueprintCallable)
	bool GetInvertVerticalAxis() const { return bInvertVerticalAxis; }
	UFUNCTION()
	void SetInvertVerticalAxis(bool NewValue) { bInvertVerticalAxis = NewValue; }
	
	UFUNCTION(BlueprintCallable)
	bool GetInvertHorizontalAxis() const { return bInvertHorizontalAxis; }
	UFUNCTION()
	void SetInvertHorizontalAxis(bool NewValue) { bInvertHorizontalAxis = NewValue; }
	
private:
	UPROPERTY(Config)
	double MouseSensitivity = 1.0;
	
	/** 鼠标水平灵敏度基数 */
	UPROPERTY(Config)
	double MouseSensitivityBaseX = 1.0;

	/** 鼠标垂直灵敏度基数 */
	UPROPERTY(Config)
	double MouseSensitivityBaseY = 1.0;
	
	/** Applied mouse horizontal sensitivity = MouseSensitivityX * MouseSensitivity.*/
	UPROPERTY(Config)
	double MouseSensitivityX = 1.0;
	
	/** Applied mouse vertical sensitivity = MouseSensitivityY * MouseSensitivity.*/
	UPROPERTY(Config)
	double MouseSensitivityY = 1.0;
	
	/** If true then the vertical look axis should be inverted */
	UPROPERTY(Config)
	bool bInvertVerticalAxis = false;

	/** If true then the horizontal look axis should be inverted */
	UPROPERTY(Config)
	bool bInvertHorizontalAxis = false;
	
	// ====================== Display ====================== //
public:
	UFUNCTION()
	void SetWindowMode(const FString& InWindowModeString);
	
	UFUNCTION()
	FString GetWindowMode();
	
	UFUNCTION()
	float GetCurrentDisplayGamma() const;
	
	UFUNCTION()
	void SetCurrentDisplayGamma(float InNewGamma);
	
	
	// ====================== Audio - Volume ====================== //
public:
	UFUNCTION()
	float GetOverallVolume() const;
	UFUNCTION()
	void SetOverallVolume(float InVolume);
	
	UFUNCTION()
	float GetMusicVolume() const;
	UFUNCTION()
	void SetMusicVolume(float InVolume);
	
	UFUNCTION()
	float GetUIVolume() const;
	UFUNCTION()
	void SetUIVolume(float InVolume);
	
	UFUNCTION()
	float GetDialogueVolume() const;
	UFUNCTION()
	void SetDialogueVolume(float InVolume);
	
	UFUNCTION()
	float GetSFXVolume() const;
	UFUNCTION()	void SetSFXVolume(float InVolume);
	
private:
	UPROPERTY(Config)
	float OverallVolume = 1.0f;
	UPROPERTY(Config)
	float MusicVolume = 1.0f;
	UPROPERTY(Config)
	float UIVolume = 1.0f;
	UPROPERTY(Config)
	float DialogueVolume = 1.0f;
	UPROPERTY(Config)
	float SFXVolume = 1.0f;
	
	// 音频输出设备
public:
	DECLARE_EVENT_OneParam(UNeonGameUserSettings, FAudioDeviceChanged, const FString& /*DeviceId*/);
	FAudioDeviceChanged OnAudioOutputDeviceChanged;
public:
	UFUNCTION()
	FString GetAudioOutputDeviceId() const { return AudioOutputDeviceId; }

	/** Sets the user's audio device by id */
	UFUNCTION()
	void SetAudioOutputDeviceId(const FString& InAudioOutputDeviceId);

private:
	UPROPERTY(Config)
	FString AudioOutputDeviceId;
	
	// ====================== Audio - Voice ====================== //
public:
	UFUNCTION()
	float GetVoiceChannel001Volume() const;
	UFUNCTION()
	void SetVoiceChannel001Volume(float InVolume);
	
	UFUNCTION()
	float GetVoiceChannel002Volume() const;
	UFUNCTION()
	void SetVoiceChannel002Volume(float InVolume);
	
	UFUNCTION()
	float GetVoiceChannel003Volume() const;
	UFUNCTION()
	void SetVoiceChannel003Volume(float InVolume);
	
private:
	UPROPERTY(Config)
	float VoiceChannel001Volume;
	UPROPERTY(Config)
	float VoiceChannel002Volume;
	UPROPERTY(Config)
	float VoiceChannel003Volume;
	
public:
	UFUNCTION()
	FString GetAudioInputDeviceId() const { return AudioInputDeviceId; }
	UFUNCTION()
	void SetAudioInputDeviceId(const FString& InAudioInputDeviceId);
	
private:
	UPROPERTY(Config)
	FString AudioInputDeviceId;
};
