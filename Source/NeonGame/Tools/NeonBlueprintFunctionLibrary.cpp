// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonBlueprintFunctionLibrary.h"

#include "Engine/Console.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"
#include "Chooser.h"
#include "DataRegistrySubsystem.h"
#include "DTAccess/DTAccessSystem.h"
#include "Dom/JsonObject.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "IObjectChooser.h"
#include "LevelInstance/LevelInstanceSubsystem.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "StateTreeTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Niagara/Public/NiagaraComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "UObject/Object.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/PackageName.h"
#include "AkAudioEvent.h"
#include "AkAudioDevice.h"
#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "Audio/NeonMusicSubsystem.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Character/LyraCharacter.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "GameModes/LyraGameState.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Item/ItemInteract/BoxContain/NeonBoxContain.h"
#include "Item/NeonItemDefine.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/Ability/Interact/GameplayAbilityTargetData_Interact.h"
#include "Item/Ability/Interact/NeonGameplayAbility_Interact.h"
#include "Item/ItemInteract/InteractAction/InteractActionDataAsset.h"
#include "Item/ItemInteract/InteractAction/InteractActionDefinition.h"
#include "Item/ItemInteract/InteractAction/InteractActions.h"
#include "LyraLogChannels.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_LookAndMoveTo.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/Character/NeonAICharacter.h"
#include "Algo/RandomShuffle.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Physics/LyraCollisionChannels.h"
#include "Task/LocationActorBase.h"
#include "Task/NeonTaskComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "google/protobuf/util/json_util.h"
#include "Weapons/NeonGlobalWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonReticleWidgetBase.h"
#include "Engine/Level.h"
#include "ScriptSystem/GameAudioSubsystem.h"
#include "Settings/NeonGameUserSettings.h"
#include "Slate/SObjectWidget.h"
#include "Teams/LyraTeamSubsystem.h"
#include "Water/FGameplayAbilityTargetData_Water.h"
#include "Tools/NeonLogSetting.h"

bool UNeonBlueprintFunctionLibrary::ReadJson(FString FilePath, TSharedPtr<FJsonObject>& JsonObject)
{
	FilePath = FPaths::ConvertRelativePathToFull(
		FilePath.StartsWith(FPaths::ProjectContentDir()) ? FilePath : FPaths::ProjectContentDir() / FilePath
	);

	FString FileString;
	if (!FFileHelper::LoadFileToString(FileString, *FilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("load file string fail with path:%s"), *FilePath);
		return false;
	}

	TSharedRef<TJsonReader<TCHAR>> JsonReader = TJsonReaderFactory<TCHAR>::Create(FileString);
	bool Ret = FJsonSerializer::Deserialize(JsonReader, JsonObject);
	return Ret && JsonObject.IsValid();
}

bool UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(APawn* Player)
{
	if (!IsValid(Player)) return false;

	ENetMode PlayerNetMode = Player->GetNetMode();
	if (PlayerNetMode == ENetMode::NM_Standalone)
	{
		return true;
	}
	else if (Player->GetLocalRole() == ROLE_AutonomousProxy)
	{
		return true;
	}
	else if (PlayerNetMode == ENetMode::NM_ListenServer && Player->GetRemoteRole() == ROLE_SimulatedProxy)
	{
		return true;
	}

	return false;
}

bool UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(APawn* Player)
{
	if (!IsValid(Player)) return false;

	ENetMode PlayerNetMode = Player->GetNetMode();
	if (PlayerNetMode == ENetMode::NM_ListenServer || PlayerNetMode == ENetMode::NM_Standalone)
	{
		return false;
	}	

	return Player->GetLocalRole() == ROLE_Authority;
}

bool UNeonBlueprintFunctionLibrary::GetPlayerIsNotHostAtServer(APawn* Player)
{
	if (!IsValid(Player)) return false;

	if (Player->GetLocalRole() == ROLE_Authority && Player->GetRemoteRole() == ROLE_AutonomousProxy)
	{
		return true;
	}
	return false;
}

FString UNeonBlueprintFunctionLibrary::GetBlueprintBaseName(const UObject* Object)
{
	if (!Object) return FString();
    
	UClass* Class = Object->GetClass();
	if (Class && Class->HasAnyClassFlags(CLASS_CompiledFromBlueprint))
	{
		FString ClassName = Class->GetName();
		if (ClassName.EndsWith(TEXT("_C")))
		{
			ClassName.LeftChopInline(2);
		}
		return ClassName;
	}
    
	return Object->GetName();
}

bool UNeonBlueprintFunctionLibrary::IsParentMaterialMatch(UMaterialInstance* MaterialInstance,
	UMaterial* TargetParentMaterial)
{
	if (!MaterialInstance || !TargetParentMaterial)
	{
		return false;
	}

	// 获取材质实例的父材质
	UMaterialInterface* ParentMaterial = MaterialInstance->Parent;
	while (ParentMaterial)
	{
		// 如果是材质实例，继续往上查找
		if (UMaterialInstance* ParentMaterialInstance = Cast<UMaterialInstance>(ParentMaterial))
		{
			ParentMaterial = ParentMaterialInstance->Parent;
		}
		// 如果是基础材质，进行比较
		else if (UMaterial* BaseMaterial = Cast<UMaterial>(ParentMaterial))
		{
			return BaseMaterial == TargetParentMaterial;
		}
		else
		{
			break;
		}
	}

	return false;
}

bool UNeonBlueprintFunctionLibrary::GetPlayerIsSimulate(APawn* Player)
{
	if (!IsValid(Player)) return false;
	
	if (Player -> GetLocalRole() == ROLE_SimulatedProxy)
	{
		return true;
	}

	if (Player -> GetNetMode() == ENetMode::NM_ListenServer && Player -> GetRemoteRole() == ROLE_AutonomousProxy)
	{
		return true;
	}

	return false;
}

void UNeonBlueprintFunctionLibrary::StopSoundEvent(int32 PlayingID)
{
	FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get();
	if (AkAudioDevice)
	{
		AkAudioDevice->StopPlayingID(PlayingID);
	}
}

void UNeonBlueprintFunctionLibrary::PauseSoundEvent(int32 PlayingID)
{
	FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get();
	if (AkAudioDevice)
	{
		AkAudioDevice->PausePlayingID(PlayingID);
	}
}

void UNeonBlueprintFunctionLibrary::ResumeSoundEvent(int32 PlayingID)
{
	FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get();
	if (AkAudioDevice)
	{
		AkAudioDevice->ResumePlayingID(PlayingID);
	}
}

void UNeonBlueprintFunctionLibrary::PlayPhysicsSoundAtLocation(AActor* PlayOwner, const FVector& Location,
	class UAkAudioEvent* AudioEvent, const FString& SurfaceName,bool bFirstPerson,UNeonShootWeaponDataAsset* ShootWeaponDataAsset,bool bIsSplit)
{
	if (!IsValid(PlayOwner))
	{
		return;
	}

	if (!AudioEvent)
	{
		return;
	}
	
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	
	//TODO:后续研究整下池化AKComp
	UAkComponent* TempAkComponent = UAkGameplayStatics::SpawnAkComponentAtLocation(
				PlayOwner, 
				AudioEvent,
				Location,
				FRotator::ZeroRotator,
				false,
				true,
				PlayOwner
			);

	const bool bIsMonster = UNeonBlueprintFunctionLibrary::IsMonster(PlayOwner);
	FString SurfaceGroupName = bIsMonster ? GlobalSettings -> ImpactMonsterEffectSurfaceGroupName : GlobalSettings -> ImpactEffectSurfaceGroupName;
	if (TempAkComponent)
	{
		//设置Switch
		TempAkComponent -> SetSwitchByGroupAndState(SurfaceGroupName,SurfaceName);
		if (ShootWeaponDataAsset)
		{
			if(bIsSplit)
			{
				TempAkComponent ->SetSwitchByGroupAndState(GlobalSettings -> BulletTypeSurfaceGroupName,ShootWeaponDataAsset -> BulletTypeSplitStateName);
			}else
			{
				TempAkComponent -> SetSwitchByGroupAndState(GlobalSettings -> BulletTypeSurfaceGroupName,ShootWeaponDataAsset -> BulletTypeSurfaceStateName);
			}
		}
		const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
		if (bFirstPerson)
		{
			if (!Settings->FirstPersonHitEvent.IsNull())
			{
				TempAkComponent->PostAkEvent(Settings->FirstPersonHitEvent.LoadSynchronous(),0,FOnAkPostEventCallback());
			}
		}
		else
		{
			if (!Settings->SecondPersonHitEvent.IsNull())
			{
				TempAkComponent->PostAkEvent(Settings->SecondPersonHitEvent.LoadSynchronous(),0,FOnAkPostEventCallback());
			}
		}

		//播放声音
		if (TempAkComponent->PostAssociatedAkEvent(0, FOnAkPostEventCallback()) == AK_INVALID_PLAYING_ID)
		{
			TempAkComponent->DestroyComponent();
		}
	}
}

void UNeonBlueprintFunctionLibrary::PlayPhysicsSoundAtLocationForCharacter(ACharacter* Character,UAkAudioEvent* AudioEvent)
{
	if (!IsValid(Character))
	{
		return;
	}
    
	if (auto LyraCharacter = Cast<ALyraCharacter>(Character))
	{
		LyraCharacter->OnFootstep.Broadcast(AudioEvent);
	}
}

void UNeonBlueprintFunctionLibrary::PlayPhysicsSoundAtLocationForMonster(ACharacter* Monster, UAkAudioEvent* AudioEvent)
{
#if UE_SERVER
	// Skip audio on dedicated server
	return;
#endif
	
	if (!IsValid(Monster) || !AudioEvent)
	{
		return;
	}
	
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;

	// Get physical surface type
	EPhysicalSurface SurfaceType = SurfaceType_Default;
	if (UNeonCharacterMovementComponentBase* CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(Monster->GetCharacterMovement()))
	{
		if (UPhysicalMaterial* PhysicalMaterial = CharacterMovement->GetCurrentPhysicsMaterial())
		{
			SurfaceType = PhysicalMaterial->SurfaceType;
		}
	}

	// Convert physical surface type to string
	FString SurfaceName = FString(TEXT("Default"));
	if (UEnum* PhysicalSurfaceEnum = StaticEnum<EPhysicalSurface>())
	{
		SurfaceName = PhysicalSurfaceEnum->GetDisplayNameTextByValue(SurfaceType).ToString();
	}

	// Get or create AkComponent
	UAkComponent* AkComp = Monster->FindComponentByClass<UAkComponent>();
    
	// If not found, try to get or create component
	if (!AkComp)
	{
		bool bComponentCreated = false;
		AkComp = UAkGameplayStatics::GetOrCreateAkComponent(Monster->GetRootComponent(), bComponentCreated);
	}
    
	if (!AkComp)
	{
		UE_LOG(LogAkAudio, Warning, TEXT("Failed to get or create AkComponent for Monster: %s"), *GetNameSafe(Monster));
		return;
	}

	// Set Wwise Switch for surface type switching
	AkComp->SetSwitchByGroupAndState(GlobalSettings->ImpactEffectSurfaceGroupName, SurfaceName);

	// Play audio event
	AkComp->PostAkEvent(AudioEvent, 0, FOnAkPostEventCallback());
}

void UNeonBlueprintFunctionLibrary::PlayPhysicsSoundForAnimationPreview(UAkAudioEvent* AudioEvent)
{
#if WITH_EDITOR
    if (!AudioEvent)
    {
        return;
    }

	if (GIsPlayInEditorWorld)
	{
		return;
	}
	
    if (GEngine && GEngine->GetWorldContexts().Num() > 0)
    {
        if (UWorld* World = GEngine->GetWorldContexts()[0].World())
        {
            // Only play preview sound in pure Editor mode, exclude all other cases
            if (World->WorldType != EWorldType::Editor && World->WorldType != EWorldType::EditorPreview)
            {
                return;
            }
            // Create a temporary SceneComponent to attach the AkComponent to
            if (USceneComponent* TempComponent = NewObject<USceneComponent>(World))
            {
                TempComponent->SetWorldLocation(FVector::ZeroVector);
                
                // Use Get or Create Ak Component 
                bool bComponentCreated = false;
                if (UAkComponent* AkComp = UAkGameplayStatics::GetOrCreateAkComponent(TempComponent, bComponentCreated))
                {
                    AkComp->PostAkEvent(AudioEvent, 0, FOnAkPostEventCallback());
                }
            }
        }
    }
#endif
}

FString UNeonBlueprintFunctionLibrary::GetPrefixFromString(const FString& InputString)
{
	//查找第一个下划线的位置
	int32 UnderScoreIndex = InputString.Find(TEXT("_"));
	if (UnderScoreIndex != INDEX_NONE && UnderScoreIndex >= 0)
	{
		//范围第一个下划线左边的内容即为前缀
		FString Prefix = InputString.Left(UnderScoreIndex);
		return Prefix;
	}
	return  TEXT("");
}

FGameplayTag UNeonBlueprintFunctionLibrary::GetCurrentWeaponAimingTag(ALyraCharacter* Character, ENeonCharacterState InState)
{
	if (!Character)
	{
		return FGameplayTag();
	}

	UNeonWeaponDataAsset* WeaponDataAsset = nullptr;
	if (ULyraEquipmentManagerComponent* EquipmentManagerComponent = Character->GetEquipmentManagerComponent())
	{
		if (ULyraWeaponInstance* WeaponInstance = Cast<ULyraWeaponInstance>(EquipmentManagerComponent->GetMainHandActiveEquipmentInstance()))
		{
			WeaponDataAsset = WeaponInstance->GetWeaponData();
		}
	}

	if (!WeaponDataAsset)
	{
		return FGameplayTag();
	}

	for (const FCameraTagMapping& Mapping : WeaponDataAsset->CameraTagMappings)
	{
		if (Mapping.State == InState)
		{
			if (Mapping.AimingCameraTag.IsValid())
			{
				return Mapping.AimingCameraTag;
			}
			break;
		}
	}

	return WeaponDataAsset->DefaultAimingCameraTag;
}

void UNeonBlueprintFunctionLibrary::SetReticleWidgetState(ALyraCharacter* Character, bool bReticle,EHiddenCrossHairSource HiddenSource)
{
	UE_LOG(LogTemp, Log, TEXT("UNeonBlueprintFunctionLibrary::SetReticleWidgetState bReticle: %d"), bReticle);
	if (Character && Character->IsLocallyControlled())
	{
		if (UNeonWeaponStateComponent* WeaponStateComponent = Character->GetWeaponStateComponent())
		{
			WeaponStateComponent -> SetCurrentCrosshairVisible(bReticle,HiddenSource);
		}
	}
}

float UNeonBlueprintFunctionLibrary::CallBlueprintFunction_Float(UObject* Target, const FName& FunctionName, float InValue)
{
	if (!Target)
		return 0.f;

	UFunction* Function = Target->FindFunction(FunctionName);
	if (!Function)
		return 0.f;

	// 注意结构体成员名必须与蓝图函数的参数名一致
	struct
	{
		float InValue;       // 对应蓝图入参名
		float ReturnValue;   // 对应蓝图返回值名
	} Params;

	Params.InValue = InValue;

	Target->ProcessEvent(Function, &Params);

	return Params.ReturnValue;
}

float UNeonBlueprintFunctionLibrary::GetBlueprintFunction_Float(UObject* Target, const FName& FunctionName)
{
	if (!Target)
		return 0.f;

	UFunction* Function = Target->FindFunction(FunctionName);
	if (!Function)
		return 0.f;

	struct
	{
		float ReturnValue;
	} Params;

	Target->ProcessEvent(Function, &Params);

	return Params.ReturnValue;
}

bool UNeonBlueprintFunctionLibrary::SetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float NewValue)
{
	// Validate input parameters
	if (!IsValid(TargetActor))
	{
		UE_LOG(LogTemp, Error, TEXT("SetActorFloatProperty: TargetActor is null or pending kill"));
		return false;
	}

	if (PropertyName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("SetActorFloatProperty: PropertyName is invalid (IsNone)"));
		return false;
	}

	// debug code
	/*  
	UClass* ActorClass = TargetActor->GetClass();
	UE_LOG(LogTemp, Display, TEXT("=== 所有属性列表 (Actor: %s, Class: %s) ==="),
		*TargetActor->GetName(),
		*ActorClass->GetName());

	// 遍历所有属性
	for (TFieldIterator<FProperty> PropIt(ActorClass); PropIt; ++PropIt)
	{
		FProperty* Prop = *PropIt;
		UE_LOG(LogTemp, Display, TEXT("属性: %s (类型: %s)"),
			*Prop->GetName(),
			*Prop->GetClass()->GetName());
	}
	*/
	// Find the property by name using reflection
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		UE_LOG(LogTemp, Warning, TEXT("SetActorFloatProperty: Property '%s' not found on actor '%s' (Class: %s)"),
			*PropertyName.ToString(),
			*TargetActor->GetName(),
			*TargetActor->GetClass()->GetName());
		return false;
	}

	// Handle different numeric property types
	bool bSuccess = false;

	if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
	{
		// Set value for float property
		FloatProp->SetPropertyValue_InContainer(TargetActor, NewValue);
		bSuccess = true;
	}
	else if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
	{
		// Set value for double property (converted to float)
		DoubleProp->SetPropertyValue_InContainer(TargetActor, static_cast<double>(NewValue));
		bSuccess = true;
	}
	else if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
	{
		// Set value for integer property (converted to int)
		IntProp->SetPropertyValue_InContainer(TargetActor, static_cast<int32>(NewValue));
		bSuccess = true;
	}
	else if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
	{
		// Set value for byte property with bounds checking
		uint8 ByteValue = static_cast<uint8>(FMath::Clamp(NewValue, 0.0f, 255.0f));
		ByteProp->SetPropertyValue_InContainer(TargetActor, ByteValue);
		bSuccess = true;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SetActorFloatProperty: Property '%s' is not a compatible numeric type (Actual: %s)"),
			*PropertyName.ToString(),
			*Property->GetClass()->GetName());
		return false;
	}
#if WITH_EDITOR
	// Notify the engine that a property has been modified
	TargetActor->PostEditChange();

	// Force network update if applicable
	if (TargetActor->GetIsReplicated())
	{
		TargetActor->ForceNetUpdate();
	}
