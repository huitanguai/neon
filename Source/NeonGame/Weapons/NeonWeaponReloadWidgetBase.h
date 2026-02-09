#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponWidgetBase.h"
#include "NeonWeaponReloadWidgetBase.generated.h"

class UCanvasPanel;
class UImage;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonWeaponReloadWidgetBase : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

	virtual void InitializeFromWeapon(ULyraWeaponInstance* InWeapon) override;

	virtual void NativeDestruct() override;

protected:

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimReload;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> ReloadPanel;
	
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponReloadStartEvent(UNeonShootWeaponInstance* Weapon);
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponReloadEndEvent(UNeonShootWeaponInstance* Weapon);
	
	
};
