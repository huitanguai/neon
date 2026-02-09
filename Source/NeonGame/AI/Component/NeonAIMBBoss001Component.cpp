#include "NeonAIMBBoss001Component.h"

#include "NeonAIHatredComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "Base/Hit/HitReactionComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/RepLayout.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


UNeonAIMBBoss001Component::UNeonAIMBBoss001Component()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonAIMBBoss001Component::OnRegister()
{
	Super::OnRegister();
	if (GetOwner()->HasAuthority())
	{
		AllPartState.Init(true, EyesInfo.Num());
		for (auto& Ele : EyesInfo)
		{
			HorizontalLaserRecord.Add(Ele.PartName, true);
		}

		for (auto& Ele : PartGroupParams)
		{
			for (auto& PartParam : Ele.Parts)
			{
				Ele.PartsBreakNum.Add(PartParam, 0);	
			}
		}
	}
}

void UNeonAIMBBoss001Component::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ANeonAICharacter>(GetOwner());
	HitReactionComponent = OwnerCharacter->GetHitReactionComponent();
	
	if (GetOwner()->HasAuthority())
	{
		ANeonAIController* AiController = Cast<ANeonAIController>(OwnerCharacter->GetController());
		HateComponent = AiController->GetAIHatredComponent();
		//监听 Boss的部位状态改变
		HitReactionComponent->OnPartDestroyStateChangeDelegate.AddUniqueDynamic(this, &UNeonAIMBBoss001Component::OnOnPartStateChange);
		AiController->GetBehaviorChangeDelegate().AddDynamic(this, &UNeonAIMBBoss001Component::OnBossBehaviorTagChange);

		//监听BOSS房重置事件
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(FName(TEXT("Event.Task.ResetBossRoom"))), this, &ThisClass::OnRecoveryStateFromCombat);
	}

	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		ClientPartState = AllPartState;
		
		//客户端初始刷新小眼球和肺部的材质表现
		InitClientPartAppearance();

		InitPartHealthComponents();
		HitReactionComponent->OnBodyPartHealthChanged.AddUniqueDynamic(this, &UNeonAIMBBoss001Component::OnPartHpChange);
	}
}

void UNeonAIMBBoss001Component::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void UNeonAIMBBoss001Component::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (RecordedLocation)
	{
		//实时记录锁定目标的位置（如果目标无效或者  脱离了攻击视角范围，即用最后一次的位置）
		for (auto& LockTarget : LockTargets)
		{
			if (IsValid(LockTarget.Value.TargetActor))
			{
				if (CheckInSight(LockTarget.Value.TargetActor,FindPartInfo(LockTarget.Key)))
				{
					LockTarget.Value.FinalLocation = UNeonBlueprintFunctionLibrary::GetTargetFootLocation(LockTarget.Value.TargetActor);
				}
			}
		}
	}
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		CheckHpComponentHide();
	}
}

void UNeonAIMBBoss001Component::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AllPartState, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bShowPartHealth, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, BossState, SharedParams);
}

void UNeonAIMBBoss001Component::RecoverAllEyesAndNozzle()
{
	//所有肺部被破坏 所有小眼球会立即恢复最大生命值
	for (auto& Ele : EyesInfo)
	{
		if (Ele.PartType == EMBBoss001Part::SmallEyes || Ele.PartType == EMBBoss001Part::Nozzle)
		{
			RecoverPartHp(Ele.PartName);
		}
	}
				
	for (auto& Handle : EyesRecoverTimerHandle)
	{
		GetWorld()->GetTimerManager().ClearTimer(Handle.Value);
	}
}

TMap<FName, FPartInfo> UNeonAIMBBoss001Component::GetAllEyesInfo()
{
	//获取所有眼球的部位信息
	TMap<FName, FPartInfo> ReturnValue;
	for (auto& Ele : EyesInfo)
	{
		if (Ele.PartType == EMBBoss001Part::SmallEyes || Ele.PartType == EMBBoss001Part::BigEyes)
		{
			ReturnValue.Add(Ele.PartName, Ele);
		}
	}
	return ReturnValue;
}

TMap<FName, bool> UNeonAIMBBoss001Component::GetAllPartState()
{
	//获取所有部位的状态
	TMap<FName, bool> Result;
	int32 Index = 0;
	for (auto& Ele : AllPartState)
	{
		Result.Add(EyesInfo[Index].PartName, Ele);
		++Index;
	}
	return Result;
}