#endif
	if (bSuccess)
	{
		UE_LOG(LogTemp, Verbose, TEXT("SetActorFloatProperty: Successfully set '%s' to %.2f on actor '%s'"),
			*PropertyName.ToString(), NewValue, *TargetActor->GetName());
	}

	return bSuccess;
}

bool UNeonBlueprintFunctionLibrary::GetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float& OutValue)
{
	OutValue = 0.0f;

	// Validate input parameters
	if (!IsValid(TargetActor))
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorFloatProperty: TargetActor is null or pending kill"));
		return false;
	}

	if (PropertyName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorFloatProperty: PropertyName is invalid (IsNone)"));
		return false;
	}

	// Find the property by name using reflection
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetActorFloatProperty: Property '%s' not found on actor '%s' (Class: %s)"),
			*PropertyName.ToString(),
			*TargetActor->GetName(),
			*TargetActor->GetClass()->GetName());
		return false;
	}

	// Retrieve value based on property type
	if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
	{
		OutValue = FloatProp->GetPropertyValue_InContainer(TargetActor);
		return true;
	}
	else if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
	{
		OutValue = static_cast<float>(DoubleProp->GetPropertyValue_InContainer(TargetActor));
		return true;
	}
	else if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
	{
		OutValue = static_cast<float>(IntProp->GetPropertyValue_InContainer(TargetActor));
		return true;
	}
	else if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
	{
		OutValue = static_cast<float>(ByteProp->GetPropertyValue_InContainer(TargetActor));
		return true;
	}
	else if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
	{
		OutValue = BoolProp->GetPropertyValue_InContainer(TargetActor) ? 1.0f : 0.0f;
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("GetActorFloatProperty: Property '%s' is not a compatible numeric type (Actual: %s)"),
		*PropertyName.ToString(),
		*Property->GetClass()->GetName());

	return false;
}

UDecalComponent* UNeonBlueprintFunctionLibrary::SpawnSingleDecal(const UObject* WorldContextObject,
                                                                 const FDecalSpawnParameters& Parameters, UPrimitiveComponent* TargetComponent, const FName& BoneName,
                                                                 const FVector& Location, const FRotator& Rotation)
{
	UDecalComponent* DecalComponent = nullptr;
    
	if (Parameters.bUseAttached)
	{
		DecalComponent = UGameplayStatics::SpawnDecalAttached(
			Parameters.DecalMaterial,
			Parameters.DecalSize,
			TargetComponent,
			BoneName,
			Location,
			Rotation,
			EAttachLocation::KeepWorldPosition,
			Parameters.LifeSpan
		);
	}
	else
	{
		DecalComponent = UGameplayStatics::SpawnDecalAtLocation(
			WorldContextObject,
			Parameters.DecalMaterial,
			Parameters.DecalSize,
			Location,
			Rotation,
			Parameters.LifeSpan
		);
	}

	if (DecalComponent)
	{
		DecalComponent->SetFadeScreenSize(Parameters.DecalFadeScreenSize);
		DecalComponent->SetFadeOut(Parameters.DecalFadeStartDelay, Parameters.DecalFadeDuration, false);
	}
	
	return DecalComponent;
}

void UNeonBlueprintFunctionLibrary::CalculateDecalDir(const UObject* WorldContextObject, const FVector& Location, const FVector& Normal, FVector& CrossDir, FVector& FinalCrossDir)
{
	FVector CameraLocation;
	FRotator CameraRotation;
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(WorldContextObject->GetWorld(), 0);
	if (PlayerController)
	{
		PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);
	}

	// 计算方向向量
	const FVector RayDirection = (Location - CameraLocation).GetSafeNormal();
	CrossDir = FVector::CrossProduct(-Normal, RayDirection).GetSafeNormal();
	FinalCrossDir = FVector::CrossProduct(CrossDir, -Normal).GetSafeNormal();
}

FRotator UNeonBlueprintFunctionLibrary::GetDecalCompRotationByIndex(const UObject* WorldContextObject, const int32 Index, float RotationZ, const FVector& Location, const FVector& Normal)
{
	FVector CrossDir;
	FVector FinalCrossDir;
	CalculateDecalDir(WorldContextObject, Location, Normal, CrossDir, FinalCrossDir);

	FRotator OutRotator = FRotator::ZeroRotator;
	switch (Index)
	{
	case 0:
		{
			const FRotator RotatorA = UKismetMathLibrary::MakeRotFromX(-Normal);
			const FRotator RotatorB = UKismetMathLibrary::RotatorFromAxisAndAngle(-Normal, RotationZ);
			OutRotator = UKismetMathLibrary::ComposeRotators(RotatorA, RotatorB);
		}
		break;
	case 1:
		{
			const FRotator RotatorA = UKismetMathLibrary::MakeRotFromX(CrossDir);
			const FRotator RotatorB = UKismetMathLibrary::RotatorFromAxisAndAngle(CrossDir, RotationZ);
			OutRotator = UKismetMathLibrary::ComposeRotators(RotatorA, RotatorB);
		}
		break;
	case 2:
		{
			const FRotator RotatorA = UKismetMathLibrary::MakeRotFromX(FinalCrossDir);
			const FRotator RotatorB = UKismetMathLibrary::RotatorFromAxisAndAngle(FinalCrossDir, RotationZ);
			OutRotator = UKismetMathLibrary::ComposeRotators(RotatorA, RotatorB);
		}
		break;
	default:
		break;
	}

	return OutRotator;
}

TArray<UDecalComponent*> UNeonBlueprintFunctionLibrary::SpawnTripleDecals(const UObject* WorldContextObject,
                                                                          const FDecalSpawnParameters& Parameters, UPrimitiveComponent* TargetComponent, const FName& BoneName,
                                                                          const FVector& Location, const FVector& Normal)
{
	TArray<UDecalComponent*> SpawnedDecals;
    
	if (!WorldContextObject || (Parameters.bUseAttached && !IsValid(TargetComponent)) || 
	  !Parameters.DecalMaterial)
	{
		return SpawnedDecals;
	}

	// 获取相机信息
	FVector CrossDir;
	FVector FinalCrossDir;
	CalculateDecalDir(WorldContextObject, Location, Normal, CrossDir, FinalCrossDir);

	// 生成三个贴花
	SpawnedDecals.Add(SpawnSingleDecal(WorldContextObject, Parameters, TargetComponent, BoneName, 
		Location, UKismetMathLibrary::MakeRotFromX(-Normal)));
        
	SpawnedDecals.Add(SpawnSingleDecal(WorldContextObject, Parameters, TargetComponent, BoneName, 
		Location, UKismetMathLibrary::MakeRotFromX(CrossDir)));
        
	SpawnedDecals.Add(SpawnSingleDecal(WorldContextObject, Parameters, TargetComponent, BoneName, 
		Location, UKismetMathLibrary::MakeRotFromX(FinalCrossDir)));

	return SpawnedDecals;
}

void UNeonBlueprintFunctionLibrary::GetAllMeshComponentsIncludeAttachedActorByClass(AActor* Actor, TArray<UMeshComponent*>& Components)
{
	if (Actor->IsValidLowLevel())
	{
		TArray<UMeshComponent*> ActorComponents;
		Actor->GetComponents<UMeshComponent>(ActorComponents, true);

		TArray<UMeshComponent*> AllAttachedComponents;
		TArray<AActor*> AttachedActors;
		// true递归获取所有attached actors
		Actor->GetAttachedActors(AttachedActors, true);
		for (int32 i = 0; i < AttachedActors.Num(); i++)
		{
			TArray<UMeshComponent*> AttachedActorComponents;
			AttachedActors[i]->GetComponents<UMeshComponent>(AttachedActorComponents, true);
			AllAttachedComponents.Append(AttachedActorComponents);
		}
		Components.Append(ActorComponents);
		Components.Append(AllAttachedComponents);
	}
}

FVector UNeonBlueprintFunctionLibrary::GetPlayerFlatViewDirection(AController* Controller)
{
	if (!Controller)
	{
		NEON_UE_LOG(nullptr, LogNeonBase, Warning, TEXT("GetPlayerFlatViewDirection: Controller is null"));
		return FVector::ZeroVector;
	}
	
	FRotator ViewRotation;
	FVector ViewLocation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	// 原始视线方向
	FVector ViewDirection = ViewRotation.Vector();

	// Z轴归零
	ViewDirection.Z = 0.f;
	ViewDirection.Normalize();
	return ViewDirection;
}

void UNeonBlueprintFunctionLibrary::AddWardWeaponToPlayer(ALyraCharacter* PlayerCharacter, int32 SlotIndex)
{
	// if (!IsValid(PlayerCharacter)) return;
	// ALyraPlayerController* PlayerController = Cast<ALyraPlayerController>(PlayerCharacter->GetController());
	// if (!PlayerController) return;
	// ULyraQuickBarComponent* QuickBarComp = PlayerController->FindComponentByClass<ULyraQuickBarComponent>();
	// if (!QuickBarComp) return;
	// ULyraInventoryManagerComponent* InventoryManagerComponent = PlayerController->GetComponentByClass<ULyraInventoryManagerComponent>();
	// if (!InventoryManagerComponent) return;
	// UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(PlayerCharacter);
	// if (!GlobalWeaponDataAsset -> ID_Reward) return;
	// ULyraInventoryItemInstance* ItemInstance= InventoryManagerComponent -> AddItemDefinition(GlobalWeaponDataAsset -> ID_Reward, SlotIndex);
	// if (!ItemInstance)return;
	// QuickBarComp -> AddItemToSlot(SlotIndex, ItemInstance);
	// QuickBarComp -> SetActiveSlotIndex(SlotIndex);
}

void UNeonBlueprintFunctionLibrary::PrintStringAdvanced(
	const UObject* WorldContextObject,
	const FString& InString,
	bool bPrintToScreen,
	bool bPrintToLog,
	bool bEnableInShipping,
	bool bEnableInTest,
	FLinearColor TextColor,
	float Duration,
	const FName Key)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	//Shipping和Test模式 & 用户未明确启用时，不做任何事
	if (!(bEnableInShipping || bEnableInTest))
	{
		return;
	}
#endif

UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	FString Prefix;
	if (World)
	{
		if (World->WorldType == EWorldType::PIE)
		{
			switch(World->GetNetMode())
			{
				case NM_Client:
					// GPlayInEditorID 0 is always the server, so 1 will be first client.
					// You want to keep this logic in sync with GeneratePIEViewportWindowTitle and UpdatePlayInEditorWorldDebugString
					Prefix = FString::Printf(TEXT("Client %d: "), UE::GetPlayInEditorID());
					break;
				case NM_DedicatedServer:
				case NM_ListenServer:
					Prefix = FString::Printf(TEXT("Server: "));
					break;
				case NM_Standalone:
					break;
			}
		}
	}
	
	const FString FinalDisplayString = Prefix + InString;
	FString FinalLogString = FinalDisplayString;

	static const FBoolConfigValueHelper DisplayPrintStringSource(TEXT("Kismet"), TEXT("bLogPrintStringSource"), GEngineIni);
	if (DisplayPrintStringSource)
	{
		const FString SourceObjectPrefix = FString::Printf(TEXT("[%s] "), *GetNameSafe(WorldContextObject));
		FinalLogString = SourceObjectPrefix + FinalLogString;
	}

	if (bPrintToLog)
	{
		UE_LOG(LogBlueprintUserMessages, Log, TEXT("%s"), *FinalLogString);
		
		APlayerController* PC = (WorldContextObject ? UGameplayStatics::GetPlayerController(WorldContextObject, 0) : NULL);
		ULocalPlayer* LocalPlayer = (PC ? Cast<ULocalPlayer>(PC->Player) : NULL);
		if (LocalPlayer && LocalPlayer->ViewportClient && LocalPlayer->ViewportClient->ViewportConsole)
		{
			LocalPlayer->ViewportClient->ViewportConsole->OutputText(FinalDisplayString);
		}
	}
	else
	{
		UE_LOG(LogBlueprintUserMessages, Verbose, TEXT("%s"), *FinalLogString);
	}

	// Also output to the screen, if possible
	if (bPrintToScreen)
	{
		if (GAreScreenMessagesEnabled)
		{
			if (GConfig && Duration < 0)
			{
				GConfig->GetFloat( TEXT("Kismet"), TEXT("PrintStringDuration"), Duration, GEngineIni );
			}
			uint64 InnerKey = -1;
			if (Key != NAME_None)
			{
				InnerKey = GetTypeHash(Key);
			}
			GEngine->AddOnScreenDebugMessage(InnerKey, Duration, TextColor.ToFColor(true), FinalDisplayString);
		}
		else
		{
			UE_LOG(LogBlueprint, VeryVerbose, TEXT("Screen messages disabled (!GAreScreenMessagesEnabled).  Cannot print to screen."));
		}
	}
}

UObject* UNeonBlueprintFunctionLibrary::GetClassDefaultObject(UClass* Class)
{
	return Class ? Class->GetDefaultObject() : nullptr;
}

FString UNeonBlueprintFunctionLibrary::NeonGetComputerName()
{
	return FPlatformProcess::ComputerName();
}

