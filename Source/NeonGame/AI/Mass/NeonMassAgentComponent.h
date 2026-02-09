// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/GameFrameworkComponent.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityTypes.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "NeonMassAgentComponent.generated.h"

class UMassActorSubsystem;
class UMassEntitySubsystem;
class UMassSpawnerSubsystem;

/**
 * Mass Entity/Actor association component tailored to Neon requirements.
 * Server: 只负责把现有实体与复制 Actor 绑定。
 * Client: 根据 EntityConfig 构建本地 puppet entity，并将 Actor 生命周期与其绑定。
 */
UCLASS(ClassGroup=(Mass), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonMassAgentComponent : public UGameFrameworkComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:
	UNeonMassAgentComponent(const FObjectInitializer& ObjectInitializer);

	//~ Begin UActorComponent interface
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	//~ End UActorComponent interface

	//~ Begin INeonObjectPoolInterface interface
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
// ~ End INeonObjectPoolInterface interface

	/** 服务器专用：把既有 Mass Entity 与当前 Actor 绑定。 */
	void InitializeFromEntityHandle(const FMassEntityHandle& InHandle, bool bInActorOwnedByMass = true);

	/** 解除绑定。客户端会销毁自身拥有的实体，服务器仅解除 Actor Fragment。 */
	UFUNCTION(BlueprintCallable, Category="Mass")
	void ClearEntityHandle();

	/** 客户端入口：根据 EntityConfig 生成实体并绑定。 */
	UFUNCTION(BlueprintCallable, Category="Mass")
	bool SpawnClientEntityFromConfig();

	/** 主动销毁客户端拥有的实体（仅 puppet）。 */
	UFUNCTION(BlueprintCallable, Category="Mass")
	void DestroyOwnedEntity();

	UFUNCTION(BlueprintPure, Category="Mass")
	bool HasAssociatedEntity() const { return EntityHandle.IsValid(); }
	
	FMassEntityHandle GetEntityHandle() const { return EntityHandle; }

	void SetMassLOD(int32 InLOD) { LOD = InLOD; }

	int32 GetMassLOD() const { return LOD; }

protected:
	bool CanMassRegister() const;
	void HandleClientRegistration();
	void ApplyActorBinding(bool bInActorOwnedByMass);
	void ResetActorBinding();
	void SyncEntityTransformToActor();
	bool ResolveClientEntityConfig(FMassEntityConfig& OutConfig);

	UMassEntitySubsystem* GetEntitySubsystem() const;
	UMassSpawnerSubsystem* GetSpawnerSubsystem() const;
	UMassActorSubsystem* GetActorSubsystem() const;

protected:
	/** 当前绑定的 Mass 实体。 */
	UPROPERTY(Transient)
	FMassEntityHandle EntityHandle;

	/** 是否由组件自行生成并管理生命周期。 */
	UPROPERTY(Transient)
	bool bOwnsEntityLifecycle = false;

	/** Actor 是否由 Mass 生成。客户端的 replicated Actor 仍会置为 false。 */
	UPROPERTY(Transient)
	bool bActorOwnedByMass = false;

	UPROPERTY(Transient)
	int32 LOD = -1;
};