bool UNeonAIMBBoss001Component::GetPartIsValid(FName PartName)
{
	//查询部位的状态
	int32 Index = INDEX_NONE;
	for (int32 I = 0; I < EyesInfo.Num(); I++)
	{
		if (EyesInfo[I].PartName == PartName)
		{
			Index = I;
			break;
		}
	}

	if (AllPartState.IsValidIndex(Index))
	{
		return AllPartState[Index];
	}
	return false;
}

void UNeonAIMBBoss001Component::LaserSkillFilterTarget()
{
	//筛选 大小眼球的攻击目标
	LockTargets.Reset();
	
	ActiveEyes.Reset();
	for (auto& Ele : EyesInfo)
	{
		if (Ele.PartType == EMBBoss001Part::Lungs || Ele.PartType == EMBBoss001Part::Nozzle)
		{
			continue;
		}

		if (!GetPartIsValid(Ele.PartName))
		{
			continue;
		}
		TSet<AActor*> AllHateTarget;
		for (AActor* HateTarget : HateComponent->GetAllIdentifiedActors())
		{
			if (IsValid(HateTarget))
			{
				AllHateTarget.Add(HateTarget);
			}
		}

		TArray<AActor*> FilterTargets;
		for (AActor* HateTarget : AllHateTarget)
		{
			if (CheckInSight(HateTarget, Ele))
			{
				FilterTargets.Add(HateTarget);
			}
		}

		if (FilterTargets.Num() > 0)
		{
			int32 RandIndex = FMath::RandRange(0, FilterTargets.Num() - 1);
			FTargetInfo TargetInfo;
			TargetInfo.TargetActor = FilterTargets[RandIndex];
			TargetInfo.FinalLocation = UNeonBlueprintFunctionLibrary::GetTargetFootLocation(FilterTargets[RandIndex]);
			TargetInfo.SocketName = Ele.PartCenterSocket;
			LockTargets.Add(Ele.PartName, TargetInfo);
			ActiveEyes.Add(Ele.PartCenterSocket);
		}
	}

	if (ActiveEyes.Num() > 0)
	{
		ActivateEyes(ActiveEyes.Array());	
	}
}

void UNeonAIMBBoss001Component::ActivateEyes_Implementation(const TArray<FName>& Eyes)
{
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		if (UNiagaraSystem* Effect = EyesActiveEffect.LoadSynchronous())
		{
			DestroyEyesEffect();
			//眼睛上挂一个激活特效
			for (auto& Ele : Eyes)
			{
				UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, OwnerCharacter->GetMesh(), Ele, FVector::Zero(), FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
				if (NiagaraComponent)
				{
					EyesEffects.Add(NiagaraComponent);
				}
			}		
		}
		FTimerHandle Handle;
		GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			DestroyEyesEffect();
		}),EyesActiveEffectTime, false);
	}
}


void UNeonAIMBBoss001Component::ActivateChargeEffect_Implementation(const TArray<FName>& Eyes, UNiagaraSystem* EffectAsset, bool OpenOrClose, bool IsHorizontal)
{
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		DestroyChargeEffect();
		
		if (OpenOrClose)
		{
			if (EffectAsset)
			{
				for (auto& Ele : Eyes)
				{
					UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(EffectAsset, OwnerCharacter->GetMesh(), Ele, FVector::Zero(), FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
					if (NiagaraComponent)
					{
						NiagaraComponent->SetUsingAbsoluteRotation(true);
						if (IsHorizontal)
						{
							FRotator Temp = OwnerCharacter->GetMesh()->GetSocketRotation(Ele);
							Temp = UKismetMathLibrary::MakeRotFromZ(Temp.Vector());
							NiagaraComponent->SetWorldRotation(Temp);
						}
						ChargeEffects.Add(NiagaraComponent);
					}
				}		
			}
		}
	}
}

void UNeonAIMBBoss001Component::ActivateChargeEffectByEvent(TSoftObjectPtr<UNiagaraSystem> Asset, bool OpenOrClose, bool IsHorizontal)
{
	if (UNiagaraSystem* NiagaraSystem = Asset.LoadSynchronous())
	{
		ActivateChargeEffect(ActiveEyes.Array(), NiagaraSystem, OpenOrClose, IsHorizontal);
	}
}