void UNeonBlueprintFunctionLibrary::InitPerspective(AActor* TargetActor)
{
	if (!IsValid(TargetActor)) return;

	ACharacter* Character = Cast<ACharacter>(TargetActor);
	if (!Character && IsValid(TargetActor->GetInstigator()))
	{
		Character = Cast<ACharacter>(TargetActor->GetInstigator());
	}

	if (!Character) return;

	const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
	if (!Settings) return;

	if (Character->IsLocallyControlled())
	{
		if (!Settings->FirstPersonEvent.IsNull())
		{
			UAkGameplayStatics::PostEvent(
				Settings->FirstPersonEvent.LoadSynchronous(),
				TargetActor,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
	else
	{
		if (!Settings->SecondPersonEvent.IsNull())
		{
			UAkGameplayStatics::PostEvent(
				Settings->SecondPersonEvent.LoadSynchronous(),
				TargetActor,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
}

bool UNeonBlueprintFunctionLibrary::IsValidSoftObject(const TSoftObjectPtr<UObject>& SoftObjectReference)
{
	return SoftObjectReference.IsValid();
}

float UNeonBlueprintFunctionLibrary::BP_GetSectionLength(const UAnimMontage* Montage, int32 SectionIndex)
{
	return Montage ? Montage->GetSectionLength(SectionIndex) : -1.f;
}

FTimerHandle UNeonBlueprintFunctionLibrary::BP_SetTimerByNameWithStruct(
	UObject* Object,
	FName FunctionName,
	FInstancedStruct PassStruct,
	float Time,
	bool bLooping,
	float InitialStartDelay)
{
	if (!IsValid(Object))
	{
		return FTimerHandle();
	}

	if (!IsValid(Object->GetWorld()))
	{
		return FTimerHandle();
	}
	
	FTimerHandle TimerHandle;
	FTimerDelegate TimerDelegate;
	
	TimerDelegate.BindUFunction(Object, FunctionName, PassStruct);
	Object->GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDelegate, Time, bLooping, InitialStartDelay);
	return TimerHandle;
}

void UNeonBlueprintFunctionLibrary::K2_SortInstancedStruct(TArray<FInstancedStruct>& StructArray, const FOnNeonSortInstancedStructEvent& SortEvent)
{
	StructArray.Sort([SortEvent](const FInstancedStruct& A, const FInstancedStruct& B)->bool
	{
		if (SortEvent.IsBound())
		{
			return SortEvent.Execute(A, B);
		}
		
		return false;
	});
}

APlayerController* UNeonBlueprintFunctionLibrary::GetLocalPlayerController(const UObject* WorldContextObject)
{
	return UGameplayStatics::GetPlayerController(WorldContextObject, 0);
}

bool UNeonBlueprintFunctionLibrary::IsDedicatedServerByObject(const UObject* WorldContextObject)
{
	return UKismetSystemLibrary::IsDedicatedServer(WorldContextObject);
}

UActorComponent* UNeonBlueprintFunctionLibrary::GetComponentByTag(AActor* Actor, TSubclassOf<UActorComponent> ComponentClass, FName Tag, bool bIncludeFromChildActors)
{
	TInlineComponentArray<UActorComponent*> ComponentsByClass;
	Actor->GetComponents(ComponentClass, ComponentsByClass, bIncludeFromChildActors);
	
	for (UActorComponent* Component : ComponentsByClass)
	{
		if (Component->ComponentHasTag(Tag))
		{
			return Component;
		}
	}
	return nullptr;
}

ALyraCharacter* UNeonBlueprintFunctionLibrary::GetCharacterByPlayerUID(UObject* WorldContext,const int64& PlayerUID)
{
	if (!WorldContext) return nullptr;
	
	UWorld* World = WorldContext->GetWorld();
	if (!World) return nullptr;

	AGameStateBase* GS = World->GetGameState();
	if (!GS) return nullptr;

	// 遍历所有 PlayerState
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS) continue;

		if (ALyraPlayerState* LPS = Cast<ALyraPlayerState>(PS))
		{
			if (LPS->GetPlayerUID() == PlayerUID)
			{
				if (APlayerController* PC = LPS->GetPlayerController())
				{
					return Cast<ALyraCharacter>(PC->GetPawn());
				}
			}
		}
	}
	return nullptr;
}

void UNeonBlueprintFunctionLibrary::SetActorInstigator(AActor* TargetActor, APawn* NewInstigator)
{
	if (IsValid(TargetActor))
	{
		TargetActor->SetInstigator(NewInstigator);
	}
}

bool UNeonBlueprintFunctionLibrary::IsLocalPlayerByUID(UObject* WorldContext, const int64& PlayerUID)
{
	if (!WorldContext) return false;

	UWorld* World = WorldContext->GetWorld();
	if (!World) return false;

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController()) return false;

	ALyraPlayerState* LPS = PC->GetPlayerState<ALyraPlayerState>();
	if (!LPS) return false;

	return LPS->GetPlayerUID() == PlayerUID;
}

#pragma region HeroSkill
ANeonTrainBase* UNeonBlueprintFunctionLibrary::GetTrainActor(const UObject* WorldContextObject)
{
	ANeonTrainBase* TrainActor = nullptr;
	TArray<AActor*> TrainActors;
	UGameplayStatics::GetAllActorsOfClass(WorldContextObject, ANeonTrainBase::StaticClass(), TrainActors);
	if (!TrainActors.IsEmpty())
	{
		TrainActor = Cast<ANeonTrainBase>(TrainActors[0]);
	}
	return TrainActor;
}

int32 UNeonBlueprintFunctionLibrary::GetPlayerIndex(APlayerController* InPlayerController)
{
	int32 PlayerIndex = -1;
	if (!InPlayerController->IsValidLowLevel())
		return PlayerIndex;

	const APlayerState* PlayerState = InPlayerController->GetPlayerState<APlayerState>();
	if (!PlayerState->IsValidLowLevel())
		return PlayerIndex;

	const FString PlayerName = PlayerState->GetPlayerName();
	const bool bIsPlayerNameNotEmpty = PlayerName.Len() > 0;
	const FString PlayerIdxString = UKismetStringLibrary::GetSubstring(PlayerName, PlayerName.Len() - 1, 1);
	if (bIsPlayerNameNotEmpty && UKismetStringLibrary::IsNumeric(PlayerIdxString))
	{
		PlayerIndex = UKismetStringLibrary::Conv_StringToInt(PlayerIdxString);
	}
	return PlayerIndex;
}

int32 UNeonBlueprintFunctionLibrary::GetHeroSkillIDFromPC(APlayerController* PlayerController, ENeonHeroSkillType InSkillType)
{
	if (IsValid(PlayerController))
	{
		if (UNeonPlayerRespawnComponent* PlayerRespawnComponent = PlayerController->FindComponentByClass<UNeonPlayerRespawnComponent>())
		{
			return PlayerRespawnComponent->GetSkillID(InSkillType);
		}
	}

	return INDEX_NONE;
}

int32 UNeonBlueprintFunctionLibrary::GetHeroSkillIDFromPS(ALyraPlayerState* LyraPS, ENeonHeroSkillType InSkillType)
{
	if (LyraPS)
	{
		int64 TargetUUID = LyraPS->GetPlayerUID();
		if (UNeonDsLogicSubsystem* DsLoginSub = UNeonDsLogicSubsystem::Get(LyraPS->GetWorld()))
		{
			int32 ReplaceableSkillID = 0;
			int32 UltimateSkillID = 0;
			if (bool bFind = DsLoginSub->GetRoomMemberInfoSkillIdById(TargetUUID,ReplaceableSkillID,UltimateSkillID))
			{
				UE_LOG(LogTemp, Log, TEXT("UNeonPlayerRespawnComponent::GetSkillIdFromPS Data: PlayerUUID=%lld ReplaceableSkillID=%d UltimateSkillID=%d"), TargetUUID, ReplaceableSkillID, UltimateSkillID);
				switch (InSkillType)
				{
				case ENeonHeroSkillType::HST_Replaceable:
					return ReplaceableSkillID;
				case ENeonHeroSkillType::HST_Ultimate:
					return UltimateSkillID;
				default:
					break;
				}
			}
		}
	}

	return INDEX_NONE;
}

// 计算几何中心点
FVector UNeonBlueprintFunctionLibrary::CalculateCentroid(const TArray<FVector>& Points)
{
	if (Points.IsEmpty())
	{
		return FVector::ZeroVector;
	}

	FVector Sum(0.0f, 0.0f, 0.0f);
	for (const FVector& Point : Points)
	{
		Sum += Point;
	}
	return Sum / Points.Num();
}

FVector UNeonBlueprintFunctionLibrary::GetAIPawnCenterPoint(AActor* Target)
{
	if (Target)
	{
		if (ANeonAICharacter* AIPawn = Cast<ANeonAICharacter>(Target))
		{
			auto MeshComp = AIPawn->GetMesh();
			if (IsValid(MeshComp) && MeshComp->DoesSocketExist("Socket_CenterPoint"))
			{
				// 获取指定骨骼插槽的位置
				return MeshComp->GetSocketLocation("Socket_CenterPoint");
			}
		}

		return Target->GetActorLocation();
	}

	return FVector::ZeroVector;
}

bool UNeonBlueprintFunctionLibrary::CalculateRandomImpactPoint(UWorld* World, const FHitResult& InHitResult, float RandomRadius, FVector& OutImpartPoint,const TArray<AActor*>& IgnoreActors)
{
	if (World && RandomRadius>0.0f && InHitResult.bBlockingHit)
	{
		// 1. 定义锥体的轴线方向, 从领域介质指向怪物
		const FVector AxisDirection = (InHitResult.ImpactPoint - InHitResult.TraceStart).GetSafeNormal();
		// 沿着轴向方向, 延长1米
		const FVector InitImpactPoint = InHitResult.ImpactPoint + AxisDirection*100.0f;

		// 2. 建立一个垂直于轴线的坐标系 (也就是底面所在的平面)
		FVector PlaneX, PlaneY;
		AxisDirection.FindBestAxisVectors(PlaneX, PlaneY);

		// 3. 在底面圆内生成一个随机2D点
		const FVector2D RandomPointInCircle = FMath::RandPointInCircle(RandomRadius);

		// 4. 将2D随机点转换到3D空间，并加到圆心B上，得到最终世界坐标 公式: 圆心 + X轴方向*随机X值 + Y轴方向*随机Y值
		const FVector FinalPoint = InitImpactPoint + (PlaneX*RandomPointInCircle.X) + (PlaneY*RandomPointInCircle.Y);

		// 5. 执行第二次射线检测
		FHitResult FinalHitResult;
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
		TraceParams.bReturnPhysicalMaterial = true;
		TraceParams.AddIgnoredActors(IgnoreActors);
		bool bFinalHit = World->LineTraceSingleByChannel(
			FinalHitResult,
			InHitResult.TraceStart,
			FinalPoint,
			ECC_Visibility,
			TraceParams
		);

		if (bFinalHit)
		{
			OutImpartPoint = FinalHitResult.ImpactPoint;
			return true;
		}
	}

	// 返回原先的受击点
	OutImpartPoint = InHitResult.ImpactPoint;
	return false;
}
#pragma endregion

#pragma region NeonWeapon
ECollisionChannel UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(FCollisionQueryParams& TraceParams,
	bool bIsSimulated,bool bIsMulti)
{
	if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
	{
		if (bIsMulti)
		{
			return GlobalSettings->BulletCollisionMultiChannel;
		}
		else
		{
		return GlobalSettings->BulletCollisionChannel;
		}
	}
	return Lyra_TraceChannel_Weapon;
}

ECollisionChannel UNeonBlueprintFunctionLibrary::GetBulletCollisionChannel(bool bIsMulti)
{
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), true);
	return DetermineBulletCollisionChannel(TraceParams, false, bIsMulti);
}

void UNeonBlueprintFunctionLibrary::NeonShootWeaponMultiTrace(UObject* WorldContext, const FVector& StartTrace,
                                                              const FVector& EndTrace,
                                                              float SweepRadius, bool bIsSimulated,
                                                              TArray<FHitResult>& OutHitResults,
                                                              TArray<TWeakObjectPtr<const AActor>>& IgnoreActors)
{
	TArray<FHitResult> HitResults;

	if (!WorldContext)
	{
		return;
	}

	UWorld* PlayWorld = WorldContext->GetWorld();
	if (!PlayWorld)
	{
		return;
	}
	
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
	TraceParams.bReturnPhysicalMaterial = true;
	TraceParams.AddIgnoredActors(IgnoreActors);
	//TraceParams.bDebugQuery = true;

	const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
		TraceParams, bIsSimulated,true
		);

	if (SweepRadius > 0.0f)
	{
		PlayWorld->SweepMultiByChannel(HitResults, StartTrace, EndTrace, FQuat::Identity, TraceChannel,
		                               FCollisionShape::MakeSphere(SweepRadius), TraceParams);
	}
	else
	{
		PlayWorld->LineTraceMultiByChannel(HitResults, StartTrace, EndTrace, TraceChannel, TraceParams);
	}

	if (HitResults.Num() > 0)
	{
		// Filter the output list to prevent multiple hits on the same actor;
		// this is to prevent a single bullet dealing damage multiple times to
		// a single actor if using an overlap trace
		for (FHitResult& CurHitResult : HitResults)
		{
			auto Pred = [&CurHitResult](const FHitResult& Other)
			{
				return Other.HitObjectHandle == CurHitResult.HitObjectHandle;
			};

			if (!OutHitResults.ContainsByPredicate(Pred))
			{
				OutHitResults.Add(CurHitResult);
			}
		}
	}
}

bool UNeonBlueprintFunctionLibrary::NeonShootWeaponSingleTrace(UObject* WorldContext, const FVector& StartTrace,
                                                               const FVector& EndTrace, float SweepRadius,
                                                               bool bIsSimulated, FHitResult& HitResult,
                                                               TArray<TWeakObjectPtr<const AActor>>& IgnoreActors)
{
	if (!WorldContext)
	{
		return false;
	}

	UWorld* PlayWorld = WorldContext->GetWorld();
	if (!PlayWorld)
	{
		return false;
	}

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
	TraceParams.bReturnPhysicalMaterial = true;
	TraceParams.AddIgnoredActors(IgnoreActors);
	//TraceParams.bDebugQuery = true;

	const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
		TraceParams, bIsSimulated);

	if (SweepRadius > 0.0f)
	{
		PlayWorld->SweepSingleByChannel(HitResult, StartTrace, EndTrace, FQuat::Identity, TraceChannel,
		                                FCollisionShape::MakeSphere(SweepRadius), TraceParams);
	}
	else
	{
		PlayWorld->LineTraceSingleByChannel(HitResult, StartTrace, EndTrace, TraceChannel, TraceParams);
	}

	if (HitResult.bBlockingHit)
	{
		return true;
	}
	return false;
}

void UNeonBlueprintFunctionLibrary::GetRandomEnemiesInSector(UWorld* World,ANeonCharacterBase* Character,FVector WeaponForward,float SectorHalfAngleDeg, float SectorRadius,
	int32 NumToSelect, FVector StartPos, TArray<FVector>& OutHitVectors)
{
   OutHitVectors.Reset();
    if (!World || !IsValid(Character) || NumToSelect <= 0) return;

    FVector CharacterLoc = Character->GetActorLocation();

    // 1. 场景重叠检测
    TArray<FOverlapResult> Overlaps;
    FCollisionQueryParams Params(TEXT("EnemyDetect"), false, Character);
    // 建议使用 ObjectQueryParams 以提高效率
    FCollisionObjectQueryParams ObjectParams(ECC_Pawn); 

    World->OverlapMultiByObjectType(
        Overlaps,
        CharacterLoc,
        FQuat::Identity,
        ObjectParams,
        FCollisionShape::MakeSphere(SectorRadius),
        Params
    );

    // 2. 筛选扇区内唯一的合法 AI 敌人
    // 使用 TMap 存储 Actor 及其 SkeletalMesh，避免重复查找和 GetComponent
    TMap<AActor*, USkeletalMeshComponent*> ValidEnemyMap;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        AActor* Actor = Overlap.GetActor();
        if (!Actor || Actor == Character || ValidEnemyMap.Contains(Actor)) continue;

        if (Actor->IsA(ANeonAICharacter::StaticClass()))
        {
            // 扇区检查
            if (IsActorInSector(CharacterLoc, WeaponForward, Actor->GetActorLocation(), SectorHalfAngleDeg))
            {
                if (auto* SMC = Actor->FindComponentByClass<USkeletalMeshComponent>())
                {
                    ValidEnemyMap.Add(Actor, SMC);
                }
            }
        }
    }

    if (ValidEnemyMap.Num() == 0) return;

    // 3. 准备随机目标列表
    TArray<AActor*> EnemyList;
    ValidEnemyMap.GetKeys(EnemyList);
    Algo::RandomShuffle(EnemyList);

    // 存储每个敌人当前爬取到的骨骼位置，用于 Case B 的多点提取
    struct FEnemyTracking
    {
        USkeletalMeshComponent* Mesh;
        FName CurrentBone;
    };
    TArray<FEnemyTracking> ActiveTrackers;

    // 4. 第一轮提取：每个敌人提取一个最近点（物理资产上的最近点）
    for (AActor* Enemy : EnemyList)
    {
        USkeletalMeshComponent* SMC = ValidEnemyMap[Enemy];
        FClosestPointOnPhysicsAsset ClosestPoint;
        
        if (SMC->GetClosestPointOnPhysicsAsset(StartPos, ClosestPoint, true))
        {
            OutHitVectors.Add(ClosestPoint.ClosestWorldPosition);
            
            // 记录此人信息，以备后续需要更多点
            ActiveTrackers.Add({SMC, ClosestPoint.BoneName});
            
            if (OutHitVectors.Num() >= NumToSelect) break;
        }
    }

    // 5. 第二轮提取：如果点数不够，开始向上爬取骨骼链
    if (OutHitVectors.Num() < NumToSelect && ActiveTrackers.Num() > 0)
    {
        int32 AttemptCount = 0;
        const int32 MaxAttempts = 20; // 防止陷入极深骨骼链或死循环

        while (OutHitVectors.Num() < NumToSelect && AttemptCount < MaxAttempts)
        {
            bool bAnyBoneAddedInThisRound = false;

            for (FEnemyTracking& Tracker : ActiveTrackers)
            {
                if (OutHitVectors.Num() >= NumToSelect) break;

                FName ParentBoneName = Tracker.Mesh->GetParentBone(Tracker.CurrentBone);
                if (ParentBoneName != NAME_None)
                {
                    FVector ParentLoc = Tracker.Mesh->GetBoneLocation(ParentBoneName, EBoneSpaces::WorldSpace);
                    OutHitVectors.Add(ParentLoc);
                    
                    Tracker.CurrentBone = ParentBoneName;
                    bAnyBoneAddedInThisRound = true;
                }
            }

            // 如果这一轮遍历下来没有任何一个敌人能提供更多骨骼，提前退出
            if (!bAnyBoneAddedInThisRound) break;
            AttemptCount++;
        }
    }
}

bool UNeonBlueprintFunctionLibrary::IsActorInSector(const FVector& Origin, const FVector& Forward,
	const FVector& Target, float SectorHalfAngleDeg)
{
	FVector DirToTarget = (Target - Origin).GetSafeNormal();
	float Dot = FVector::DotProduct(Forward, DirToTarget);
	float CosAngle = FMath::Cos(FMath::DegreesToRadians(SectorHalfAngleDeg));
	return Dot >= CosAngle;
}

bool UNeonBlueprintFunctionLibrary::NeonOverlapAnyByWeaponTraceChannel(UObject* WorldContext, const FVector& OverlapLocation,
                                                                       const FCollisionShape& OverlapShape, const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors)
{
	if (!WorldContext)
	{
		return false;
	}

	UWorld* PlayWorld = WorldContext->GetWorld();
	if (!PlayWorld)
	{
		return false;
	}
	
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActors(IgnoreActors);

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
	const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
		TraceParams, false);

	TArray<FOverlapResult> OverlapResults;

	// 执行OverlapMulti检测
	bool bHasOverlap = PlayWorld->OverlapMultiByChannel(
		OverlapResults,        // 输出：存储所有重叠结果
		OverlapLocation,       // 检测中心点
		FQuat::Identity,       // 旋转
		TraceChannel,          // 碰撞通道
		OverlapShape,          // 碰撞形状
		QueryParams            // 合并后的查询参数
	);

	return PlayWorld->OverlapAnyTestByChannel(OverlapLocation, FQuat::Identity,
		TraceChannel, OverlapShape, QueryParams);
}

void UNeonBlueprintFunctionLibrary::NeonOverlapMultiByObjectType(UObject* WorldContext,
	TArray<FOverlapResult>& OutOverlapResults, const FVector& OverlapLocation, const FCollisionShape& OverlapShape,
	const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors, TEnumAsByte<ECollisionChannel> ObjectType)
{
	if (!WorldContext)
	{
		return;
	}

	UWorld* PlayWorld = WorldContext->GetWorld();
	if (!PlayWorld)
	{
		return;
	}
	
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActors(IgnoreActors);

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
	const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
		TraceParams, false);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ObjectType);
	
	PlayWorld->OverlapMultiByObjectType(
		OutOverlapResults,
		OverlapLocation,
		FQuat::Identity,
		ObjectParams,
		OverlapShape,
		QueryParams
		);
}

void UNeonBlueprintFunctionLibrary::NeonShootWeaponOverlapMultiByChannel(UObject* WorldContext,
	TArray<FOverlapResult>& OutOverlapResults, const FVector& OverlapLocation, const FCollisionShape& OverlapShape,
	const TArray<TWeakObjectPtr<const AActor>>& IgnoreActors)
{
	if (!WorldContext)
	{
		return;
	}

	UWorld* PlayWorld = WorldContext->GetWorld();
	if (!PlayWorld)
	{
		return;
	}
	
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex=*/ true);
	QueryParams.AddIgnoredActors(IgnoreActors);

	const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
		QueryParams, false);
	
	PlayWorld->OverlapMultiByChannel(
		OutOverlapResults,
		OverlapLocation,
		FQuat::Identity,
		TraceChannel,
		OverlapShape,
		QueryParams
	);
}

UAnimMontage* UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(
	const UChooserTable* InAnimationChooser, FNeonWeaponMontageInFilter& InHitFilter,
	FNeonWeaponMontageOutFilter& InOutFilter)
{
	if (!InAnimationChooser)
	{
		return nullptr;
	}

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InHitFilter);
	EvaluationContext.AddStructParam(InOutFilter);
	EvaluationContext.AddObjectParam(InHitFilter.Owner);

	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, InAnimationChooser,
								   FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
								   {
									   if (InResult && (InResult->IsA(UAnimationAsset::StaticClass())))
									   {
										   Result = InResult;
										   return FObjectChooserBase::EIteratorStatus::Stop;
									   }
									   return FObjectChooserBase::EIteratorStatus::Continue;
								   }));
	return Cast<UAnimMontage>(Result);
}

UAnimMontage* UNeonBlueprintFunctionLibrary::EvalAnimFromSwitchWeaponMontageFilter(
	const UChooserTable* InAnimationChooser, FNeonSwitchWeaponMontageInFilter& InHitFilter,
	FNeonWeaponMontageOutFilter& InOutFilter)
{
	return EvaluateFromHitFilterGeneric<FNeonSwitchWeaponMontageInFilter, FNeonWeaponMontageOutFilter, UAnimMontage>(InAnimationChooser, InHitFilter, InOutFilter);;
}

