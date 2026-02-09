// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "UObject/Object.h"
#include "NeonBuffBase.generated.h"


class UIndicatorDescriptor;
enum EHorizontalAlignment : int;
enum EVerticalAlignment : int;
class UUserWidget;
class UAkAudioEvent;
//同一个type的Buff只能存在一个
// NeonBuffTypes.h
UENUM(BlueprintType)
enum class ENeonBuffType : uint8
{
	None                  UMETA(DisplayName="默认"),
	Burn                  UMETA(DisplayName="燃烧"),
	Ice                   UMETA(DisplayName="冰冻"), 
	Elec                  UMETA(DisplayName="电击"),
	Poison                UMETA(DisplayName="毒"),
	MorePain              UMETA(DisplayName="男士官增伤"),
	Miasma				  UMETA(DisplayName="瘴气"),
	CommandCenter		  UMETA(DisplayName="指挥中心增伤回血"),
	Fear				  UMETA(DisplayName="恐惧")
	
};


// Buff配置
USTRUCT(BlueprintType)
struct FBuffConfig
{
	GENERATED_BODY()

	// Buff配置实例
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	TSubclassOf<UNeonBuffBase> BuffClass;

	// Buff类型
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	ENeonBuffType BuffType = ENeonBuffType::None;

	// 持续时间
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float Duration = 0.f;

	// 最大叠加层数
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float MaxStacks = 1.f;

	// 每层效果数值
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float ValuePerStack = 0.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float StacksPerAdd = 1.f;

	// 每次tick的间隔
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float TickInterval = 1.0f;

	//同阵营TeamDamage
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float OverrideSameTeamDamageMultiplier = 1.0f;

	// 增伤系数
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	float DamageMultiplier = 1.0f;
};


// Buff上下文
USTRUCT(BlueprintType)
struct FBuffContext
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FHitResult HitResult;


};

//BUFF状态变化通知结构体 目前就主端角色会通知
USTRUCT(BlueprintType)
struct FBuffStatusNotify
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	ENeonBuffType BuffType = ENeonBuffType::None;

	UPROPERTY(BlueprintReadWrite)
	FSoftObjectPath BuffIconPath;

	UPROPERTY(BlueprintReadWrite)
	FLinearColor BuffIconColor;

	UPROPERTY(BlueprintReadWrite)
	bool bIsAdded = true; // true for add, false for remove

	UPROPERTY(BlueprintReadWrite)
	float RemainingTime = 0.f;
};


// Buff基类
UCLASS(Abstract, BlueprintType)
class UNeonBuffBase : public UObject
{
	GENERATED_BODY()

public:
	// Buff类型
	UPROPERTY()
	ENeonBuffType BuffType = ENeonBuffType::None;

	// Buff自增ID 每刷新一次更新一次
	UPROPERTY()
	int32 AddID = 0;
	
	// 当前层数
	UPROPERTY()
	float CurrentStacks = 0.f;

	// 剩余时间
	UPROPERTY()
	float RemainingTime = 0.f;

	// 每层效果数值
	UPROPERTY()
	float ValuePerStack = 0.f;

	// 每次tick的间隔
	UPROPERTY()
	float TickInterval = 1.0f;

	// 上次tick的时间
	UPROPERTY()
	float LastTickTime = 0.f;

	// 增伤系数
	UPROPERTY()
	float DamageMultiplier = 1.0f;

	UPROPERTY()
	float OverrideSameTeamDamageMultiplier = 1.0f;

	// 造成伤害方的阵营id【预防owner死亡，伤害判定时获取不到阵营id，如果缺省，将尝试从Instigator中获取阵营id】
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	int32 TeamID = INDEX_NONE;

	// 拥有者和施法者
	UPROPERTY()
	TWeakObjectPtr<AActor> Owner;
    
	UPROPERTY()
	TWeakObjectPtr<AActor> Instigator;

	UPROPERTY()
	FBuffContext CurrentBuffContext;

	//中BUFF的如果是角色是否显示状态图标
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	bool bShowStatusIcon = false;