void UNeonAIMBBoss001Component::StartOrEndRecordLocation(bool StartOrEnd)
{
	RecordedLocation = StartOrEnd;
	if (!StartOrEnd)
	{
		LockTargets.Empty();
	}
}

TMap<FName, FTargetInfo> UNeonAIMBBoss001Component::GetLockTargetInfo()
{
	//激光 获取发射激光信息
	TMap<FName, FTargetInfo> Result;
	for (auto& Ele : LockTargets)
	{
		if (GetPartIsValid(Ele.Key))
		{
			Result.Add(Ele.Key, Ele.Value);
		}
	}
	
	return Result;
}

TMap<FName, FTargetInfo> UNeonAIMBBoss001Component::GetLockTargetInfoByHorizontalLaser()
{
	//横向激光 获取发射激光信息 
	TMap<FName, FTargetInfo> Result;
	for (auto Ele : LockTargets)
	{
		if (GetPartIsValid(Ele.Key))
		{
			if (bool* Value = HorizontalLaserRecord.Find(Ele.Key))
			{
				Ele.Value.LeftOrRight = *Value;
				HorizontalLaserRecord.Add(Ele.Key, !(*Value));
			}
			Result.Add(Ele.Key, Ele.Value);
		}
	}
	return Result;
}

bool UNeonAIMBBoss001Component::CheckInSight(AActor* TargetActor, FPartInfo PartInfo)
{
	//检测目标是否在部位的范围内 只算XY平面角度
	FVector BossLocation = OwnerCharacter->GetActorLocation();
	FRotator BossRotation = OwnerCharacter->GetActorRotation();
	
	FVector Dir = TargetActor->GetActorLocation() - BossLocation;
	FRotator DirRot = Dir.ToOrientationRotator();

	float CurRelativeYaw = DirRot.Yaw - BossRotation.Yaw;
	if (CurRelativeYaw < 0)
	{
		CurRelativeYaw = CurRelativeYaw + 360;
	}
	
	if (PartInfo.StartYaw > PartInfo.EndYaw)
	{
		if ((CurRelativeYaw >= PartInfo.StartYaw && CurRelativeYaw <= 360)
			||(CurRelativeYaw >= .0f && CurRelativeYaw <= PartInfo.EndYaw))
		{
			return true;
		}
	}
	else
	{
		if (CurRelativeYaw >= PartInfo.StartYaw && CurRelativeYaw <= PartInfo.EndYaw)
		{
			return true;
		}
	}
	return false;
}

void UNeonAIMBBoss001Component::DestroyEyesEffect()
{
	for (auto& Ele : EyesEffects)
	{
		if (IsValid(Ele))
		{
			Ele->DestroyComponent();					
		}
	}
	EyesEffects.Reset();
}

void UNeonAIMBBoss001Component::DestroyChargeEffect()
{
	for (auto& Ele : ChargeEffects)
	{
		if (IsValid(Ele))
		{
			Ele->DestroyComponent();					
		}
	}
	ChargeEffects.Reset();
}