UFXSystemComponent* UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(const UObject* WorldContextObject,
                                                                            UFXSystemAsset* FXSystemAsset,
                                                                            FVector Location, FRotator Rotation,
                                                                            FVector Scale, bool bAutoDestroy)
{
	if (auto NiagaraSystem = Cast<UNiagaraSystem>(FXSystemAsset))
	{
		return UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContextObject, NiagaraSystem, Location, Rotation,
		                                                      Scale, bAutoDestroy, true,
		                                                      bAutoDestroy
			                                                      ? ENCPoolMethod::AutoRelease
			                                                      : ENCPoolMethod::ManualRelease);
	}
	return nullptr;
}

UFXSystemComponent* UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(UFXSystemAsset* FXSystemAsset,
                                                                          USceneComponent* AttachToComponent,
                                                                          FName AttachPointName, FVector Location,
                                                                          FRotator Rotation,
                                                                          EAttachLocation::Type LocationType,
                                                                          bool bAutoDestroy)
{
	if (auto NiagaraSystem = Cast<UNiagaraSystem>(FXSystemAsset))
	{
		return UNiagaraFunctionLibrary::SpawnSystemAttached(NiagaraSystem, AttachToComponent,
		                                                    AttachPointName, Location, Rotation, LocationType,
		                                                    bAutoDestroy, true, bAutoDestroy
				                                                    ? ENCPoolMethod::AutoRelease
				                                                    : ENCPoolMethod::ManualRelease);
	}
	return nullptr;
}

void UNeonBlueprintFunctionLibrary::NeonShootWeaponHitNotify(UNeonWeaponStateComponent* WeaponStateComponent,
	UNeonShootWeaponInstance* WeaponInstance,AActor* HitActor)
{
	if (!WeaponStateComponent || !WeaponInstance || !HitActor) return;
	// //判断hit的是不是Character 是 → 反馈
	// if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(HitActor))
	// {
	// 	WeaponStateComponent->OnWeaponHitNotify(WeaponInstance, NeonCharacter);
	// }
	// //CE临时方案判断是不是蘑菇
	// else if (ANeonAISceneDestroyable* Destroyable = Cast<ANeonAISceneDestroyable>(HitActor))
	// {
	// 	if (UNeonBlueprintFunctionLibrary::GetBlueprintBaseName(Destroyable) == TEXT("BP_ASNeonTaskFogActor"))
	// 	{
	// 		WeaponStateComponent->OnWeaponHitNotify(WeaponInstance, HitActor);
	// 	}
	// }
	
	if (INeonDamageHandlerInterface* NeonDamageHandlerInterface = Cast<INeonDamageHandlerInterface>(HitActor))
	{
		if (NeonDamageHandlerInterface -> CanWeaponReceiveHitNotify())
		{
			WeaponStateComponent->OnWeaponHitNotify(WeaponInstance, HitActor);
		}
	}
}

void UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(UFXSystemComponent* FX,float DelayTime)
{
	if (IsValid(FX))
	{
		if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(FX))
		{
			if (Niagara -> PoolingMethod == ENCPoolMethod::FreeInPool)
			{
				return;
			}
			
			UWorld* World = Niagara->GetWorld();
			if (DelayTime > 0.f && World)
			{
				Niagara -> Deactivate();
				FTimerHandle TimerHandle;
				TWeakObjectPtr<UNiagaraComponent> WeakNiagara = Niagara;
				World->GetTimerManager().SetTimer(TimerHandle, [WeakNiagara]()
				{
					if (WeakNiagara.IsValid())
					{
						WeakNiagara->DeactivateImmediate();
						WeakNiagara->ReleaseToPool();
					}
				}, DelayTime, false);
			}
			else
			{
				Niagara->DeactivateImmediate();
				Niagara->ReleaseToPool();
			}
		}
	}
}

UFXSystemComponent* UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(UFXSystemAsset* FXAsset,
	USceneComponent* AttachMesh, FName SocketName, float LifeTime, float DelayReleaseTime,FVector Location, FRotator Rotation,
	EAttachLocation::Type LocationRule)
{
	if (!IsValid(FXAsset) || !IsValid(AttachMesh))
	{
		return nullptr;
	}

	UWorld* World = AttachMesh->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// 生成特效
	TWeakObjectPtr<UFXSystemComponent> FXComponent = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAttached(
		FXAsset,
		AttachMesh,
		SocketName,
		Location,
		Rotation,
		LocationRule,
		false
	);

	if (FXComponent.IsValid() && LifeTime > 0.f)
	{
		// 创建定时器回收特效
		FTimerHandle AutoReleaseTimerHandle;
		World->GetTimerManager().SetTimer(
			AutoReleaseTimerHandle,
			[FXComponent,DelayReleaseTime]()
			{
				if (FXComponent.IsValid())
				{
					UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(FXComponent.Get(),DelayReleaseTime);
				}
			},
			LifeTime,
			false
		);
	}

	return FXComponent.Get();
}

UFXSystemComponent* UNeonBlueprintFunctionLibrary::SpawnLocationAutoReleaseFX(const UObject* WorldContextObject,
	UFXSystemAsset* FXAsset, const FVector& Location, const FRotator& Rotation, float LifeTime, float DelayReleaseTime,
	const FVector& Scale)
{
	if (!IsValid(FXAsset) || !WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// 生成特效
	TWeakObjectPtr<UFXSystemComponent> FXComponent = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(
		World,
		FXAsset,
		Location,
		Rotation,
		Scale,
		false
	);

	if (FXComponent.IsValid() && LifeTime > 0.f)
	{
		// 创建定时器回收特效
		FTimerHandle AutoReleaseTimerHandle;
		World->GetTimerManager().SetTimer(
			AutoReleaseTimerHandle,
			[FXComponent, DelayReleaseTime]()
			{
				if (FXComponent.IsValid())
				{
					UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(FXComponent.Get(), DelayReleaseTime);
				}
			},
			LifeTime,
			false
		);
	}

	return FXComponent.Get();
}

bool UNeonBlueprintFunctionLibrary::CheckGASpecIsActiveByAssetTag(UAbilitySystemComponent* ASC,
	const FGameplayTag& AssetTag,UObject* SourceObject)
{
	if (IsValid(ASC))
	{
		for (const FGameplayAbilitySpec& AbilitySpec : ASC->GetActivatableAbilities())
		{
			if (AbilitySpec.Ability && AbilitySpec.SourceObject == SourceObject && AbilitySpec.Ability->GetAssetTags().HasTag(AssetTag))
			{
				return AbilitySpec.IsActive();
			}
		}
	}
	return false;
}

TArray<int32> UNeonBlueprintFunctionLibrary::GetCurrentActiveWeaponBulletItemIDList(ALyraCharacter* TargetCharacter)
{
	TArray<int32> ResultList;
	if (IsValid(TargetCharacter))
	{
		if (UNeonGlobalWeaponDataAsset* NeonGlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(TargetCharacter))
		{
			if (UNeonWeaponStateComponent* WeaponStateComponent = TargetCharacter->GetWeaponStateComponent())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance =Cast<UNeonShootWeaponInstance>(WeaponStateComponent->GetActiveEquipItemInstance()))
				{
					if (UNeonShootWeaponDataAsset* WeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						if (WeaponDataAsset -> WeaponBulletType == ENeonWeaponBulletType::Light)
						{
							return NeonGlobalWeaponDataAsset -> LightBulletLevelPriority;
						}
						else
						{
							return NeonGlobalWeaponDataAsset -> HeavyBulletLevelPriority;
						}
					}
				}
			}
		}
		
	}
	return ResultList;
}

USkeletalMeshComponent* UNeonBlueprintFunctionLibrary::GetCurrentMainHandActiveEquipmentSkeletalMesh(
	ALyraCharacter* TargetCharacter)
{
	if (IsValid(TargetCharacter))
	{
		if (ULyraEquipmentManagerComponent* EquipmentManagerComponent = TargetCharacter->GetEquipmentManagerComponent())
		{
			if (ULyraWeaponInstance* WeaponInstance = Cast<ULyraWeaponInstance>(EquipmentManagerComponent->GetMainHandActiveEquipmentInstance()))
			{
				if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(WeaponInstance -> GetShowActor()))
				{
					return ShowActor -> GetShowSkeletalMesh();
				}
			}
		}
	}
		return nullptr;
}

TMap<int32, int32> UNeonBlueprintFunctionLibrary::GetAllBulletBoxItemID(UObject* WorldContext)
{
	TMap<int32, int32> BulletBoxID;
	if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(WorldContext))
	{
		for (int32 BulletLevelID : GlobalWeaponDataAsset->LightBulletLevelPriority)
		{
			BulletBoxID.Add(BulletLevelID, 1);
		}
		
		for (int32 BulletLevelID : GlobalWeaponDataAsset->HeavyBulletLevelPriority)
		{
			BulletBoxID.Add(BulletLevelID, 1);
		}
	}
	return BulletBoxID;
}

void UNeonBlueprintFunctionLibrary::GetCurrentMagazineItemIDExtraAdd(UObject* WorldContext,int32 ItemID, float& BulletLevelDamageMultiplier,
	int32& AttackLevelAdd)
{
	BulletLevelDamageMultiplier = 1.f;
	AttackLevelAdd = 0;
	if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(WorldContext))
	{
		if (GlobalWeaponDataAsset->BulletLevelConfig.Contains(ItemID))
		{
			BulletLevelDamageMultiplier = GlobalWeaponDataAsset->BulletLevelConfig[ItemID].
				DamageMultiplier;
			AttackLevelAdd = GlobalWeaponDataAsset->BulletLevelConfig[ItemID].AttackLevelAdd;
		}
	}
}

FString UNeonBlueprintFunctionLibrary::PrintLyraCharacterASCGameplayTags(ALyraCharacter* Character,
	const ULyraGameplayAbility* GA, const FGameplayTagContainer* ActivationRequired,
	const FGameplayTagContainer* ActivationBlocked)
{
	if (!IsValid(Character))
	{
		return FString(TEXT("Invalid Character"));
	}

	if (!IsValid(GA))
	{
		return FString(TEXT("Invalid GA"));
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Character);
	if (!LyraCharacter)
	{
		return FString(TEXT("Not a LyraCharacter"));
	}

	ULyraAbilitySystemComponent* ASC =Cast<ULyraAbilitySystemComponent>(LyraCharacter->GetAbilitySystemComponent());
	if (!ASC)
	{
		return FString(TEXT("No ASC found"));
	}
	FString Result = GetNameSafe(GA) + TEXT("\n");
	Result = TEXT("OwnTags:");
	FGameplayTagContainer OwnTags;
	ASC->GetOwnedGameplayTags(OwnTags);
	Result += OwnTags.ToStringSimple() + TEXT("\n");

	Result += TEXT("BlockTags:");
	FGameplayTagContainer BlockTags;
	ASC->GetBlockedAbilityTags(BlockTags);
	Result += BlockTags.ToStringSimple() + TEXT("\n");

	FGameplayTagContainer AllActiveAndAdditionalRequiredTags;
	FGameplayTagContainer AllActiveAndAdditionalBlockedTags;
	if (ActivationRequired != nullptr)
	{
		AllActiveAndAdditionalRequiredTags.AppendTags(*ActivationRequired);
	}
	if (ActivationBlocked != nullptr)
	{
		AllActiveAndAdditionalBlockedTags.AppendTags(*ActivationBlocked);
	}
	
	if (ASC)
	{
		ASC->GetAdditionalActivationTagRequirements(GA -> GetAssetTags(), AllActiveAndAdditionalRequiredTags, AllActiveAndAdditionalBlockedTags);
	}
	
	Result += TEXT("AllActiveAndAdditionalRequiredTags:");
	Result += AllActiveAndAdditionalRequiredTags.ToStringSimple() + TEXT("\n");

	Result += TEXT("AllActiveAndAdditionalBlockedTags:");
	Result += AllActiveAndAdditionalBlockedTags.ToStringSimple() + TEXT("\n");

	Result += TEXT("AllActiveGAAndAssetTags:");
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.IsActive() && Spec.Ability)
		{
			Result += Spec.Ability->GetAssetTags().ToStringSimple() + TEXT("**--**");
			Result += Spec.Ability.GetName() + TEXT("##--##");
		}
	}
	
	return Result;
}

int32 UNeonBlueprintFunctionLibrary::GetItemMaxDurability(int32 ItemID)
{
	if (const FTableCfg_Item* ItemConifg = GetFItemConfigByItemID(ItemID))
	{
		return ItemConifg -> MaxDurability;
	}
	return 0;
}

float UNeonBlueprintFunctionLibrary::GetCurveVectorLength(UCurveVector* CurveVector, int AxisIndex)
{
	if (!CurveVector)
	{
		return 0.f;
	}
    
	// 轴索引必须在0~2之间
	if (AxisIndex < 0 || AxisIndex > 2)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetCurveLengthByAxis: AxisIndex %d out of range, valid [0,2]"), AxisIndex);
		return 0.f;
	}

	const FRichCurve* RichCurve = &CurveVector->FloatCurves[AxisIndex];
    
	if (RichCurve->Keys.Num() == 0)
	{
		return 0.f;
	}
    
	return RichCurve->Keys.Last().Time;
}

void UNeonBlueprintFunctionLibrary::CalculateTransformAtTargetRotation(const FVector& PivotPoint,
	const FVector& SetupLocation, const FRotator& SetupRotation, const FRotator& TargetRotation, FVector& NewLocation,
	FRotator& NewRotation)
{
	// 1. 新的旋转直接就是目标旋转
	NewRotation = TargetRotation;

	// 2. 计算从初始旋转到目标旋转所需要的“旋转量”
	const FQuat SetupQuat = SetupRotation.Quaternion();
	const FQuat TargetQuat = TargetRotation.Quaternion();
	// DeltaQuat = Target * Inverse(Setup)
	// 这个四元数代表了从SetupRotation转到TargetRotation所需要施加的旋转
	const FQuat DeltaQuat = TargetQuat * SetupQuat.Inverse();

	// 3. 计算物体在初始状态时，相对于旋转中心的偏移向量
	const FVector SetupOffsetVector = SetupLocation - PivotPoint;

	// 4. 将这个初始偏移向量施加我们计算出的“旋转量”
	const FVector RotatedOffsetVector = DeltaQuat.RotateVector(SetupOffsetVector);

	// 5. 计算最终的新位置
	NewLocation = PivotPoint + RotatedOffsetVector;
}

bool UNeonBlueprintFunctionLibrary::CheckIsPivotalRotationMode4GameplayTag(ANeonCharacterBase* TargetCharacter)
{
	UAbilitySystemComponent* ASC =TargetCharacter -> GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal()))
	{
		return true;
	}
	return false;
}

void UNeonBlueprintFunctionLibrary::GlobalPlaySound(const UObject* WorldContextObject, int32 EventID,
	AActor* TargetActor)
{
	if (!WorldContextObject) return;
	
	UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject);
	if (GI)
	{
		if (UGameAudioSubsystem* AudioSubsystem = GI->GetSubsystem<UGameAudioSubsystem>())
		{
			AudioSubsystem->PostEvent(EventID, TargetActor);
		}
	}
}
#pragma endregion


#pragma region [NeonMath]
float UNeonBlueprintFunctionLibrary::Clamp01(const float Value)
{
	return Value <= 0.0f
		       ? 0.0f
		       : Value >= 1.0f
		       ? 1.0f
		       : Value;
}

float UNeonBlueprintFunctionLibrary::LerpClamped(const float From, const float To, const float Alpha)
{
	return From + (To - From) * Clamp01(Alpha);
}

float UNeonBlueprintFunctionLibrary::LerpAngle(const float From, const float To, const float Alpha)
{
	auto Delta{FRotator3f::NormalizeAxis(To - From)};
	Delta = RemapAngleForCounterClockwiseRotation(Delta);

	return FRotator3f::NormalizeAxis(From + Delta * Alpha);
}

FRotator UNeonBlueprintFunctionLibrary::LerpRotator(const FRotator& From, const FRotator& To, const float Alpha)
{
	auto Result{To - From};
	Result.Normalize();

	Result.Pitch = RemapAngleForCounterClockwiseRotation(Result.Pitch);
	Result.Yaw = RemapAngleForCounterClockwiseRotation(Result.Yaw);
	Result.Roll = RemapAngleForCounterClockwiseRotation(Result.Roll);

	Result *= Alpha;
	Result += From;
	Result.Normalize();

	return Result;
}

float UNeonBlueprintFunctionLibrary::Damp(const float DeltaTime, const float Smoothing)
{
	// https://www.rorydriscoll.com/2016/03/07/frame-rate-independent-damping-using-lerp/
	return 1.0f - FMath::Pow(Smoothing, DeltaTime);
}

float UNeonBlueprintFunctionLibrary::ExponentialDecay(const float DeltaTime, const float Lambda)
{
	// https://www.rorydriscoll.com/2016/03/07/frame-rate-independent-damping-using-lerp/
	return 1.0f - FMath::InvExpApprox(Lambda * DeltaTime);
}

float UNeonBlueprintFunctionLibrary::DampAngle(const float Current, const float Target, const float DeltaTime,
                                               const float Smoothing)
{
	return Smoothing > 0.0f
		       ? LerpAngle(Current, Target, Damp(DeltaTime, Smoothing))
		       : Target;
}

float UNeonBlueprintFunctionLibrary::ExponentialDecayAngle(const float Current, const float Target,
                                                           const float DeltaTime, const float Lambda)
{
	return Lambda > 0.0f
		       ? LerpAngle(Current, Target, ExponentialDecay(DeltaTime, Lambda))
		       : Target;
}

FRotator UNeonBlueprintFunctionLibrary::DampRotator(const FRotator& Current, const FRotator& Target,
                                                    const float DeltaTime, const float Smoothing)
{
	return Damp(Current, Target, DeltaTime, Smoothing);
}

FRotator UNeonBlueprintFunctionLibrary::ExponentialDecayRotator(const FRotator& Current, const FRotator& Target,
                                                                const float DeltaTime, const float Lambda)
{
	return ExponentialDecay(Current, Target, DeltaTime, Lambda);
}

