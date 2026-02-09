#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "NeonTeamAgentBase.generated.h"


UCLASS()
class NEONGAME_API ANeonTeamAgentBase : public AActor, public ILyraTeamAgentInterface
{
	GENERATED_BODY()

public:
	ANeonTeamAgentBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

#pragma region IGenericTeamAgentInterface
protected:
	UPROPERTY(EditDefaultsOnly)
	FGenericTeamId TeamID;

public:
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
#pragma endregion IGenericTeamAgentInterface

public:
	/** 设置阵营ID, 目前玩家阵营暂定为1 */
	UFUNCTION(BlueprintCallable)
	void SetTeamId(int32 InTeamId);
};