int32 UNeonAIMBBoss001Component::FindIndexByPartName(FName PartName)
{
	//查询Socket对应的下标
	for (int32 Index = 0; Index < EyesInfo.Num(); Index++)
	{
		if (EyesInfo[Index].PartName == PartName)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

FPartInfo UNeonAIMBBoss001Component::FindPartInfo(FName PartName)
{
	//查询Socket对应的部位信息
	for (int32 Index = 0; Index < EyesInfo.Num(); Index++)
	{
		if (EyesInfo[Index].PartName == PartName)
		{
			return EyesInfo[Index];
		}
	}
	return {};
}

void UNeonAIMBBoss001Component::ChangePartState(FName PartName, bool State)
{
	//部位状态改变
	int32 Index = FindIndexByPartName(PartName);
	if (AllPartState.IsValidIndex(Index))
	{
		AllPartState[Index] = State;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AllPartState, this);

		PartStateChangeDelegate.Broadcast(PartName, State);
		
		FPartInfo PartInfo = EyesInfo[Index];
		if (PartInfo.PartType == EMBBoss001Part::Lungs)
		{
			//肺部状态改变  检测所有肺部是否都被破坏
			bool AllLungsBreak = true;
			for (int32 I = 0; I < EyesInfo.Num(); ++I)
			{
				if (EyesInfo[I].PartType == EMBBoss001Part::Lungs)
				{
					if (AllPartState[I])
					{
						AllLungsBreak = false;
						break;
					}
				}
			}

			SetBossState(AllLungsBreak ? EBoss001State::LungsBreak : EBoss001State::LungsNormal);
			if (BossState == EBoss001State::LungsBreak)
			{
				//所有肺部被破坏 所有小眼球和喷管会立即恢复最大生命值
				RecoverAllEyesAndNozzle();
			}
		}
		else if (EyesInfo[Index].PartType == EMBBoss001Part::SmallEyes || EyesInfo[Index].PartType == EMBBoss001Part::Nozzle)
		{
			if (State)
			{
				if (auto* Temp = EyesRecoverTimerHandle.Find(PartName))
				{
					GetWorld()->GetTimerManager().ClearTimer(*Temp);
				}
			}
			else
			{
				//小眼球被破坏情况下  会在一定时间后恢复
				FTimerHandle TimerHandle;
				float Time;
				if (EyesInfo[Index].PartType == EMBBoss001Part::SmallEyes)
				{
					Time = BossState == EBoss001State::LungsNormal ? EyesRecoverTime : EyesRecoverTimeBreakDefense;
				}
				else
				{
					Time = BossState == EBoss001State::LungsNormal ? NozzleRecoverTime : NozzleRecoverTimeBreakDefense;
				}
				
				GetWorld()->GetTimerManager().SetTimer(TimerHandle, FTimerDelegate::CreateWeakLambda(this, [this, PartName]()
				{
					//恢复小眼球或者喷管的生命
					RecoverPartHp(PartName);
				}), Time, false);

				EyesRecoverTimerHandle.Add(PartName, TimerHandle);
			}
		}

		if (!State)
		{
			//部位破坏检测 是否需要修改行为树黑板值
			CheckPartGroup(EyesInfo[Index].PartName);
		}
	}
}

void UNeonAIMBBoss001Component::InitClientPartAppearance()
{
	//根据状态修改 对应材质的参数
	int32 Index = 0;
	for	(auto& Ele : AllPartState)
	{
		if (EyesInfo[Index].PartType == EMBBoss001Part::BigEyes)
		{
			BigEyesSocketName = EyesInfo[Index].HpComponentSocketName;
		}
		if (EyesInfo[Index].PartType == EMBBoss001Part::SmallEyes)
		{
			SetPartMaterialParameter(EyesInfo[Index].MaterialParameterName, Ele ? SmallEyesRecoverValue : SmallEyesDestroyValue);
		}
		else if (EyesInfo[Index].PartType == EMBBoss001Part::Lungs)
		{
			if (!Ele)
			{
				SetPartMaterialParameter(EyesInfo[Index].MaterialParameterName, LungsDestroyValue);
			}
		}
		++Index;
	}
}

void UNeonAIMBBoss001Component::SetPartMaterialParameter(FName ParameterName, float Value)
{
	int32 MaterialIndex = OwnerCharacter->GetMesh()->GetMaterialIndex(MaterialSlotName);
	if (UMaterialInterface* ParentMaterial = OwnerCharacter->GetMesh()->GetMaterial(MaterialIndex))
	{
		if (UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(ParentMaterial))
		{
			DynamicMaterial->SetScalarParameterValue(ParameterName, Value);
		}
		else
		{
			DynamicMaterial = UKismetMaterialLibrary::CreateDynamicMaterialInstance(this, ParentMaterial);
			if (DynamicMaterial)
			{
				DynamicMaterial->SetScalarParameterValue(ParameterName, Value);
				OwnerCharacter->GetMesh()->SetMaterial(MaterialIndex, DynamicMaterial);
			}
		}
	}
}

void UNeonAIMBBoss001Component::OnSmallEyesStateChange(FName SocketName, FName MaterialParameterName, bool NewState)
{
	//小眼球状态改变 会在眼球对应位置播放 破坏/恢复特效 并且修改材质的参数
	if (UNiagaraSystem* NiagaraSystem = NewState ? EyesRecoverEffect.LoadSynchronous() : EyesBreakEffect.LoadSynchronous())
	{
		FVector Location = OwnerCharacter->GetMesh()->GetSocketLocation(SocketName);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraSystem, Location);
	}
	
	SetPartMaterialParameter(MaterialParameterName, NewState ? SmallEyesRecoverValue : SmallEyesDestroyValue);
}