float UNeonBlueprintFunctionLibrary::InterpolateAngleConstant(const float Current, const float Target,
                                                              const float DeltaTime, const float InterpolationSpeed)
{
	if (InterpolationSpeed <= 0.0f || Current == Target)
	{
		return Target;
	}

	auto Delta{FRotator3f::NormalizeAxis(Target - Current)};
	Delta = RemapAngleForCounterClockwiseRotation(Delta);

	const auto Alpha{InterpolationSpeed * DeltaTime};

	return FRotator3f::NormalizeAxis(Current + FMath::Clamp(Delta, -Alpha, Alpha));
}

FVector UNeonBlueprintFunctionLibrary::ClampMagnitude01(const FVector& Vector)
{
	const auto MagnitudeSquared{Vector.SizeSquared()};

	if (MagnitudeSquared <= 1.0f)
	{
		return Vector;
	}

	const auto Scale{FMath::InvSqrt(MagnitudeSquared)};

	return {Vector.X * Scale, Vector.Y * Scale, Vector.Z * Scale};
}

FVector3f UNeonBlueprintFunctionLibrary::ClampMagnitude01(const FVector3f& Vector)
{
	const auto MagnitudeSquared{Vector.SizeSquared()};

	if (MagnitudeSquared <= 1.0f)
	{
		return Vector;
	}

	const auto Scale{FMath::InvSqrt(MagnitudeSquared)};

	return {Vector.X * Scale, Vector.Y * Scale, Vector.Z * Scale};
}

FVector2D UNeonBlueprintFunctionLibrary::ClampMagnitude012D(const FVector2D& Vector)
{
	const auto MagnitudeSquared{Vector.SizeSquared()};

	if (MagnitudeSquared <= 1.0f)
	{
		return Vector;
	}

	const auto Scale{FMath::InvSqrt(MagnitudeSquared)};

	return {Vector.X * Scale, Vector.Y * Scale};
}

FVector2D UNeonBlueprintFunctionLibrary::RadianToDirection(const float Radian)
{
	float Sin, Cos;
	FMath::SinCos(&Sin, &Cos, Radian);

	return {Cos, Sin};
}

FVector UNeonBlueprintFunctionLibrary::RadianToDirectionXY(const float Radian)
{
	float Sin, Cos;
	FMath::SinCos(&Sin, &Cos, Radian);

	return {Cos, Sin, 0.0f};
}

FVector2D UNeonBlueprintFunctionLibrary::AngleToDirection(const float Angle)
{
	return RadianToDirection(FMath::DegreesToRadians(Angle));
}

FVector UNeonBlueprintFunctionLibrary::AngleToDirectionXY(const float Angle)
{
	return RadianToDirectionXY(FMath::DegreesToRadians(Angle));
}

double UNeonBlueprintFunctionLibrary::DirectionToAngle(const FVector2D& Direction)
{
	return FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
}

double UNeonBlueprintFunctionLibrary::DirectionToAngleXY(const FVector& Direction)
{
	return FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
}

FVector UNeonBlueprintFunctionLibrary::PerpendicularClockwiseXY(const FVector& Vector)
{
	return {Vector.Y, -Vector.X, Vector.Z};
}

FVector UNeonBlueprintFunctionLibrary::PerpendicularCounterClockwiseXY(const FVector& Vector)
{
	return {-Vector.Y, Vector.X, Vector.Z};
}

FString UNeonBlueprintFunctionLibrary::GetActorName(const AActor* Actor)
{
	if (Actor == nullptr)
	{
		return "";
	}
	else
	{
		return Actor->GetName();
	}
}

UUserWidget* UNeonBlueprintFunctionLibrary::ASCreateWidget(UObject* WorldContextObject, FString Path, APlayerController* OwningPlayer)
{
	TSubclassOf<UUserWidget> WidgetClass = LoadClass<UUserWidget>(WorldContextObject, *Path);
	if (WidgetClass != nullptr)
	{
		UUserWidget* WidgetInstance = UWidgetBlueprintLibrary::Create(WorldContextObject, WidgetClass, OwningPlayer);
		return WidgetInstance;
	}
	return nullptr;
}

bool UNeonBlueprintFunctionLibrary::IsShipping()
{
	bool backData = false;
#if UE_BUILD_SHIPPING
		backData = true;
#endif
	return backData;
}

bool UNeonBlueprintFunctionLibrary::IsTest()
{
	bool backData = false;
#if UE_BUILD_TEST
	backData = true;
#endif
	return backData;
}

bool UNeonBlueprintFunctionLibrary::IsEditor(UObject* WorldContextObject)
{
	bool backData = false;
//#if UE_EDITOR
//	backData = true;
//#endif
	if (WorldContextObject)
	{
		UWorld* world = WorldContextObject->GetWorld();
		if (world)
		{
			backData = world->IsPlayInEditor();
		}
	}
	return backData;
}

void UNeonBlueprintFunctionLibrary::UObjectBeginDestroy(UObject* obj)
{
	if (obj)
	{
		obj->BeginDestroy();
	}
}

TArray<ALyraPlayerController*> UNeonBlueprintFunctionLibrary::FindAllPCList(UObject* WorldContextObject)
{
	TArray<ALyraPlayerController*> Result;

	if (!WorldContextObject)
	{
		return Result;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return Result;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get(); IsValid(PC))
		{
			if (ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC))
			{
				Result.Add(LyraPC);
			}
		}
	}

	return Result;
}

bool UNeonBlueprintFunctionLibrary::ActorInClient(const AActor* Actor)
{
	bool backData = true;
	if (Actor == nullptr)
	{
		backData = false;
	}
	else
	{
		ENetMode netmode = Actor->GetNetMode();
		if (netmode != ENetMode::NM_DedicatedServer)
		{
			backData = true;
		}
		else
		{
			backData = false;
		}
		//backData = Actor->IsNetMode(ENetMode::NM_Client)|| Actor->IsNetMode(ENetMode::NM_Standalone);
	}
	return backData;
}

bool UNeonBlueprintFunctionLibrary::ActorIsNetModeClient(const AActor* Actor)
{
	bool backData = true;
	if (Actor == nullptr)
	{
		backData = false;
	}
	else
	{
		ENetMode netmode = Actor->GetNetMode();
		if (netmode == ENetMode::NM_Client)
		{
			backData = true;
		}
		else
		{
			backData = false;
		}
	}
	return backData;
}

bool UNeonBlueprintFunctionLibrary::IsClientOrStandalone(const UObject* WorldContextObject)
{
	if (!GEngine)
	{
		return false;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return false;
	}

	return World->IsNetMode(NM_Client) || World->IsNetMode(NM_Standalone);
}

bool UNeonBlueprintFunctionLibrary::IsClient(const UObject* WorldContextObject)
{
	if (!GEngine)
	{
		return false;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return false;
	}

	return World->IsNetMode(NM_Client);
}

bool UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World)
	{
		return (World->GetNetMode() == NM_DedicatedServer) || (World->GetNetMode() == NM_Standalone);
	}
	return IsRunningDedicatedServer();
}

FString UNeonBlueprintFunctionLibrary::TimeToString(float InSeconds)
{
	const int32 Hours = FMath::FloorToInt(InSeconds / 3600.f);
	const int32 NumMinutes = FMath::FloorToInt((FMath::FloorToInt(InSeconds) % 3600) / 60.f);
	const int32 NumSeconds = FMath::FloorToInt(InSeconds) % 60;

	return FString::Printf(TEXT("%02d:%02d:%02d"), Hours, NumMinutes, NumSeconds);
}

UTaskComponent* UNeonBlueprintFunctionLibrary::GetTaskComponent(AActor* actor)
{
	if (actor == nullptr)
	{
		return nullptr;
	}
	else
	{
		ALyraPlayerController * pController = Cast<ALyraPlayerController>(actor);
		if (pController)
		{
			UTaskComponent* BackData = actor->FindComponentByClass<UTaskComponent>();
			return BackData;
		}
		else
		{
			return nullptr;
		}
	}
}

UStaticMeshComponent* UNeonBlueprintFunctionLibrary::SetTaskBagComponent(ACharacter* actor, FString SocketName, FString meshPath)
{
	TObjectPtr<UStaticMeshComponent> skeletalMesh = NewObject<UStaticMeshComponent>(actor, "Role_TaskBagComponent");
	const TCHAR* path = *meshPath;
	UStaticMesh* meshToUse = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), NULL, path));
	if (meshToUse && skeletalMesh)
	{
		skeletalMesh->SetStaticMesh(meshToUse);
		//FVector pos = actor->GetMesh()->GetSocketLocation(FName(*SocketName));
		skeletalMesh->SetIsReplicated(true);
		skeletalMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		skeletalMesh->SetVisibility(true);
		skeletalMesh->AttachToComponent(actor->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(*SocketName));
		skeletalMesh->RegisterComponent();
	}
	return skeletalMesh;
}

USkeletalMeshComponent* UNeonBlueprintFunctionLibrary::AddSKMeshToSocket(USkeletalMeshComponent* ParentSkeletalMesh, FString SocketName, FString meshPath, FName Name)
{
	TObjectPtr<USkeletalMeshComponent> skeletalMesh = NewObject<USkeletalMeshComponent>(ParentSkeletalMesh, Name);
	const TCHAR* path = *meshPath;
	USkeletalMesh* meshToUse = Cast<USkeletalMesh>(StaticLoadObject(USkeletalMesh::StaticClass(), NULL, path));
	if (meshToUse && skeletalMesh)
	{
		skeletalMesh->SetSkeletalMesh(meshToUse);
		skeletalMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		skeletalMesh->SetIsReplicated(true);
		skeletalMesh->SetVisibility(true);
		skeletalMesh->AttachToComponent(ParentSkeletalMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(*SocketName));
		skeletalMesh->RegisterComponent();
	}
	return skeletalMesh;
}


bool UNeonBlueprintFunctionLibrary::UObjectIsValid(UObject* Object)
{
	if (nullptr == Object)
	{
		// UE_LOG(LogToaaGame, Error, TEXT("%p Is nullptr check failed."), Object);
		return false;
	}
	if (!Object->IsValidLowLevelFast(true))
	{
		// UE_LOG(LogToaaGame, Error, TEXT("%p IsValidLowLevelFast check failed."), Object);
		return false;
	}

	return true;
}

void UNeonBlueprintFunctionLibrary::SetUseSoftwareCursorWidgets(UObject* WorldContextObject,const bool bUserSoftwareCursor)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (World)
		{
			UGameViewportClient* Viewport = World->GetGameViewport();
			if (Viewport)
			{
				Viewport->SetUseSoftwareCursorWidgets(bUserSoftwareCursor);
			}

		}
	}
}

UUserWidget* UNeonBlueprintFunctionLibrary::GetSoftwareCursorWidget(UObject* WorldContextObject,const EMouseCursor::Type InCursorType)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (World)
		{
			UGameViewportClient* Viewport = World->GetGameViewport();
			if (Viewport)
			{
				TSharedPtr<SWidget> Widget = Viewport->GetSoftwareCursorWidget(InCursorType);
				if (Widget.IsValid())
				{
					TSharedPtr<SObjectWidget> SObjectPtr  = StaticCastSharedPtr<SObjectWidget>(Widget);
					if (SObjectPtr.Get() != nullptr)
					{
						UUserWidget* UserWidget = SObjectPtr.Get()->GetWidgetObject();
						if (UserWidget != nullptr)
						{
							return UserWidget;
						}
					}
				}
			}

		}
	}
	return nullptr;
}

void UNeonBlueprintFunctionLibrary::AddTagToInputMode(const ULocalPlayer* LocalPlayer,const TArray<FGameplayTag>& Tags, const FModifyContextOptions& Options)
{
	if (LocalPlayer)
	{
		if (UEnhancedInputLocalPlayerSubsystem* IE = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			FGameplayTagContainer TagContainer;
			for (auto tag : Tags)
			{
				TagContainer.AddTag(tag);
			}
			IE->AppendTagsToInputMode(TagContainer, Options);
		}
	}
}

void UNeonBlueprintFunctionLibrary::RemoveTagFromInputMode(const ULocalPlayer* LocalPlayer, const TArray<FGameplayTag>& Tags, const FModifyContextOptions& Options)
{
	if (LocalPlayer)
	{
		if (UEnhancedInputLocalPlayerSubsystem* IE = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			FGameplayTagContainer TagContainer;
			for (auto tag : Tags)
			{
				TagContainer.AddTag(tag);
			}
			IE->RemoveTagsFromInputMode(TagContainer, Options);
		}
	}
}

bool UNeonBlueprintFunctionLibrary::IsPointInPolygon(const FVector2D& TestPoint, const TArray<FVector2D>& PolygonPoints)
{
	const int NumPoints = PolygonPoints.Num();
	float AngleSum = 0.0f;
	for (int PointIndex = 0; PointIndex < NumPoints; ++PointIndex)
	{
		const FVector2D& VecAB = PolygonPoints[PointIndex] - TestPoint;
		const FVector2D& VecAC = PolygonPoints[(PointIndex + 1) % NumPoints] - TestPoint;
		const float Angle = FMath::Sign(FVector2D::CrossProduct(VecAB, VecAC)) * FMath::Acos(FMath::Clamp(FVector2D::DotProduct(VecAB, VecAC) / (VecAB.Size() * VecAC.Size()), -1.0f, 1.0f));
		AngleSum += Angle;
	}
	return (FMath::Abs(AngleSum) > 0.001f);
}

bool UNeonBlueprintFunctionLibrary::TraceLine(UWorld* World,struct FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const AActor* IgnoredActor)
{
	TArray<FHitResult> HitResults;
	bool IsBlock = false;
	if (World)
	{
		FCollisionQueryParams Params = FCollisionQueryParams::DefaultQueryParam;
		if (IgnoredActor != nullptr)
		{
			Params.AddIgnoredActor(IgnoredActor);
		}

		World->LineTraceMultiByChannel(HitResults, Start, End, TraceChannel, Params);
		for (auto TraceHit : HitResults)
		{
			if (TraceHit.Distance > 0)
			{
				IsBlock = TraceHit.bBlockingHit;
				OutHit = TraceHit;
				break;
			}
		}
	}
	return IsBlock;
}

FKey UNeonBlueprintFunctionLibrary::GetKey(FKeyEvent InKeyEvent)
{
	return InKeyEvent.GetKey();
}

FLinearColor UNeonBlueprintFunctionLibrary::FromSRGBColor(FColor Color)
{
	return FLinearColor::FromSRGBColor(Color);
}

UStaticMeshComponent* UNeonBlueprintFunctionLibrary::AddSTMeshToSocket(USkeletalMeshComponent* ParentSkeletalMesh, FString SocketName, int32 ItemId, FName Name)
{
	TObjectPtr<UStaticMeshComponent> steletalMesh = NewObject<UStaticMeshComponent>(ParentSkeletalMesh, Name);
	if (steletalMesh)
	{
		FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemId)));
		const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
		if (ItemData)
		{
			steletalMesh->SetStaticMesh(ItemData->DisplayMesh.LoadSynchronous());
			steletalMesh->SetIsReplicated(true);
			steletalMesh->SetVisibility(true);
			steletalMesh->AttachToComponent(ParentSkeletalMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(*SocketName));
			steletalMesh->RegisterComponent();
			steletalMesh->SetRelativeScale3D(ItemData->ItemMeshScale);
		}
		
	}
	return steletalMesh;
}

UCommonSessionSubsystem* UNeonBlueprintFunctionLibrary::GetCommonSessionSubsystem(UGameInstance* GameInstance)
{
	UCommonSessionSubsystem* SessionSubsystem = GameInstance->GetSubsystem<UCommonSessionSubsystem>();
	return SessionSubsystem;
}

ANeonItemInteract* UNeonBlueprintFunctionLibrary::CreateItemInteractByID(UObject* WorldContextObject, int32 ItemID, FTransform Transform)
{
	if (!IsValid(WorldContextObject))
	{
		return nullptr;
	}
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	if (nullptr == ItemData) return nullptr;
	UDTAccessSystem* DTAccessSystem = UDTAccessSystem::Get();
	if (nullptr == DTAccessSystem) return nullptr;
	const FPickupItemTypeIDConfig *PickupItemTypeIDConfig = DTAccessSystem->FindRow<FPickupItemTypeIDConfig>(
		TEXT("PickupItemTypeIDConfig"), FName(FString::FromInt(ItemData->PickupItemTypeID)));
	if (nullptr == PickupItemTypeIDConfig)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("ANeonItemInteract::CreateItemInteractByID not has FPickupItemTypeIDConfig PickupItemTypeID: %d"), ItemData->PickupItemTypeID);
		return nullptr;
	}
	// PickupItemClass非蓝图类，可以在运行时加载
	auto PickupItemClassPtr = PickupItemTypeIDConfig->PickupItemClass.LoadSynchronous();
	if (nullptr == PickupItemClassPtr)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("ANeonItemInteract::CreateItemInteractByID not has PickupItemClassPtr is null !!! PickupItemTypeID: %d, SoftClass: %s "), ItemData->PickupItemTypeID, *PickupItemTypeIDConfig->PickupItemClass.ToString());
		return nullptr;
	}
	ANeonItemInteract* NewActor = WorldContextObject->GetWorld()->SpawnActorDeferred<ANeonItemInteract>(PickupItemClassPtr, Transform);
	if (!IsValid(NewActor)) return nullptr;
	if (NewActor->GetID() < 0)
	{
		NewActor->SetCustomID(ItemID);
	}
	UGameplayStatics::FinishSpawningActor(NewActor, Transform);
	return NewActor;
}

