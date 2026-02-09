// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/ContentWidget.h"
#include "NButton.generated.h"


UENUM(BlueprintType)
enum EHoveredState
{
	Hovered,
	Unhovered,
};

UENUM(BlueprintType)
enum ENBtnStyleState
{
	BSS_Normal,
	BSS_Hovered,
	BSS_Pressed,
	BSS_Disabled,
};


USTRUCT(BlueprintType)
struct FExtButtonCallbackInfo
{
	GENERATED_BODY()

	FExtButtonCallbackInfo()
		: Object(nullptr), FuncName(NAME_None), ParamINT32(-1)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UObject> Object;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName FuncName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ParamINT32;

	bool IsValid() const
	{
		if (!Object)
		{
			UE_LOG(LogTemp, Error, TEXT("FOnButtonCallBack Object IsValid"));
			return false;
		}
		if (FuncName == NAME_None)
		{
			UE_LOG(LogTemp, Error, TEXT("FOnButtonCallBack FuncName IsValid"));
			return false;
		}
		return true;
	}

	void Call() const
	{
		if (!IsValid()) return;

		if (UFunction* Func = Object->FindFunction(FuncName))
		{
			if (ParamINT32 != -1)
			{
				struct FOneIntParam
				{
					int32 Value;
				};
				FOneIntParam Param;
				Param.Value = ParamINT32;
				Object->ProcessEvent(Func, &Param);
			}
			else
			{
				Object->ProcessEvent(Func, nullptr);
			}
		}
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNBtnStyleStateEvent, ENBtnStyleState, NBtnStyleState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNHoverEvent, EHoveredState, HoveredState);
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnNClickEvent, int32, ParamINT32);

/**
 * 
 */
UCLASS()
class NEONGAME_API UNButton : public UButton
{
	GENERATED_BODY()

public:
	UNButton(const FObjectInitializer& ObjectInitializer);
	// virtual void SetIsEnabled(bool bInIsEnabled) override;
	
	UFUNCTION(BlueprintCallable, Category="NeonButton")
	void SetClickedSoundAssetPath(const FString& AkSoundPath);

	UFUNCTION(BlueprintCallable, Category="NeonButton")
	void SetHoveredSoundAssetPath(const FString& AkSoundPath);

	UFUNCTION(BlueprintCallable, Category = "NeonButton")
	void SetClickedSoundSoftObjectPath(const FSoftObjectPath& AkSoundPath);

	UFUNCTION(BlueprintCallable, Category = "NeonButton")
	void SetHoveredSoundSoftObjectPath(const FSoftObjectPath& AkSoundPath);

	// UFUNCTION(BlueprintCallable, Category="NeonButton")
	// void RegisterOnClickExt(const FExtButtonCallbackInfo& OnClickEvetData);
	
	UFUNCTION(BlueprintCallable, Category="NeonButton")
	void SetOnClickExt(const FOnNClickEvent Event, const int32 Param = -1);

	UFUNCTION(BlueprintCallable, Category="NeonButton")
	void ClearBtnEvent();

	FORCEINLINE FString GetClickedSoundAssetPath() const { return ClickedSoundPath.ToString(); }
	FORCEINLINE FString GetHoveredSoundAssetPath() const { return HoveredSoundPath.ToString(); }

protected:
	static void PostAkAudio(const FSoftObjectPath& InSoftPath);
	void OnIsEnablePropertyChanged(UObject* ChangedObject, UE::FieldNotification::FFieldId FieldId);
	
	void SlateHandlePressed();
	void SlateHandleReleased();
	FReply SlateHandleClicked();
	void SlateHandleHovered();
	void SlateHandleUnhovered();
	virtual TSharedRef<SWidget> RebuildWidget() override;
	

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonButton", meta=(AllowedClasses="/Script/AkAudio.AkAudioEvent"))
	FSoftObjectPath ClickedSoundPath;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonButton", meta=(AllowedClasses="/Script/AkAudio.AkAudioEvent"))
	FSoftObjectPath HoveredSoundPath;
	
public:
	UPROPERTY(BlueprintAssignable, Category="NeonButton")
	FOnNHoverEvent OnHoverExt;
	UPROPERTY(BlueprintAssignable, Category="NeonButton")
	FOnNBtnStyleStateEvent OnNBtnStyleStateEvent;

private:
	FOnNClickEvent OnNClickEvent;
	int32 OnNClickParam;
	TArray<FExtButtonCallbackInfo> OnClickedEvents;
	bool bIsHovered;
};