void UNeonAIMBBoss001Component::OnLungsStateChange(FName SocketName, FName MaterialParameterName, bool NewState)
{
	if (!NewState)
	{
		//肺部仅有破坏
		if (UNiagaraSystem* NiagaraSystem = LungsBreakEffect.LoadSynchronous())
		{
			FVector Location = OwnerCharacter->GetMesh()->GetSocketLocation(SocketName);
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraSystem, Location);
		}
		SetPartMaterialParameter(MaterialParameterName, LungsDestroyValue);
	}
}

void UNeonAIMBBoss001Component::OnNozzleStateChange(FName SocketName, bool NewState)
{
	//喷管恢复/破坏会在 对应位置播放特效
	if (UNiagaraSystem* NiagaraSystem = NewState ? NozzleRecoverEffect.LoadSynchronous() : NozzleBreakEffect.LoadSynchronous())
	{
		FVector Location = OwnerCharacter->GetMesh()->GetSocketLocation(SocketName);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraSystem, Location);
	}
	//表现形式为 做收缩动画
}

UBoss001WidgetComponent* UNeonAIMBBoss001Component::GetOrCreateHealthWidgetComponent(FName SocketName)
{
	if (auto Value = PartHealthComponents.Find(SocketName))
	{
		return *Value;
	}
	if (!Boss001WidgetComponent.Get())
	{
		return nullptr;
	}
	UBoss001WidgetComponent* HealthWidgetComponent = NewObject<UBoss001WidgetComponent>(OwnerCharacter,Boss001WidgetComponent);
	if (!HealthWidgetComponent)
	{
		return nullptr;
	}
	HealthWidgetComponent->RegisterComponent();
	HealthWidgetComponent->AttachToComponent(OwnerCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, SocketName);
	
	PartHealthComponents.Add(SocketName, HealthWidgetComponent);
	return HealthWidgetComponent;
}

void UNeonAIMBBoss001Component::InitPartHealthComponents()
{
	for (auto& Ele : EyesInfo)
	{
		float PartHealth = HitReactionComponent->GetCurrentBodyPartHealth(Ele.PartName);
		float MaxHealth = HitReactionComponent->GetMaxBodyPartHealth(Ele.PartName);
		
		if (OwnerCharacter->GetMesh()->DoesSocketExist(Ele.HpComponentSocketName))
		{
			SetPartHp(Ele.HpComponentSocketName, PartHealth / MaxHealth);
		}
	}
}

void UNeonAIMBBoss001Component::SetShowPartHealth(bool NewShowPartHealth)
{
	if (bShowPartHealth != NewShowPartHealth)
	{
		bShowPartHealth = NewShowPartHealth;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bShowPartHealth, this);
	}
}

void UNeonAIMBBoss001Component::OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior,
	FGameplayTag NewBehavior)
{
	const UNeonAIBehaviorSettings* BehaviorSetting = GetDefault<UNeonAIBehaviorSettings>();
	SetShowPartHealth(NewBehavior == BehaviorSetting->BehaviorCombatTag);
}

void UNeonAIMBBoss001Component::OnPartHpChange(const FName& BodyPartName, float OldValue, float NewValue)
{
	FPartInfo PartInfo = FindPartInfo(BodyPartName);
	if (OwnerCharacter->GetMesh()->DoesSocketExist(PartInfo.HpComponentSocketName))
	{
		float MaxHp = HitReactionComponent->GetMaxBodyPartHealth(BodyPartName);
		float Percent = NewValue / MaxHp;
		SetPartHp(PartInfo.HpComponentSocketName, Percent);
	}
}

void UNeonAIMBBoss001Component::SetPartHp(FName SocketName,float Percent)
{
 	UBoss001WidgetComponent* WidgetComponent = GetOrCreateHealthWidgetComponent(SocketName);
	if (!WidgetComponent)
	{
		return;
	}
	WidgetComponent->SetPercent(Percent);
}

void UNeonAIMBBoss001Component::CheckHpComponentHide()
{
	APawn* Self = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Self)
	{
		for (auto& Ele : PartHealthComponents)
		{
			Ele.Value->SetHiddenInGame(true);
		}
		return;
	}
	
	float DistSqr = FVector::DistSquared(OwnerCharacter->GetActorLocation(), Self->GetActorLocation());
	if (DistSqr > ShowDist * ShowDist)
	{
		for (auto& Ele : PartHealthComponents)
		{
			Ele.Value->SetHiddenInGame(true);
		}
		return;
	}
	
	for (auto& Ele : PartHealthComponents)
	{
		if (BigEyesSocketName == Ele.Key)
		{
			//大眼球血条在 所有肺部破坏后显示
			bool NewHide = true;
			if (bShowPartHealth && BossState == EBoss001State::LungsBreak)
			{
				NewHide = false;
			}
			Ele.Value->SetHiddenInGame(NewHide);
		}
		else
		{
			Ele.Value->SetHiddenInGame(!bShowPartHealth);
		}
	}
}