ANeonBoxContain* UNeonBlueprintFunctionLibrary::CreateBoxContainByID(UObject* WorldContextObject, int32 ConfigID, FTransform Transform, AActor* Owner)
{
	if (!IsValid(WorldContextObject))
	{
		return nullptr;
	}
	const FBoxContainData* ContainData = GetFBoxContainDataByID(ConfigID);
	if (nullptr == ContainData) return nullptr;
	UDTAccessSystem* DTAccessSystem = UDTAccessSystem::Get();
	if (nullptr == DTAccessSystem) return nullptr;
	const FBoxContainTypeIDConfig* BoxContainTypeIDData = DTAccessSystem->FindRow<FBoxContainTypeIDConfig>(
		TEXT("BoxContainTypeIDConfig"), FName(FString::FromInt(ContainData->BoxContainTypeID)));
	if (nullptr == BoxContainTypeIDData)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::CreateBoxContainByID not has FBoxContainTypeIDConfig BoxContainTypeID: %d"), ContainData->BoxContainTypeID);
		return nullptr;
	}
	ANeonBoxContain* NewActor = WorldContextObject->GetWorld()->SpawnActorDeferred<ANeonBoxContain>(BoxContainTypeIDData->BoxContainClass, Transform, Owner);
	if (!IsValid(NewActor)) return nullptr;
	if (NewActor->GetID() < 0)
	{
		NewActor->SetCustomID(ConfigID);
	}
	UGameplayStatics::FinishSpawningActor(NewActor, Transform);
	return NewActor;
}

FGameplayTag UNeonBlueprintFunctionLibrary::RequestGameplayTag(const FName& TagName, bool ErrorIfNotFound)
{
	return FGameplayTag::RequestGameplayTag(TagName, ErrorIfNotFound);
}

FRotator UNeonBlueprintFunctionLibrary::FindLookAtRotation(FVector FromLocation, FVector ToLocation)
{
	return UKismetMathLibrary::FindLookAtRotation(FromLocation, ToLocation);
}

void UNeonBlueprintFunctionLibrary::InteractionToASEvent(const UObject* WorldContextObject, int32 ActorId, FString DoneEvent)
{
	FLyraLocationActorBaseParam Message;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(WorldContextObject);
	Message.Verb = FGameplayTag::RequestGameplayTag(FName("Event.Task.TaskMsg"));
	Message.Msg = DoneEvent;
	Message.IntPram = ActorId;
	MessageSubsystem.BroadcastMessage(Message.Verb, Message);
}

void UNeonBlueprintFunctionLibrary::PlayMontageAndWaitActivate(UAbilityTask_PlayMontageAndWait* MyObj)
{
	if (MyObj)
	{
		MyObj->Activate();
	}
}

UNeonAbilityTask_PlayMontageWaitForEvent* UNeonBlueprintFunctionLibrary::PlayMontageAndWaitForEvent(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay,
	FGameplayTagContainer EventTags)
{
	return UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		OwningAbility,
		"TaskInstanceName",
		MontageToPlay,
		EventTags
	);
}

UNeonAbilityTask_RotateAndMoveTo* UNeonBlueprintFunctionLibrary::RotateAndMoveTo(UGameplayAbility* OwningAbility,
	FVector TargetLocation, EMoveAndRotateMode RotationMode, FRotator FixedRotation, float Duration,
	float CompletionRange, float RotationSpeed, UCurveVector* MovementCurve)
{
	return UNeonAbilityTask_RotateAndMoveTo::CreateRotateAndMoveTask(
		OwningAbility,
		TargetLocation,
		RotationMode,
		FixedRotation,
		Duration,
		CompletionRange,
		RotationSpeed,
		MovementCurve
		);
}

UNeonInteractionComponent* UNeonBlueprintFunctionLibrary::GetInteractionComponent(const UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (ALyraPlayerState* PS = PC->GetPlayerState<ALyraPlayerState>())
			{
				return PS->FindComponentByClass<UNeonInteractionComponent>();
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetInteractionComponent PC->GetPlayerState<ALyraPlayerState>() Is InValid"));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetInteractionComponent World->GetFirstPlayerController Is InValid"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetInteractionComponent World Is InValid"));
	}

	return nullptr;
}

UNeonBackpackComponent* UNeonBlueprintFunctionLibrary::GetBagComponent(AActor* actor)
{
	if (actor == nullptr)
	{
		return nullptr;
	}
	else
	{
		ALyraPlayerController* pController = Cast<ALyraPlayerController>(actor);
		if (pController)
		{
			UNeonBackpackComponent* BackData = actor->FindComponentByClass<UNeonBackpackComponent>();
			return BackData;
		}
		else
		{
			return nullptr;
		}
	}
}

bool UNeonBlueprintFunctionLibrary::SaveStringToFile(const FString& Path, const FString& data)
{
	return FFileHelper::SaveStringToFile(data, *Path);
}

FString UNeonBlueprintFunctionLibrary::LoadFileToString(const FString& path)
{
	FString relust;
	bool isSucc = FFileHelper::LoadFileToString(relust, *path);
	return relust;
}

void UNeonBlueprintFunctionLibrary::SetConsoleVariableBoolForce(const FString& name, bool value)
{
	IConsoleVariable* ConsoleVariable = IConsoleManager::Get().FindConsoleVariable(*name);
	if (ConsoleVariable)
	{
		ConsoleVariable->Set(value, ECVF_SetByConsole);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Bool Console Variable:%s not exists"), *name);
	}
}

void UNeonBlueprintFunctionLibrary::ResetConsoleVariableToScalability(const FString& name, bool value)
{
	IConsoleVariable* ConsoleVariable = IConsoleManager::Get().FindConsoleVariable(*name);
	if (ConsoleVariable)
	{
		ConsoleVariable->Set(value, ECVF_SetByScalability);
	}
}

double UNeonBlueprintFunctionLibrary::AngleBetweenSkipNormalization(const FVector& From, const FVector& To)
{
	return FMath::RadiansToDegrees(FMath::Acos(From | To));
}

FVector UNeonBlueprintFunctionLibrary::SlerpSkipNormalization(const FVector& From, const FVector& To, const float Alpha)
{
	// http://allenchou.net/2018/05/game-math-deriving-the-slerp-formula/

	const auto Dot{From | To};

	if (Dot > 0.9995f || Dot < -0.9995f)
	{
		return FMath::Lerp(From, To, Alpha).GetSafeNormal();
	}

	const auto Theta{UE_REAL_TO_FLOAT(FMath::Acos(Dot)) * Alpha};

	float Sin, Cos;
	FMath::SinCos(&Sin, &Cos, Theta);

	const auto FromPerpendicular{(To - From * Dot).GetSafeNormal()};

	return From * Cos + FromPerpendicular * Sin;
}

bool UNeonBlueprintFunctionLibrary::TryCalculatePoleVector(const FVector& ALocation, const FVector& BLocation,
                                                           const FVector& CLocation,
                                                           FVector& ProjectionLocation, FVector& Direction)
{
	const auto AbVector{BLocation - ALocation};
	if (AbVector.IsNearlyZero())
	{
		// Can't do anything if A and B are equal.

		ProjectionLocation = ALocation;
		Direction = FVector::ZeroVector;

		return false;
	}

	auto AcVector{CLocation - ALocation};
	if (!AcVector.Normalize())
	{
		// Only A and C are equal.

		ProjectionLocation = ALocation;
		Direction = AbVector.GetUnsafeNormal(); // A and B are not equal, so normalization will be safe.

		return true;
	}

	ProjectionLocation = ALocation + AbVector.ProjectOnToNormal(AcVector);
	Direction = BLocation - ProjectionLocation;

	return Direction.Normalize(); // Direction will be zero and cannot be normalized if A, B and C are collinear.
}

#pragma endregion [NeonMath]

#pragma region Camera
FVector UNeonBlueprintFunctionLibrary::RandomPointInCircle(float Radius)
{
	float U = FMath::FRand(); 
	float V = FMath::FRand();

	// for uniform Distribution
	float R = Radius * FMath::Sqrt(U);
	float Theta = 2 * PI * V;
	
	float SinVal, CosVal;
	FMath::SinCos(&SinVal, &CosVal, Theta);
	
	float X = R * CosVal;
	float Y = R * SinVal;

	return FVector(X, Y, 0);
}

void UNeonBlueprintFunctionLibrary::SortActorsByAngleToActor(const AActor* ReferenceActor, TArray<AActor*>& ActorsArray)
{

	FVector LookDirection = ReferenceActor->GetActorForwardVector();
	FVector ActorLocation = ReferenceActor->GetActorLocation();
	ActorsArray.Sort([&](const AActor& A, const AActor& B) {
		FVector DirToA = (A.GetActorLocation() - ActorLocation).GetSafeNormal();
		FVector DirToB = (B.GetActorLocation() - ActorLocation).GetSafeNormal();
		float DotA = FVector::DotProduct(LookDirection, DirToA);
		float DotB = FVector::DotProduct(LookDirection, DirToB);
		return DotA > DotB;
	});
}

ANeonPlayerCameraManager* UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManager(const UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			return Cast<ANeonPlayerCameraManager>(PC->PlayerCameraManager);
		}
	}
	return nullptr;
}

ANeonPlayerCameraManager* UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromController(const APlayerController* PC)
{
	if (IsValid(PC))
	{
		return Cast<ANeonPlayerCameraManager>(PC->PlayerCameraManager);
	}
	return nullptr;
}

ANeonPlayerCameraManager* UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromPawn(const APawn* Pawn)
{
	if (IsValid(Pawn))
	{
		if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			return Cast<ANeonPlayerCameraManager>(PC->PlayerCameraManager);
		}
	}
	return nullptr;
}

UNeonCameraMode* UNeonBlueprintFunctionLibrary::GetOrCreateCameraModeInstance(
	const UObject* WorldContextObject,
	TSubclassOf<UNeonCameraMode> CameraModeClass,
	AActor* ViewTarget)
{

	if (!WorldContextObject || !CameraModeClass || !ViewTarget)
	{
		return nullptr;
	}

	ANeonPlayerCameraManager* CameraManager = GetNeonPlayerCameraManager(WorldContextObject);
	if (!CameraManager)
	{
		return nullptr;
	}

	int32 InstanceIndex = CameraManager->FindOrCreateCameraModeInstance(CameraModeClass, ViewTarget);
	if (CameraManager->CameraModeInstances.IsValidIndex(InstanceIndex))
	{
		return CameraManager->CameraModeInstances[InstanceIndex].CameraMode;
	}

	return nullptr;
}
#pragma endregion

#pragma region CollisionTest

bool UNeonBlueprintFunctionLibrary::FindSafeSpawnLocation(
    UWorld* World,
    FTransform& TestTransform,
    const FCollisionShape& CollisionShape,
    float MaxAdjustRadius)
{
    if (!World)
    {
        return false;
    }

    const FVector OriginalLocation = TestTransform.GetLocation();

    if (!IsLocationBlocked(World, OriginalLocation, CollisionShape))
    {
        return true;
    }

    const float ZAdjust = MaxAdjustRadius * 0.5f;
    FVector TestLocation = OriginalLocation;
    TestLocation.Z += ZAdjust;
    
    if (!IsLocationBlocked(World, TestLocation, CollisionShape))
    {
        TestTransform.SetLocation(TestLocation);
        return true;
    }

    TestLocation = OriginalLocation;
    TestLocation.Z -= ZAdjust;
    
    if (!IsLocationBlocked(World, TestLocation, CollisionShape))
    {
        TestTransform.SetLocation(TestLocation);
        return true;
    }

    const int32 NumDirections = 8;
    const float AngleStep = 360.0f / NumDirections;

    for (int32 i = 0; i < NumDirections; ++i)
    {
        const float Angle = AngleStep * i;
        const FVector Offset = FRotator(0.f, Angle, 0.f).Vector() * MaxAdjustRadius;

        TestLocation = OriginalLocation + Offset;
        if (!IsLocationBlocked(World, TestLocation, CollisionShape))
        {
            TestTransform.SetLocation(TestLocation);
            return true;
        }

        TestLocation.Z = OriginalLocation.Z + ZAdjust;
        if (!IsLocationBlocked(World, TestLocation, CollisionShape))
        {
            TestTransform.SetLocation(TestLocation);
            return true;
        }

        TestLocation.Z = OriginalLocation.Z - ZAdjust;
        if (!IsLocationBlocked(World, TestLocation, CollisionShape))
        {
            TestTransform.SetLocation(TestLocation);
            return true;
        }
    }

    return false;
}