	// BUFF图标路径
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly,meta = (EditCondition = "bShowStatusIcon", EditConditionHides))
	FSoftObjectPath BuffIconPath;

	// BUFFIcon颜色
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly,meta = (EditCondition = "bShowStatusIcon", EditConditionHides))
	FLinearColor BuffIconColor;

	//中BUFF的如果是角色是否添加屏幕效果
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	bool bIsApplyScreenEffect = false;
	
	// 屏幕后处理tag
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly,meta = (EditCondition = "bIsApplyScreenEffect", EditConditionHides))
	FGameplayTag ScreenEffectTag;

	//中BUFF是否PostAKEvent
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	bool bIsPostAKEventWhenAddBuff = false;
	
	//音效Event
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly,meta = (EditCondition = "bIsPostAKEventWhenAddBuff", EditConditionHides))
	TObjectPtr<UAkAudioEvent> BuffAkEvent;

	void ResetAddID()
	{
		AddID = 0;
	}

	void PlusAddID()
	{
		AddID ++;
	}
	
	// Buff效果处理函数-可被子类重写  Only HasAuthority
	virtual void ProcessBuffTick(float DeltaTime);

	// 当Buff添加或刷新时调用 多端执行
	virtual void OnBuffApplied(FBuffContext* Context);

	// 当Buff移除时调用 多端执行
	virtual void OnBuffRemoved(FBuffContext* Context);

	bool CanPlayScreenEffect() const;

	static FBuffReplicationData ToReplicationData(const UNeonBuffBase* Buff);
	static void FromReplicationData(UNeonBuffBase* Buff, const FBuffReplicationData& RepData);

protected:
	UFUNCTION(BlueprintImplementableEvent, meta=(Keywords = "delete", DisplayName = "ProcessBuffTick"))
	void ReceiveProcessBuffTick(float DeltaTime);
	UFUNCTION(BlueprintImplementableEvent, meta=(Keywords = "delete", DisplayName = "OnBuffApplied"))
	void ReceiveOnBuffApplied(const FBuffContext& Context);
	UFUNCTION(BlueprintImplementableEvent, meta=(Keywords = "delete", DisplayName = "OnBuffRemoved"))
	void ReceiveOnBuffRemoved(const FBuffContext& Context);

	UPROPERTY()
	TArray<int32> BuffAkEventPlayIDArray;

#pragma region UI
// 数据可以丢到一个struct里头
protected:
	void AddIndicatorToOwner(TSoftClassPtr<UUserWidget> WidgetClass);

	void RemoveIndicator() const;
	
	// 初始化为空
	UPROPERTY()
	TObjectPtr<UIndicatorDescriptor> Indicator = nullptr;

	
	// 是否添加2D UI标记目标
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	bool bAddIndicator = false;
	
	// 添加的UI类
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;

	// 是否在Event BindIndicator里播放结束动画再Destroy当前Widget。对应的Widget需要添加接口：IndicatorWidgetInterface， 需要在UnbindIndicator Destroy当前的Widget!
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	bool bDestroyWithAnimation = false;

	// 绑定的Socket
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	FName AttachSocket;

	// UI世界坐标的偏移
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	FVector WorldPositionOffset;

	// 对于BoundingBox的选点
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	FVector BoundingBoxAnchor = FVector(0.5f, 0.5f, 0.5f);

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	TEnumAsByte<EHorizontalAlignment> HorizontalAlign;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	TEnumAsByte<EVerticalAlignment> VerticalAlign;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, meta = (EditCondition = "bAddIndicator", EditConditionHides), Category = "UserWidget")
	bool bClampToScreen = false;
	
#pragma endregion

	UFUNCTION(BlueprintPure)
	FORCEINLINE ENeonBuffType GetBuffType() const { return BuffType; }

	UFUNCTION(BlueprintCallable)
	FORCEINLINE void SetBuffType(ENeonBuffType InBuffType) { BuffType = InBuffType; }

	UFUNCTION(BlueprintPure)
	FORCEINLINE AActor* GetOwner() const { return Owner.Get(); }

	UFUNCTION(BlueprintPure)
	FORCEINLINE AActor* GetInstigator() const { return Instigator.Get(); }

	UFUNCTION(BlueprintPure)
	FORCEINLINE float GetCurrentStacks() const { return CurrentStacks; }

	UFUNCTION(BlueprintPure)
	FORCEINLINE float GetCurrentTickInterval() const { return TickInterval; }
};

USTRUCT()
struct FBuffReplicationData
{
	GENERATED_BODY()
    
	UPROPERTY()
	TObjectPtr<AActor> Owner;
    
	UPROPERTY()
	TObjectPtr<AActor> Instigator;
    
	UPROPERTY()
	FBuffContext BuffContext;

	UPROPERTY()
	ENeonBuffType BuffType = ENeonBuffType::None;
	
	// 当前层数
	UPROPERTY()
	float CurrentStacks = 0.f;

	UPROPERTY()
	int32 AddID = 0;

	UPROPERTY()
	TSubclassOf<UNeonBuffBase> BuffClass;

	UPROPERTY()
	float RemainingTime = 0.f;

	UPROPERTY()
	int32 TeamID = INDEX_NONE;

	bool operator==(const FBuffReplicationData& Other) const
	{
		return Other.Owner == Owner && Other.Instigator == Instigator && Other.BuffType == BuffType
		&& Other.BuffClass == BuffClass && Other.CurrentStacks == CurrentStacks;
	};
};