void UNeonAIMBBoss001Component::SetBossState(EBoss001State NewState)
{
	if (BossState != NewState)
	{
		BossState = NewState;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BossState, this);
	}
}


void UNeonAIMBBoss001Component::OnRep_AllPartState()
{
	//Boss 部位状态改变 处理客户端表现
	
	if (!HasBegunPlay())
	{
		ClientPartState = AllPartState;
		return;
	}
	
	if (ClientPartState.Num() != AllPartState.Num())
	{
		return;
	}

	for (int32 Index = 0; Index < AllPartState.Num(); Index++)
	{
		bool NewState = AllPartState[Index];
		bool OldState = ClientPartState[Index];

		FPartInfo PartInfo = EyesInfo[Index];
		if (NewState != OldState)
		{
			if (PartInfo.PartType == EMBBoss001Part::SmallEyes)
			{
				//眼球状态变化
				OnSmallEyesStateChange(PartInfo.PartCenterSocket, PartInfo.MaterialParameterName, NewState);
			}
			else if (PartInfo.PartType == EMBBoss001Part::Lungs)
			{
				//肺部状态变化
				OnLungsStateChange(PartInfo.PartCenterSocket, PartInfo.MaterialParameterName, NewState);
			}
			else if (PartInfo.PartType == EMBBoss001Part::Nozzle)
			{
				//喷管状态变化
				OnNozzleStateChange(PartInfo.PartCenterSocket, NewState);
			}
		}
	}
	
	ClientPartState = AllPartState;
}

void UNeonAIMBBoss001Component::OnPartStateChange(FName PartName, bool NewState)
{
	//从伤害系统监听
	bool CurState = GetPartIsValid(PartName);
	if (NewState == CurState)
	{
		return;
	}
	ChangePartState(PartName, NewState);
}

void UNeonAIMBBoss001Component::RecoverPartHp(FName PartName)
{
	float MaxHp = HitReactionComponent->GetMaxBodyPartHealth(PartName);
	if (MaxHp > 0)
	{
		HitReactionComponent->BodyPartHeal(PartName, MaxHp);
	}
}

void UNeonAIMBBoss001Component::CheckPartGroup(FName PartName)
{
	int32 Min = 1;
	for (auto& Ele : PartGroupParams)
	{
		if (auto Temp = Ele.PartsBreakNum.Find(PartName))
		{
			//该组包含了破坏的部位
			//记录该组内每个部位被破坏的次数
			*Temp += 1;


			//找出最小值
			for (auto& PartParam : Ele.PartsBreakNum)
			{
				if (PartParam.Value < Min)
				{
					Min = PartParam.Value;
				}
			}
			
			if (Min == 1)
			{
				//最小值为1  代表该组部位被全部破坏一次 增加行为树黑板值
				if (ANeonAIController* AiController = Cast<ANeonAIController>(OwnerCharacter->GetController()))
				{
					int32 CurNum = AiController->GetBlackboardComponent()->GetValueAsInt(Ele.KeyName);
					AiController->GetBlackboardComponent()->SetValueAsInt(Ele.KeyName, CurNum + Ele.IncreaseValue);	
				}
				
				//将所有记录的值全部减1 比如A眼球被破坏4次 B眼球被破坏1次 算作1次全部破坏
				for (auto& PartParam : Ele.PartsBreakNum)
				{
					PartParam.Value -= 1;
				}
			}
		}
	}
}

void UNeonAIMBBoss001Component::OnOnPartStateChange(const FName& PartName, bool State)
{
	OnPartStateChange(PartName, State);
}

void UNeonAIMBBoss001Component::OnRecoveryStateFromCombat(FGameplayTag Channel, const FLyraVerbMessage& Payload)
{
	for (auto& Ele : EyesInfo)
	{
		RecoverPartHp(Ele.PartName);
	}
				
	for (auto& Handle : EyesRecoverTimerHandle)
	{
		GetWorld()->GetTimerManager().ClearTimer(Handle.Value);
	}
}