bool UNeonBlueprintFunctionLibrary::FindSafeSphereSpawnLocation(
	const UObject* WorldContextObject,
	FTransform& TestTransform,
	float SphereRadius,
	float MaxAdjustRadius)
{
	if (SphereRadius <= 0.f)
	{
		return false;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	const FCollisionShape CollisionShape = FCollisionShape::MakeSphere(SphereRadius);
	return FindSafeSpawnLocation(World, TestTransform, CollisionShape, MaxAdjustRadius);
}

bool UNeonBlueprintFunctionLibrary::IsLocationBlocked(
    UWorld* World,
    const FVector& Location,
    const FCollisionShape& CollisionShape)
{
    if (!World)
    {
        return true;
    }
    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;
    QueryParams.TraceTag = TEXT("SafeSpawnCheck");

    bool bBlocked = World->OverlapAnyTestByChannel(
        Location,
        FQuat::Identity,
        ECollisionChannel::ECC_Visibility,
        CollisionShape,
        QueryParams
    );
	
    return bBlocked;
}
#pragma endregion CollisionTest

#pragma region Gameplay

EGameDifficultyLevel UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(const UObject* WorldContextObject)
{
	if (GEngine)
	{
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
		if (World)
		{
			ALyraGameState* LyraGameState = World->GetGameState<ALyraGameState>();
			if (LyraGameState)
			{
				return LyraGameState->GetGameDifficultyLevel();
			}
		}
	}
	return EGameDifficultyLevel::None;
}

FNeonGameVersionInfo UNeonBlueprintFunctionLibrary::GetGameVersionInfo()
{
	FNeonGameVersionInfo GameVersionInfo;
	FString JsonPackageName = TEXT("/Game/Gameplay/Config/pipeline_build.json");
	FString JsonFileName;

	if (!FPackageName::TryConvertLongPackageNameToFilename(JsonPackageName, JsonFileName))
	{
		return GameVersionInfo;
	}

	// read json
	if (FPaths::FileExists(*JsonFileName))
	{
		FString JsonStr;
		if (FFileHelper::LoadFileToString(JsonStr, *JsonFileName))
		{
			TSharedPtr<FJsonObject> JsonParsedEntry = MakeShareable(new FJsonObject());
			const TSharedRef<TJsonReader<TCHAR>> JsonReader = TJsonReaderFactory<TCHAR>::Create(JsonStr);
			if (FJsonSerializer::Deserialize(JsonReader, JsonParsedEntry))
			{
				GameVersionInfo.MainVersion = JsonParsedEntry->GetStringField(TEXT("main_version"));
				auto obj = JsonParsedEntry->GetObjectField(TEXT("build"));
				if (obj.IsValid())
				{
					GameVersionInfo.GameBranch = obj->GetStringField(TEXT("game_branch"));
					GameVersionInfo.GameHeadedCommit = obj->GetStringField(TEXT("game_revision"));
					GameVersionInfo.BuildType = obj->GetStringField(TEXT("build_type"));
					GameVersionInfo.TargetPlatform = obj->GetStringField(TEXT("target_platform"));
				}
				obj = JsonParsedEntry->GetObjectField(TEXT("pipeline"));
				if (obj.IsValid())
				{
					GameVersionInfo.PipelineBuildNum = obj->GetStringField(TEXT("build_num"));
					GameVersionInfo.PipelineUrl = obj->GetStringField(TEXT("url"));
				}
				GameVersionInfo.IsDataValid = true;
				return GameVersionInfo;
			}
		}
	}
	return GameVersionInfo;
}

UNeonGameUserSettings* UNeonBlueprintFunctionLibrary::GetGameUserSettings()
{
	if (GEngine)
	{
		return CastChecked<UNeonGameUserSettings>(GEngine->GetGameUserSettings());
	}

	return nullptr;
}
#pragma endregion

#pragma region Task
AActor* UNeonBlueprintFunctionLibrary::FindNearestActor(FVector Origin, const TArray<AActor*>& ActorsToCheck, float& Distance)
{
	UE_LOG(LogStateTree, Log, TEXT("UNeonBlueprintFunctionLibrary::FindNearestActor"));
	return UGameplayStatics::FindNearestActor(Origin, ActorsToCheck, Distance);
}

ALevelInstance* UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance(const AActor* InActor)
{
	UE_LOG(LogStateTree, Log, TEXT("UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance"));
	if (!IsValid(InActor))
	{
		UE_LOG(LogStateTree, Warning,
		       TEXT("UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance : if (!IsValid(InActor))"));
		return nullptr;
	}

	const auto World = InActor->GetWorld();
	if (!IsValid(World))
	{
		UE_LOG(LogStateTree, Warning,
		       TEXT("UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance : if (!IsValid(World))"));
		return nullptr;
	}

	const auto Level = InActor->GetLevel();
	// 这里不清楚为什么IsValid不支持ULevel*
	if (Level == nullptr)
	{
		UE_LOG(LogStateTree, Warning,
		       TEXT("UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance : if (!IsValid(Level))"));
		return nullptr;
	}

	const auto LevelInstanceSubsystem = World->GetSubsystem<ULevelInstanceSubsystem>();
	if (!IsValid(LevelInstanceSubsystem))
	{
		UE_LOG(LogStateTree, Warning,
		       TEXT("UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance : if (!IsValid(LevelInstanceSubsystem))"
		       ));
		return nullptr;
	}

	const auto LevelInstance = LevelInstanceSubsystem->GetOwningLevelInstance(Level);
	return Cast<ALevelInstance>(LevelInstance);
}

UNeonTaskComponent* UNeonBlueprintFunctionLibrary::GetNeonTaskComponent(AActor* InActor)
{
	if (!IsValid(InActor))
	{
		return nullptr;
	}

	ALyraPlayerController* pController = Cast<ALyraPlayerController>(InActor);
	if (pController)
	{
		UNeonTaskComponent* BackData = InActor->FindComponentByClass<UNeonTaskComponent>();
		return BackData;
	}

	return nullptr;
}

TArray<AActor*> UNeonBlueprintFunctionLibrary::GetActorsOfClassInSameLevel(AActor* SourceActor,
	TSubclassOf<AActor> ActorClass, bool bIncludeSource)
{
	TArray<AActor*> Result;
	
	if (!SourceActor || !*ActorClass) return Result;

	ULevel* Level = SourceActor->GetLevel();
	if (!Level) return Result;

	for (AActor* Actor : Level->Actors)
	{
		if (!Actor || Actor->IsPendingKillPending() || Actor->IsActorBeingDestroyed())
			continue;

		if (!bIncludeSource && Actor == SourceActor)
			continue;

		if (Actor->IsA(ActorClass))
		{
			Result.Add(Actor);
		}
	}

	return Result;
	
}

int32 UNeonBlueprintFunctionLibrary::AToI(FString InString)
{
	return FCString::Atoi(*InString);
}


#pragma endregion

#pragma region DataRegistrySubsystem
bool UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(int32 ItemID, FItemData& ItemData)
{
	if (ItemID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemDataByItemID  reference Invalid ItemID: %d"), ItemID);
		return false;
	}

	static const FName ItemListName("ItemList");
	FDataRegistryId ItemRegistryId(ItemListName, FName(*FString::Printf(TEXT("%d"), ItemID)));

	// 获取数据
	if (const FItemData* ItemDataPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId))
	{
		ItemData = *ItemDataPtr;
		return true;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Verbose, TEXT("UNeonBlueprintFunctionLibrary::GetFItemDataByItemID reference Item not found with ID: %d"), ItemID);
	return false;
}
const FItemData* UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(int32 ItemID)
{
	if (ItemID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemDataByItemID Invalid ItemID: %d"), ItemID);
		return nullptr;
	}

	static const FName ItemListName("ItemList");
	FDataRegistryId ItemRegistryId(ItemListName, FName(*FString::FromInt(ItemID)));

	// 获取数据
	if (const FItemData* ItemDataPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId))
	{
		return ItemDataPtr;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Verbose, TEXT("UNeonBlueprintFunctionLibrary::GetFItemDataByItemID Item not found with ID: %d"), ItemID);
	return nullptr;
}
bool UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(int32 ItemID, FTableCfg_Item& ItemCfg)
{
	if (ItemID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID reference Invalid ItemID: %d"), ItemID);
		return false;
	}

	static const FName ItemConfigName("ItemConfig");
	FDataRegistryId ItemRegistryId(ItemConfigName, FName(*FString::Printf(TEXT("%d"), ItemID)));

	// 获取数据
	if (const FTableCfg_Item* ItemCfgPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FTableCfg_Item>(ItemRegistryId))
	{
		ItemCfg = *ItemCfgPtr;
		return true;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID reference Item not found with ID: %d"), ItemID);
	return false;
}

const FTableCfg_Item* UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(int32 ItemID)
{
	if (ItemID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID Invalid ItemID: %d"), ItemID);
		return nullptr;
	}

	static const FName ItemConfigName("ItemConfig");
	FDataRegistryId ItemRegistryId(ItemConfigName, FName(*FString::FromInt(ItemID)));

	// 获取数据
	if (const FTableCfg_Item* ItemCfgPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FTableCfg_Item>(ItemRegistryId))
	{
		return ItemCfgPtr;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID Item not found with ID: %d"), ItemID);
	return nullptr;
}

UNeonWeaponDataAsset* UNeonBlueprintFunctionLibrary::GetNeonWeaponDataAssetByItemID(int32 ItemID)
{
	const FItemData* ItemData = GetFItemDataByItemID(ItemID);
	if (ItemData == nullptr) return nullptr;
	if (ItemData->InventoryItemDefinition == nullptr) return nullptr;
	const UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(ItemData->GetInstanceType()->GetDefaultObject());
	if (ShootWeaponInstance == nullptr) return nullptr;
	return ShootWeaponInstance->GetWeaponData();
}

int32 UNeonBlueprintFunctionLibrary::GetDigitFromItemID(int32 ItemID, int32 IndexFromLeft, int32 TotalDigits)
{
	// 输入验证
	if (TotalDigits <= 0 || IndexFromLeft < 0 || IndexFromLeft >= TotalDigits)
	{
		return -1;
	}

	// 计算右侧数字位数
	const int32 NumDigitsToRight = TotalDigits - 1 - IndexFromLeft;

	// 计算除数
	const int64 Divisor = static_cast<int64>(FMath::Pow(10.0, NumDigitsToRight));
	if (Divisor == 0)
	{
		// 若除数为0, 直接返回错误
		return -1;
	}

	// 移除右侧数字
	const int32 NumberWithoutRightSide = ItemID/Divisor;

	// 提取个位数
	const int32 ResultDigit = NumberWithoutRightSide%10;

	// 返回绝对值
	return FMath::Abs(ResultDigit);
}

bool UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID(int32 ConfigID, FBoxContainData& BoxContainData)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID reference Invalid ConfigID: %d"), ConfigID);
		return false;
	}

	static const FName BoxContainConfigName("BoxContainConfig");
	FDataRegistryId ItemRegistryId(BoxContainConfigName, FName(*FString::Printf(TEXT("%d"), ConfigID)));

	// 获取数据
	if (const FBoxContainData* BoxContainCfgPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FBoxContainData>(ItemRegistryId))
	{
		BoxContainData = *BoxContainCfgPtr;
		return true;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID reference Item not found with ID: %d"), ConfigID);
	return false;
}

const FBoxContainData* UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID(int32 ConfigID)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID Invalid ConfigID: %d"), ConfigID);
		return nullptr;
	}

	static const FName BoxContainConfigName("BoxContainConfig");
	FDataRegistryId ItemRegistryId(BoxContainConfigName, FName(*FString::FromInt(ConfigID)));

	// 获取数据
	if (const FBoxContainData* BoxContainCfgPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FBoxContainData>(ItemRegistryId))
	{
		return BoxContainCfgPtr;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID not found with ConfigID: %d"), ConfigID);
	return nullptr;
}
bool UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID(int32 ConfigID, FDropGroupConfig& DropGroupConfig)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID reference Invalid ConfigID: %d"), ConfigID);
		return false;
	}

	static const FName ConfigName("DropGroupConfig");
	FDataRegistryId ItemRegistryId(ConfigName, FName(*FString::Printf(TEXT("%d"), ConfigID)));

	// 获取数据
	if (const FDropGroupConfig* DropGroupConfigPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FDropGroupConfig>(ItemRegistryId))
	{
		DropGroupConfig = *DropGroupConfigPtr;
		return true;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID reference Item not found with ID: %d"), ConfigID);
	return false;
}
const FDropGroupConfig* UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID(int32 ConfigID)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID Invalid ConfigID: %d"), ConfigID);
		return nullptr;
	}

	static const FName ConfigName("DropGroupConfig");
	FDataRegistryId ItemRegistryId(ConfigName, FName(*FString::FromInt(ConfigID)));

	// 获取数据
	if (const FDropGroupConfig* DropGroupConfigPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FDropGroupConfig>(ItemRegistryId))
	{
		return DropGroupConfigPtr;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFDropGroupConfigByID not found with ConfigID: %d"), ConfigID);
	return nullptr;
}
bool UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID(int32 ConfigID, FBoxDropRuleConfig& BoxDropRuleConfig)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID reference Invalid ConfigID: %d"), ConfigID);
		return false;
	}

	static const FName ConfigName("BoxDropRuleConfig");
	FDataRegistryId ItemRegistryId(ConfigName, FName(*FString::Printf(TEXT("%d"), ConfigID)));

	// 获取数据
	if (const FBoxDropRuleConfig* BoxDropRuleConfigPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FBoxDropRuleConfig>(ItemRegistryId))
	{
		BoxDropRuleConfig = *BoxDropRuleConfigPtr;
		return true;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID reference Item not found with ID: %d"), ConfigID);
	return false;
}
const FBoxDropRuleConfig* UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID(int32 ConfigID)
{
	if (ConfigID <= 0)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID Invalid ConfigID: %d"), ConfigID);
		return nullptr;
	}

	static const FName ConfigName("BoxDropRuleConfig");
	FDataRegistryId ItemRegistryId(ConfigName, FName(*FString::FromInt(ConfigID)));

	// 获取数据
	if (const FBoxDropRuleConfig* BoxDropRuleConfigPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FBoxDropRuleConfig>(ItemRegistryId))
	{
		return BoxDropRuleConfigPtr;
	}

	// 记录未找到的情况
	NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::GetFBoxDropRuleConfigByID not found with ConfigID: %d"), ConfigID);
	return nullptr;
}
#pragma endregion

#pragma region Item
UInteractActions* UNeonBlueprintFunctionLibrary::GetInteractActions(const UObject* WorldContextObject, int32 ActionID)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(WorldContextObject);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions ItemManagerSubsystem Is Null!!!!"));
		return nullptr;
	}

	UInteractActionDataAsset* InteractActionDA = ItemManagerSubsystem->GetCacheInteractActionDA();
	if (!IsValid(InteractActionDA))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions ItemGlobalGameSetting->InteractActionDataAsset Is Null!!!!"));
		return nullptr;
	}

	if (!IsValid(InteractActionDA->InteractActionDefinition))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions: InteractActionDefinition is Invalid! ActionID: %d"), ActionID);
		return nullptr;
	}

	UClass* ActionClass = InteractActionDA->InteractActionDefinition.Get();
	if (!IsValid(ActionClass))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions: InteractActionDefinition is Invalid! ActionID: %d"), ActionID);
		return nullptr;
	}

	UInteractActionDefinition* InteractActionCDO = ActionClass->GetDefaultObject<UInteractActionDefinition>();
	if (!IsValid(InteractActionCDO))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions: InteractActionCDO is Invalid!"));
		return nullptr;
	}
	
	TObjectPtr<UInteractActions>* ActionsPtr = InteractActionCDO->Configs.Find(ActionID);
	if (nullptr == ActionsPtr || !IsValid(*ActionsPtr))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions cant find InteractActions ActionID : %d !!!!"), ActionID);
		return nullptr;
	}
	return *ActionsPtr;
}
#pragma endregion

#pragma region Ability
void UNeonBlueprintFunctionLibrary::TryActiveSprint(AActor* Actor)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}
	
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr == NeonGameplayGlobalGameSetting)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(UNeonGameplayGlobalGameSetting::GetInputTagSprint());
	if (nullptr != GameplayAbilitySpec && GameplayAbilitySpec->InputHold)
	{
		FGameplayEventData EventData;
		LyraAbilitySystemComponent->HandleGameplayEvent(NeonGameplayGlobalGameSetting->TriggerTag_Sprint, &EventData);
	}
}

void UNeonBlueprintFunctionLibrary::SprintStopCurActiveMontage(AActor* Actor, float InBlendOutTime, bool bInterrupt)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (LyraCharacter->GetNeonCharacterState().bSprint && LyraCharacter->IsLocallyControlled())
	{
		LyraCharacter->StopCurActiveMontage(InBlendOutTime, bInterrupt);;
	}
}

void UNeonBlueprintFunctionLibrary::MovementStopDesiredActiveMontage(AActor* Actor, UAnimSequenceBase* InAnimSequence,
	float InBlendOutTime, bool bInterrupt)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	UNeonCharacterMovementComponentBase* CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (nullptr == CharacterMovement)
	{
		return;
	}
	
	if (LyraCharacter->IsLocallyControlled() && CharacterMovement->HasValidPlayerInput())
	{
		
		LyraCharacter->StopDesiredActiveMontage(InAnimSequence, InBlendOutTime, bInterrupt);;
	}
}

void UNeonBlueprintFunctionLibrary::TryActiveInteract(AActor* Actor, FGameplayTag TriggerTag, EInteractType InteractType, int32 ConfigID, int64 InteractItemIndex, int32 InteractAbilityID)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::TryActiveInteract AbilitySystemComponent Is Null!!!!"));
		return;
	}

	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FGameplayAbilityTargetData_Interact::MakeTargetDataHandle(InteractType, ConfigID, InteractItemIndex, InteractAbilityID);
	NewEventData.TargetData = TargetData;
	AbilitySystem->HandleGameplayEvent(TriggerTag, &NewEventData);
}

const UGameplayAbility* UNeonBlueprintFunctionLibrary::FindInteractAbilityCDOByAssetTag(AActor* Actor, FGameplayTag Tag)
{

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return nullptr;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::FindInteractAbilityCDOByAssetTag AbilitySystemComponent Is Null!!!!"));
		return nullptr;
	}
	FGameplayTagContainer Tags;
	Tags.AddTag(Tag);
	TArray<FGameplayAbilitySpecHandle> AbilityHandles;
	AbilitySystem->FindAllAbilitiesWithTags(AbilityHandles, Tags);
	for (const FGameplayAbilitySpecHandle & i : AbilityHandles)
	{
		FGameplayAbilitySpec* Spec = AbilitySystem->FindAbilitySpecFromHandle(i);
		const UGameplayAbility* Ability = Spec->Ability.Get();
		if (nullptr == Ability)
		{
			NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::FindInteractAbilityCDOByAssetTag GameplayAbilitySpec->Ability Is Null!!!!"));
			continue;
		}
		if (Ability->IsA<UNeonGameplayAbility_Interact>())
		{
			return Ability;
		}
	}

	return nullptr;
}

bool UNeonBlueprintFunctionLibrary::CustomCheckAbilityTagsBlocked(AActor* Actor, FGameplayTag Tag)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::CustomCheckAbilityTagsBlocked AbilitySystemComponent Is Null!!!!"));
		return false;
	}

	FGameplayTagContainer Tags;
	Tags.AddTag(Tag);
	return AbilitySystem->AreAbilityTagsBlocked(Tags);
}

void UNeonBlueprintFunctionLibrary::CancelAbilitiesByWithTag(AActor* Actor, FGameplayTag Tag)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonAbilitySystem, Warning, TEXT("UNeonBlueprintFunctionLibrary::CancelAbilitiesByWithTag AbilitySystemComponent Is Null!!!!"));
		return;
	}
	FGameplayTagContainer WithTags;
	WithTags.AddTag(Tag);
	AbilitySystem->CancelAbilities(&WithTags);
}

void UNeonBlueprintFunctionLibrary::CancelAbilitiesByWithoutTag(AActor* Actor, FGameplayTag Tag)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonAbilitySystem, Warning, TEXT("UNeonBlueprintFunctionLibrary::CancelAbilitiesByWithoutTag AbilitySystemComponent Is Null!!!!"));
		return;
	}
	FGameplayTagContainer WithoutTags;
	WithoutTags.AddTag(Tag);
	AbilitySystem->CancelAbilities(nullptr, &WithoutTags);
}

void UNeonBlueprintFunctionLibrary::TryActiveWater(AActor* Actor, FGameplayTag TriggerTag, FGameplayAbilityTargetData_Water TargetData_Water)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* AbilitySystem = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == AbilitySystem)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("UNeonBlueprintFunctionLibrary::TryActiveInteract AbilitySystemComponent Is Null!!!!"));
		return;
	}

	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FGameplayAbilityTargetData_Water::MakeTargetDataHandle(TargetData_Water.WaterDepth);
	NewEventData.TargetData = TargetData;
	AbilitySystem->HandleGameplayEvent(TriggerTag, &NewEventData);
}
#pragma endregion

#pragma region Collision
ECollisionChannel UNeonBlueprintFunctionLibrary::ObjectTypeConvertToChannel(TEnumAsByte<EObjectTypeQuery> ObjectTypes)
{
	return UEngineTypes::ConvertToCollisionChannel(ObjectTypes.GetValue());
}
#pragma endregion

#pragma region Projectile
void UNeonBlueprintFunctionLibrary::CalculateProjectileSolution(FProjectileSolution& ProjectileSolution,
                                                                const FProjectileCalculationParams& Params)
{
	ProjectileSolution = FProjectileSolution();
	FVector Offset = RandomPointInCircle(Params.UniformSamplingRadius);
	FVector NewTargetLocation = Params.TargetLocation + Offset;
	const float HorizontalDistance = FVector::DistXY(NewTargetLocation, Params.StartLocation);
    const float FlyingTime = HorizontalDistance / Params.HorizontalVelocity;
    const float MaxHeightCap = FMath::Max(Params.StartLocation.Z, NewTargetLocation.Z) + Params.MaxHeight;
    const float DeltaZ = NewTargetLocation.Z - Params.StartLocation.Z;
	
    if (HorizontalDistance < KINDA_SMALL_NUMBER)
    {
    	return;
    }
    
    bool bValidSolutionFound = false;
    float Gravity = 0.0f;
    float VelocityZ = 0.0f;
    
    float LowAngle = Params.MinLaunchAngle;
    float HighAngle = Params.MaxLaunchAngle;
    float CurrentAngle = (LowAngle + HighAngle) * 0.5f;
    
    int32 Iterations = 0;
    const int32 MaxIterations = 10;
    
    while ((HighAngle - LowAngle) > Params.AngleTolerance && Iterations++ < MaxIterations)
    {
    	// Initial velocity based on the angle
    	VelocityZ = Params.HorizontalVelocity * FMath::Tan(FMath::DegreesToRadians(CurrentAngle));
    	Gravity = 2 * (VelocityZ * FlyingTime - DeltaZ) / FMath::Square(FlyingTime);

    	// Gravity now enough, increase angle for higher vertical speed
        if (Gravity < Params.MinGravityAllowed)
        {
            LowAngle = CurrentAngle;
        }
        else
        {
            if (Gravity > 0)
            {
            	// calculate peak / vertex
                const float PeakTime = FMath::Clamp(VelocityZ / Gravity, 0.0f, FlyingTime);
                const float PeakHeight = Params.StartLocation.Z + VelocityZ * PeakTime - 0.5 * Gravity * FMath::Square(PeakTime);
                
                if (PeakHeight <= MaxHeightCap)
                {
                    bValidSolutionFound = true;
                    break;
                }
                else
                {
                	// Exceed height limits, reduce the angle
                    HighAngle = CurrentAngle;
                }
            }
            else
            {
            	// Invalid gravity, increase the angle
                LowAngle = CurrentAngle;
            }
        }
        CurrentAngle = (LowAngle + HighAngle) * 0.5f;
    }
    
	// Fall back to Max Height
    if (!bValidSolutionFound)
    {
        const float a = 0.25f * FMath::Pow(FlyingTime, 4);
        const float b = FMath::Square(FlyingTime) * (DeltaZ - 2.0f * (MaxHeightCap - Params.StartLocation.Z));
        const float c = FMath::Square(DeltaZ);
        const float Discriminant = b * b - 4 * a * c;
    	
    	if (Discriminant < 0)
    	{
    		return;
    	}
    	
        Gravity = (-b + FMath::Sqrt(Discriminant)) / (2 * a);
        
        if (Gravity < 0)
        {
            ProjectileSolution = FProjectileSolution();
        	return;
        }
    	// Get velocity with g
        VelocityZ = FMath::Sqrt(2 * Gravity * (MaxHeightCap - Params.StartLocation.Z));
    	bValidSolutionFound = true;
    }

	// Valid solution
	if (bValidSolutionFound)
	{
		const float RiseTime = VelocityZ / Gravity;
		ProjectileSolution.InitialVelocity = FVector(
			(NewTargetLocation.X - Params.StartLocation.X) / HorizontalDistance * Params.HorizontalVelocity,
			(NewTargetLocation.Y - Params.StartLocation.Y) / HorizontalDistance * Params.HorizontalVelocity,
			VelocityZ
		);
		ProjectileSolution.Gravity = Gravity;
		ProjectileSolution.RiseTime = RiseTime;
		ProjectileSolution.bIsValid = true;
	}
}

