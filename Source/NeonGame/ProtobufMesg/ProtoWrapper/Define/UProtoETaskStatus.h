// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "UProtoETaskStatus.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProtoETaskStatus : public UObject
{
    GENERATED_BODY()
public:
	// 占位用
	static constexpr int32 _Default = 0;
	UFUNCTION(BlueprintCallable)
	static int32 Default() { return _Default; }

	// 执行中 已领取
	static constexpr int32 _InProgress = 1;
	UFUNCTION(BlueprintCallable)
	static int32 InProgress() { return _InProgress; }

	// 已经完成
	static constexpr int32 _Completed = 2;
	UFUNCTION(BlueprintCallable)
	static int32 Completed() { return _Completed; }

	// 已领奖
	static constexpr int32 _Rewarded = 3;
	UFUNCTION(BlueprintCallable)
	static int32 Rewarded() { return _Rewarded; }

};