float UNeonBlueprintFunctionLibrary::CalculateProjectileSpeed(const FVector& StartLocation,
	const FVector& TargetLocation, float FixedLaunchAngleDegrees, float Gravity)
{
	if (FixedLaunchAngleDegrees <= 0.0f || FixedLaunchAngleDegrees >= 90.0f) {
		UE_LOG(LogTemp, Warning, TEXT("出射角必须严格在0~90度之间（不包含0和90）！"));
		return 0.0f;
	}
	if (Gravity <= 0.0f) {
		UE_LOG(LogTemp, Warning, TEXT("gravity<=0"));
		return 0.0f;
	}

	const float HorizontalDistance = FVector::DistXY(StartLocation, TargetLocation);
	if (HorizontalDistance < KINDA_SMALL_NUMBER) { // 水平距离过小（几乎重合）
		UE_LOG(LogTemp, Warning, TEXT("出射点与目标水平距离过小！"));
		return 0.0f;
	}
	const float VerticalDisplacement = TargetLocation.Z - StartLocation.Z; // 目标Z - 起点Z（可正可负）

	const float ThetaRadians = FMath::DegreesToRadians(FixedLaunchAngleDegrees);
	const float SinTheta = FMath::Sin(ThetaRadians);
	const float CosTheta = FMath::Cos(ThetaRadians);
	const float TanTheta = FMath::Tan(ThetaRadians);

	const float Term = HorizontalDistance * TanTheta - VerticalDisplacement;
	if (Term <= KINDA_SMALL_NUMBER) { 
		UE_LOG(LogTemp, Warning, TEXT("无有效初速度解（Term = %f <= 0）"), Term);
		return 0.0f;
	}

	const float V0Squared = (Gravity * HorizontalDistance * HorizontalDistance) / (2 * CosTheta * (HorizontalDistance * SinTheta - VerticalDisplacement * CosTheta));
	if (V0Squared <= KINDA_SMALL_NUMBER) {
		UE_LOG(LogTemp, Warning, TEXT("初速度计算无效（V0² = %f <= 0）"), V0Squared);
		return 0.0f;
	}

	return FMath::Sqrt(V0Squared);
}

bool UNeonBlueprintFunctionLibrary::CalculateProjectileAngle(
	const FVector& StartLocation,
	const FVector& TargetLocation,
	float ProjectileSpeed,
	bool bUseHighAngle,
	float& OutLaunchAngleDegrees,
	float Gravity)
{
	// 输入有效性检查
	if (ProjectileSpeed <= 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("初速度必须大于零"));
		return false;
	}

	if (Gravity <= 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("重力必须大于零"));
		return false;
	}

	float DeltaX = FVector::DistXY(StartLocation, TargetLocation); // 水平距离
	if (DeltaX < KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogTemp, Warning, TEXT("水平距离太小"));
		return false;
	}

	float DeltaZ = TargetLocation.Z - StartLocation.Z; // 高度差

	float V = ProjectileSpeed;
	float G = Gravity;

	float V2 = V * V;
	float V4 = V2 * V2;
	float GX = G * DeltaX;

	// 判别式
	float Discriminant = V4 - G * (G * DeltaX * DeltaX + 2 * DeltaZ * V2);
	if (Discriminant < 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("无有效发射角解，判别式 < 0"));
		return false;
	}

	float SqrtDiscr = FMath::Sqrt(Discriminant);

	// 两个角度的tan值
	float TanTheta1 = (V2 + SqrtDiscr) / GX;
	float TanTheta2 = (V2 - SqrtDiscr) / GX;

	float Angle1 = FMath::RadiansToDegrees(FMath::Atan(TanTheta1));
	float Angle2 = FMath::RadiansToDegrees(FMath::Atan(TanTheta2));

	// 选择返回高角还是低角
	if (bUseHighAngle)
	{
		// 角度可能超过90°，剔除非法值，只返回有效且较大的角度
		if (Angle1 > Angle2)
			OutLaunchAngleDegrees = Angle1;
		else
			OutLaunchAngleDegrees = Angle2;
	}
	else
	{
		// 选择较小的正角度，且角度大于0
		TArray<float> ValidAngles;
		ValidAngles.Add(Angle1);
		ValidAngles.Add(Angle2);
		if (ValidAngles.Num() == 0)
			return false;
		OutLaunchAngleDegrees = FMath::Min(ValidAngles[0], ValidAngles.Num() > 1 ? ValidAngles[1] : ValidAngles[0]);
	}

	return true;
}

#pragma endregion

#pragma region Character
// 是否是玩家
bool UNeonBlueprintFunctionLibrary::IsPlayer(AActor* Actor)
{
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Actor))
	{
		return DamageableTarget->GetRoleType() == ERoleType::Player ;
	}
	return false;
}

// 是否是怪物
bool UNeonBlueprintFunctionLibrary::IsMonster(AActor* Actor)
{
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Actor))
	{
		return DamageableTarget->GetRoleType() == ERoleType::Monster;
	}
	return false;
}

// 是否是玩家机器人
bool UNeonBlueprintFunctionLibrary::IsBot(AActor* Actor)
{
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Actor))
	{
		return DamageableTarget->GetRoleType() == ERoleType::Bot;
	}
	return false;
}

bool UNeonBlueprintFunctionLibrary::IsFriendlyAI(AActor* Actor)
{
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Actor))
	{
		return DamageableTarget->GetRoleType() == ERoleType::FriendlyAI;
	}
	return false;
}

// 是否是玩家诱饵
bool UNeonBlueprintFunctionLibrary::IsBait(AActor* Actor)
{
	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Actor))
	{
		return DamageableTarget->GetRoleType() == ERoleType::Bait;
	}
	return false;
}

void UNeonBlueprintFunctionLibrary::GetStableActorBounds(const AActor* Actor, FVector& OutBoxExtent)
{
    OutBoxExtent = FVector::ZeroVector;
    if (!Actor) return;

    Actor->ForEachComponent<UShapeComponent>(true, [&](const UShapeComponent* ShapeComp)
    {
        if (!ShapeComp->IsRegistered())
            return;

        FVector Extent = FVector::ZeroVector;

        if (const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(ShapeComp))
        {
            const float Radius = Capsule->GetScaledCapsuleRadius();
            const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
            Extent = FVector(Radius, Radius, HalfHeight);
        }
        else if (const UBoxComponent* BoxComp = Cast<UBoxComponent>(ShapeComp))
        {
            Extent = BoxComp->GetScaledBoxExtent();
        }
        else if (const USphereComponent* SphereComp = Cast<USphereComponent>(ShapeComp))
        {
            const float Radius = SphereComp->GetScaledSphereRadius();
            Extent = FVector(Radius, Radius, Radius);
        }

        if (!Extent.IsNearlyZero())
        {
        	OutBoxExtent.X = FMath::Max(OutBoxExtent.X, Extent.X);
			OutBoxExtent.Y = FMath::Max(OutBoxExtent.Y, Extent.Y);
			OutBoxExtent.Z = FMath::Max(OutBoxExtent.Z, Extent.Z);
        }
    });
}

bool UNeonBlueprintFunctionLibrary::GetIsGunAiming(ALyraCharacter* LyraCharacter)
{
	if (!LyraCharacter) return false;
	ULyraEquipmentInstance* MainHandActiveEquipmentInstance = LyraCharacter->GetMainHandActiveEquipmentInstance();
	if (!MainHandActiveEquipmentInstance) return false;
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(MainHandActiveEquipmentInstance);
	if (!ShootWeaponInstance) return false;
	return LyraCharacter->GetNeonCharacterState().bHoldGun;
}

FVector UNeonBlueprintFunctionLibrary::GetTargetFootLocation(const AActor* TargetActor)
{
	if (!IsValid(TargetActor))
	{
		return FVector::ZeroVector;
	}

	if (const ACharacter* Character = Cast<ACharacter>(TargetActor))
	{
		FVector Location = Character->GetActorLocation();
		Location.Z = Location.Z - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		return Location;
	}
	return TargetActor->GetActorLocation();
}

#pragma endregion

#pragma region DS
void UNeonBlueprintFunctionLibrary::LaunchDS()
{
	FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("RunDS.bat"));
	FPlatformProcess::CreateProc(
		*Path,
		nullptr,
		true,                  // 分离进程
		false,                 // 是否隐藏
		false,                 // 兼容选项
		nullptr,               // 可获取 ProcessID
		0,                     // 优先级
		*FPaths::ProjectDir(), // 工作目录
		nullptr                // 管道
	);
}

void UNeonBlueprintFunctionLibrary::LaunchDSBy(const FString& InExePath, const FString& InParams)
{
	UE_LOG(LogTemp, Log, TEXT("Launching DS:\n  ExePath: %s\n  Params: %s"), *InExePath, *InParams);

	FProcHandle Handle = FPlatformProcess::CreateProc(
		*InExePath,
		*InParams,
		true,
		false,
		false,
		nullptr,
		0,
		nullptr,
		nullptr
	);

	if (!Handle.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to launch Dedicated Server."));
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("Dedicated Server launched successfully."));
	}
}

void UNeonBlueprintFunctionLibrary::ClientTravel(const UObject* WorldContextObject, const FString& URL, enum ETravelType TravelType)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject->GetWorld(), 0);
}

FString UNeonBlueprintFunctionLibrary::GetLocalIP()
{
	FString Res = "";
	bool bCanBind = false;
	TSharedRef<FInternetAddr> Addr = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLocalHostAddr(*GLog, bCanBind);
	if (Addr->IsValid())
	{
		Res = Addr->ToString(false);
	}
	return Res;
}

#pragma endregion

FString UNeonBlueprintFunctionLibrary::MsgObjectToString(UBaseProtobufMsgObject* InObject)
{
	FString Res = MsgToString(InObject->GetProtobufMessage());
	return Res;

}

FString UNeonBlueprintFunctionLibrary::MsgToString(const google::protobuf::Message* const InMesg)
{
	FString Res;
	if (!InMesg) return Res;
	std::string output;
	google::protobuf::util::JsonPrintOptions options;
	options.add_whitespace = true;
	options.always_print_fields_with_no_presence = true;
	// options.always_print_primitive_fields = true; 30.0不支持这个选项
	options.preserve_proto_field_names = true;
	options.always_print_enums_as_ints = true;
	options.unquote_int64_if_possible = true;
	if (MessageToJsonString(*InMesg, &output, options).ok())
	{
		Res = FString(UTF8_TO_TCHAR(output.c_str()));
	}
	return Res;
}

FString UNeonBlueprintFunctionLibrary::GetCurrentBuildConfiguration()
{
#if UE_BUILD_SHIPPING
	return TEXT("Shipping");
#elif UE_BUILD_DEVELOPMENT
	return TEXT("Development");
#elif UE_BUILD_DEBUG
	return TEXT("Debug");
#else
	return TEXT("Unknown");
#endif
}

FString UNeonBlueprintFunctionLibrary::GetClientLogFullPath()
{
	FString LogDir = FPaths::ProjectLogDir();
	TArray<FString> LogFiles;
	IFileManager::Get().FindFiles(LogFiles, *LogDir, TEXT("log"));

	FDateTime MaxTime;
	FString LatestLogFile;
	for (const FString& LogFileName : LogFiles)
	{
		FString FullPath = LogDir / LogFileName;
		FDateTime FileTime = IFileManager::Get().GetTimeStamp(*FullPath);
		if (FileTime > MaxTime)
		{
			MaxTime = FileTime;
			LatestLogFile = FullPath;
		}
	}
	return FPaths::ConvertRelativePathToFull(LatestLogFile);
}

int32 UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(const UObject* SrcObject)
{
	if(SrcObject == nullptr)
		return INDEX_NONE;
	if(const UWorld* World = SrcObject->GetWorld())
	{
		if (ULyraTeamSubsystem* TeamSubsystem = World->GetSubsystem<ULyraTeamSubsystem>())
		{
			return TeamSubsystem->FindTeamFromObject(SrcObject);
		}
	}
	return INDEX_NONE;
}

#pragma region Respawn
bool UNeonBlueprintFunctionLibrary::FindRandomGroundLocationNearPoint(const UObject* WorldContextObject, const AActor* SelectTarget, FVector CenterLocation, float SearchRadius, int32 MaxAttempts, FVector& OutRespawnLocation)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		OutRespawnLocation = CenterLocation;
		NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("RespawnPipeline %hs , WorldContextObject or World invaild! CenterLocation: %s"), __FUNCTION__, *CenterLocation.ToString());
		return false;
	}

	// 1: 寻找稳定的地面锚点, 避免出生在空中
	FVector GroundAnchorPoint = CenterLocation;
	FVector AnchorSearchOffset = FVector(0, 0, 10000.0f); 
	// 第一次射线检测
	FHitResult FirstAnchorHitResult;
	FCollisionQueryParams AnchorCollisionParams;
	AnchorCollisionParams.bTraceComplex = false;
	AnchorCollisionParams.AddIgnoredActor(SelectTarget); // 忽略选择对象本身
	const float WalkableSurfaceZ = 0.8f;

	bool bFindGroundAnchor = false;
	if (World->LineTraceSingleByChannel(FirstAnchorHitResult, CenterLocation+AnchorSearchOffset, CenterLocation -AnchorSearchOffset, ECC_Camera, AnchorCollisionParams))
	{
		// 检查地面是否可行走
		
		if (FirstAnchorHitResult.ImpactNormal.Z > WalkableSurfaceZ)
		{
			// 找到有效的地面锚点
			GroundAnchorPoint = FirstAnchorHitResult.ImpactPoint;
			bFindGroundAnchor = true;
		}
	}
	else
	{
		// 向下没有找到任何地面, 则二次打射线, 延长射线检测范围
		FHitResult SecondAnchorHitResult;
		AnchorSearchOffset = FVector(0, 0, 20000.0f);
		if (World->LineTraceSingleByChannel(SecondAnchorHitResult, CenterLocation+AnchorSearchOffset, CenterLocation-AnchorSearchOffset, ECC_Camera, AnchorCollisionParams))
		{
			if (SecondAnchorHitResult.ImpactNormal.Z > WalkableSurfaceZ)
			{
				// 二次找到有效的地面锚点
				GroundAnchorPoint = FirstAnchorHitResult.ImpactPoint;
				bFindGroundAnchor = true;
			}
		}
	}

	// 未找到地面安全锚点
	if (!bFindGroundAnchor)
	{
		OutRespawnLocation = CenterLocation;
		NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("RespawnPipeline %hs , Ground not found! CenterLocation: %s"), __FUNCTION__, *CenterLocation.ToString());
		return false;
	}

	// 2: 以找到的地面锚点为中心，进行随机搜索
	for (int32 Attempt=0; Attempt<MaxAttempts; ++Attempt)
	{
		const FVector2D RandomOffset = FMath::RandPointInCircle(SearchRadius);
		// 使用新的、可靠的地面锚点作为中心
		const FVector RandomHorizontalPoint = GroundAnchorPoint + FVector(RandomOffset.X, RandomOffset.Y, 0.0f);

		const float FinalTraceHeight = 2000.0f; // 最终搜索的高度不需要像锚点搜索那么高
		const FVector TraceStart = RandomHorizontalPoint + FVector(0, 0, FinalTraceHeight);
		const FVector TraceEnd = RandomHorizontalPoint - FVector(0, 0, FinalTraceHeight);

		FHitResult HitResult;
		FCollisionQueryParams CollisionParams;
		CollisionParams.bTraceComplex = false;

		if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, CollisionParams))
		{
			if (HitResult.ImpactNormal.Z > WalkableSurfaceZ)
			{
				OutRespawnLocation = HitResult.ImpactPoint;
				NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("RespawnPipeline %hs , Random search success, OutRespawnLocation: %s"), __FUNCTION__, *OutRespawnLocation.ToString());
				return true;
			}
		}
	}

	// 3: 如果随机搜索也失败, 提供一个已知的、至少在地面上的安全点作为备用
	OutRespawnLocation = GroundAnchorPoint;
	NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("RespawnPipeline %hs , Random search faild, use GroundAnchorPoint: %s"), __FUNCTION__, *GroundAnchorPoint.ToString());
	return false;
}

bool UNeonBlueprintFunctionLibrary::CheckGroundIsLoaded(const UObject* WorldContextObject, const FVector& SpawnPoint)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		NEON_UE_LOG(nullptr, LogNeonBase, Log, TEXT("WorldContextObject or World invaild!"), __FUNCTION__);
		return false;
	}

	const FVector& Offset = FVector(0.0f, 0.0f, 400.0f);
	const FVector& TraceStart = SpawnPoint + Offset;
	const FVector& TraceEnd = SpawnPoint - Offset;

	FHitResult HitResult;
	FCollisionQueryParams CollisionParams;
	CollisionParams.bTraceComplex = false;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, CollisionParams))
	{
		NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("RespawnPipeline %hs, Ground in SpawnPoint is loaded, OriginPoint:%s, ImpartPoint: %s"), __FUNCTION__, *SpawnPoint .ToString(), *HitResult.ImpactPoint.ToString());
		return true;
	}
	else
	{
		NEON_UE_LOG(nullptr, LogLyra, Error, TEXT("RespawnPipeline %hs, Ground in SpawnPoint not found, OriginPoint:%s"), __FUNCTION__, *SpawnPoint.ToString());
		return false;
	}
}
#pragma endregion Respawn
