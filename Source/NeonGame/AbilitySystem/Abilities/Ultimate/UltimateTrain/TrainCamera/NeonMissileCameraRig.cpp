#include "NeonMissileCameraRig.h"
#include "CameraAnimationSequence.h"
#include "CustomUltimateTrainCameraLogicBase.h"
#include "DataRegistrySubsystem.h"
#include "LyraLogChannels.h"
#include "MovieScene.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/Ultimate/NeonStageMissileBase.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainCarriageBase.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonUltimateLaunchPolicyBase.h"
#include "BpFuncLibrary/Localization/NeonL10NFunctionLibrary.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Engine.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Messages/NeonGameplayMessageStructType.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Sections/MovieSceneFloatSection.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Tracks/MovieSceneFloatTrack.h"


ANeonMissileCameraRig::ANeonMissileCameraRig()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 创建Scene组件作为根组件
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootSceneComponent;

	CaptureComponent2D = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCaptureComponent2D"));
	CaptureComponent2D->SetupAttachment(RootComponent);
	
	// UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	// EmitEventHandle = MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag("Event.Skill.BaseEmit.Launch"), this, &ThisClass::OnEmitEventHandle);
}

void ANeonMissileCameraRig::BeginPlay()
{
	Super::BeginPlay();
	

	UE_LOG(LogNeonSkill, Log, TEXT("ANeonMissileCameraRig BeginPlay %p"),this);
	if (GetWorld())
	{
		SetActorTickEnabled(true);
		FTimerManagerTimerParameters TimerParameters;
		TimerParameters.bMaxOncePerFrame = true;
		TimerParameters.bLoop= true;
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindUObject(this,&ANeonMissileCameraRig::UpdateCapture);
		GetWorld()->GetTimerManager().SetTimer(TimerHandle,TimerDelegate,CaptureInterval,TimerParameters);
		UpdateCapture();
	}
}

void ANeonMissileCameraRig::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UE_LOG(LogNeonSkill, Log, TEXT("ANeonMissileCameraRig EndPlay %p"),this);

	GetWorld()->GetTimerManager().ClearTimer(TimerHandle);

	Super::EndPlay(EndPlayReason);
}

static float GetSkeleMeshScale(TObjectPtr<AActor> MissileInst)
{
	if (ANeonStageMissileBase* StageMissileBase = Cast<ANeonStageMissileBase>(MissileInst))
	{
		return StageMissileBase->GetSkeleMeshScale();
	}
	else
	{
		return 1.0f;
	}
}

void ANeonMissileCameraRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(OwnerCarriage) || !IsValid(CameraConfig))
	{
		return;
	}
	//Used to Pause Time Add
	float DeltaTimeRatio = 1.f;
	
	FUltimateTrainCameraSectionData NextSectionData;
	if (CameraConfig.Get()->GetNexSectionData(CurrentCameraSectionData,NextSectionData))
	{
		if (PreNextSectionData != NextSectionData)
		{
			if (CurrentTime >= (NextSectionData.StartTime - CurrentCameraSectionData.BlendOutTime) && CurrentCameraSectionData.FocusType != NextSectionData.FocusType)
			{
				if (IsSectionFocusDataValid(NextSectionData))
				{
					PreNextSectionData = NextSectionData;
					//Do Current BlendOut
					UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
					MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(ULTIMATECAMERABLENDOUTTAG), FUltimateTrainCameraBlendEventData(CurrentCameraSectionData.BlendOutTime));
				}
				else
				{
					//No Valid Next Focus Target,Pause time 
					DeltaTimeRatio = 0.f;
				}
			}
		}
	}
	
	if (CameraConfig.Get()->GetSectionByTime(CurrentTime) != CurrentCameraSectionData)
	{
		FUltimateTrainCameraSectionData PreSectionData= CameraConfig.Get()->GetSectionByTime(CurrentTime);
		if (IsSectionFocusDataValid(PreSectionData))
		{
			switch (PreSectionData.FocusType)
			{
			case UltimateTrainCameraFocusType::OwnerTrainCarriage:
				{
					CurrentFocusActor = OwnerCarriage;
				}
				break;
			case UltimateTrainCameraFocusType::FistMissileInstance:
				{
					if (PolicyInstanceHandle.GetInstanceItem() && PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance().Num() > 0)
					{
						CurrentFocusActor = PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance()[0];
					}
				}
				break;
			case UltimateTrainCameraFocusType::LastMissileInstance:
				{
					if (PolicyInstanceHandle.GetInstanceItem() && PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance().Num() > 0)
					{
						CurrentFocusActor = PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance().Last();
					}
				}
				break;
			default:
				break;
			}
			if (CurrentCameraSectionData.FocusType != PreSectionData.FocusType)
			{
				//Do Current BlendIn
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
				MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(ULTIMATECAMERABLENDINTAG), FUltimateTrainCameraBlendEventData(CurrentCameraSectionData.BlendInTime));
			}
			
			CurrentCameraSectionData = PreSectionData;
			CurrentProgress = 0.f;
		}
	}
	
	
	FSoftObjectPath* CurrentAnimationPath = &CurrentCameraSectionData.CameraAnimation;
	CurrentTime += (DeltaTime * DeltaTimeRatio);
	CurrentProgress += (DeltaTime * DeltaTimeRatio);
		// 相机运镜逻辑
	if (IsValid(CurrentFocusActor))
	{
		FTransform FinalTransform;
		float CameraFOV;
		if (CurrentAnimationPath)
		{
			FTransform CameraTransform;
			// 获取动画进度对应的变换
			if (GetAnimationTransformAtProgress(*CurrentAnimationPath, CurrentProgress, CameraTransform))
			{
				const FTransform FocusTransform = CurrentFocusActor->GetActorTransform();
				float MeshScale = GetSkeleMeshScale(CurrentFocusActor);
				// 将曲线中的相对变换应用到导弹的变换上
				FVector RelativeLocation = CameraTransform.GetLocation() * MeshScale;
				FQuat RelativeRotation = CameraTransform.GetRotation();
				FVector RelativeScale = CameraTransform.GetScale3D();
				FRotator CurrentRotator = RelativeRotation.Rotator();
				FRotator CorrectRotator(CurrentRotator.Yaw, CurrentRotator.Roll, CurrentRotator.Pitch);
				RelativeRotation = FQuat(CorrectRotator);

				// 计算最终的世界变换
		
				FinalTransform.SetLocation(FocusTransform.TransformPosition(RelativeLocation));
				FinalTransform.SetRotation(FocusTransform.GetRotation() * RelativeRotation);
				FinalTransform.SetScale3D(RelativeScale);

				if (bDrawDebug)
				{
					// 输出相对变换和最终变换信息
					UE_LOG(LogNeonSkill, Log, TEXT("Relative Transform - Location: %s, Rotation: %s, Scale: %s"),
						   *RelativeLocation.ToString(),
						   *RelativeRotation.Rotator().ToString(),
						   *RelativeScale.ToString());

					UE_LOG(LogNeonSkill, Log, TEXT("Final Transform - Location: %s, Rotation: %s, Scale: %s"),
						   *FinalTransform.GetLocation().ToString(),
						   *FinalTransform.GetRotation().Rotator().ToString(),
						   *FinalTransform.GetScale3D().ToString());

					if (GEngine)
					{
						GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Green,
														 FString::Printf(TEXT("Relative - Loc: %s, Rot: %s"),
																		 *RelativeLocation.ToString(),
																		 *RelativeRotation.Rotator().ToString()));

						GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Blue,
														 FString::Printf(TEXT("Final - Loc: %s, Rot: %s"),
																		 *FinalTransform.GetLocation().ToString(),
																		 *FinalTransform.GetRotation().Rotator().ToString()));
					}
				}
			}
		}
		
		//CustomCalculate
		if (IsValid(CustomLogicObject) && CurrentCameraSectionData.FocusType == UltimateTrainCameraFocusType::CustomLogicTransform)
		{
			CustomLogicObject->OnCalculatedCameraTransform(CurrentTime,FinalTransform);
		}
		if (FinalTransform.IsValid())
		{
			// FOV设置保持不变
			if (GetAnimationFOVAtProgress(*CurrentAnimationPath, CurrentProgress, CameraFOV))
			{
				if (bDrawDebug)
				{
					UE_LOG(LogNeonSkill, Log, TEXT("Camera FOV: %f"), CameraFOV);
					if (GEngine)
					{
						GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Red,
														 FString::Printf(TEXT("Camera FOV: %.2f"), CameraFOV));
					}
				}
				CaptureComponent2D->FOVAngle = CameraFOV;
			}
			SetActorTransform(FinalTransform);
		}
	}
}

FText ANeonMissileCameraRig::GetSkillDescribeString()
{
	int32 SkillID = GetTarinBase()->GetUltimateSkillID(PlayerUID);;
	
	FDataRegistryId ItemConfig("ItemConfig", FName(FString::FromInt(SkillID)));
	if(const FTableCfg_Item* SkillConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FTableCfg_Item>(ItemConfig))
	{
		return  FText::Format(UNeonL10NFunctionLibrary::GetCodeText("Skill_type_UltimateCamera"),SkillConfig->Name);
	}
	return FText();
}

bool ANeonMissileCameraRig::GetAnimationTransformAtProgress(const FSoftObjectPath& AnimationPath, float Progress, FTransform& OutTransform)
{
	if (UObject* LoadedSequence = AnimationPath.TryLoad())
	{
		if (UMovieSceneSequence* Sequence = Cast<UMovieSceneSequence>(LoadedSequence))
		{
			if (const UMovieScene* MovieScene = Sequence->GetMovieScene())
			{
				if (MovieScene->GetBindings().Num() == 0)
				{
					return false;
				}

				const FGuid RootBinding = MovieScene->GetBindings()[0].GetObjectGuid();

				UMovieScene3DTransformTrack* TransformTrack = MovieScene->FindTrack<UMovieScene3DTransformTrack>(RootBinding);
				if (!TransformTrack)
				{
					return false;
				}

				const TRange<FFrameNumber> PlaybackRange = MovieScene->GetPlaybackRange();
				const int32 StartFrame = PlaybackRange.GetLowerBoundValue().Value;
				const int32 EndFrame = PlaybackRange.GetUpperBoundValue().Value;
				const int32 Duration = EndFrame - StartFrame;

				const FFrameNumber FrameNumber(StartFrame + FMath::RoundToInt(Progress * Duration));

				UMovieScene3DTransformSection* TransformSection = Cast<UMovieScene3DTransformSection>(TransformTrack->FindSection(FrameNumber));
				if (!TransformSection)
				{
					return false;
				}

				FMovieSceneChannelProxy& ChannelProxy = TransformSection->GetChannelProxy();

				TArrayView<FMovieSceneDoubleChannel*> TranslationChannels = ChannelProxy.GetChannels<FMovieSceneDoubleChannel>();

				FVector Translation(0.f), Scale(1.f);
				FRotator Rotation(0.f);

				if (TranslationChannels.Num() >= 9) // 确保有足够的通道
				{
					double X = 0.0, Y = 0.0, Z = 0.0;
					TranslationChannels[0]->Evaluate(FrameNumber, X);
					TranslationChannels[1]->Evaluate(FrameNumber, Y);
					TranslationChannels[2]->Evaluate(FrameNumber, Z);
					Translation = FVector(X, Y, Z);

					TranslationChannels[3]->Evaluate(FrameNumber, X);
					TranslationChannels[4]->Evaluate(FrameNumber, Y);
					TranslationChannels[5]->Evaluate(FrameNumber, Z);
					Rotation = FRotator(X, Y, Z);

					TranslationChannels[6]->Evaluate(FrameNumber, X);
					TranslationChannels[7]->Evaluate(FrameNumber, Y);
					TranslationChannels[8]->Evaluate(FrameNumber, Z);
					Scale = FVector(X, Y, Z);
				}

				OutTransform.SetComponents(Rotation.Quaternion(), Translation, Scale);
				return true;
			}
		}
	}
	return false;
}

bool ANeonMissileCameraRig::GetAnimationFOVAtProgress(const FSoftObjectPath& AnimationPath, float Progress, float& OutFOV)
{
	if (UObject* LoadedSequence = AnimationPath.TryLoad())
	{
		if (UMovieSceneSequence* Sequence = Cast<UMovieSceneSequence>(LoadedSequence))
		{
			if (const UMovieScene* MovieScene = Sequence->GetMovieScene())
			{
				if (MovieScene->GetBindings().Num() < 2)
				{
					return false;
				}

				const FGuid RootBinding = MovieScene->GetBindings()[1].GetObjectGuid();

				UMovieSceneFloatTrack* FOVTrack = MovieScene->FindTrack<UMovieSceneFloatTrack>(RootBinding);
				if (!FOVTrack)
				{
					return false;
				}

				const TRange<FFrameNumber> PlaybackRange = MovieScene->GetPlaybackRange();
				const int32 StartFrame = PlaybackRange.GetLowerBoundValue().Value;
				const int32 EndFrame = PlaybackRange.GetUpperBoundValue().Value;
				const int32 Duration = EndFrame - StartFrame;
				const FFrameNumber FrameNumber(StartFrame + FMath::RoundToInt(Progress * Duration));

				UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(FOVTrack->FindSection(FrameNumber));
				if (!FloatSection)
				{
					return false;
				}

				const FMovieSceneFloatChannel* FloatChannel = FloatSection->GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
				if (FloatChannel)
				{
					float Value = 90.0f; // 默认FOV值
					if (FloatChannel->Evaluate(FrameNumber, Value))
					{
						OutFOV = Value;
						return true;
					}
				}
			}
		}
	}
	return false;
}

void ANeonMissileCameraRig::ClosePreviewWidget()
{
	FNeonStatusMonitorChangeMessageData MessageData;
	MessageData.IsOpen = false;
	MessageData.CloseByContentTrigger = true;
	MessageData.Title = GetSkillDescribeString();
	MessageData.ContentWidgetClass = CameraConfig->UIContentWidgetClass;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(STATUS_MONITOR_CHANGE_MESSAGE_TAG),MessageData);
}

void ANeonMissileCameraRig::UpdateCapture()
{
	if (CaptureComponent2D)
	{
		CaptureComponent2D->CaptureScene();
	}
}

bool ANeonMissileCameraRig::IsSectionFocusDataValid(const FUltimateTrainCameraSectionData& CheckData) const
{
	FUltimateTrainCameraSectionData PreSectionData= CheckData;
	bool CanChange = false;

	switch (PreSectionData.FocusType)
	{
	case UltimateTrainCameraFocusType::OwnerTrainCarriage:
		{
			if (IsValid(OwnerCarriage))
			{
				CanChange = true;
			}
		}
		break;
	case UltimateTrainCameraFocusType::FistMissileInstance:
		{
			if (PolicyInstanceHandle.GetInstanceItem() && PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance().Num() > 0)
			{
				CanChange = true;
			}
		}
		break;
	case UltimateTrainCameraFocusType::LastMissileInstance:
		{
			if (PolicyInstanceHandle.GetInstanceItem() && PolicyInstanceHandle.GetInstanceItem()->GetInstance()->GetAllLaunchInstance().Num() > 0)
			{
				CanChange = true;
			}
		}
		break;
	default:
		break;
	}
	return CanChange;
}

void ANeonMissileCameraRig::OnLaunchMissile()
{
	UE_LOG(LogNeonSkill, Log, TEXT("ANeonMissileCameraRig OnLaunchMissile %p"),this);
	SetActorTickEnabled(true);
	
	if (TimerHandle.IsValid())
	{
		UKismetSystemLibrary::K2_UnPauseTimerHandle(this,TimerHandle);
	}
	else
	{

	}
}

void ANeonMissileCameraRig::OnLaunchComplete()
{
	if (IsValid(CameraConfig))
	{
		SetLifeSpan(CameraConfig->DelayDisableTime + 0.5f);
		
		if (CameraConfig->DelayDisableTime > 0)
		{
			FTimerHandle CloseTimerHandle;
			GetWorld()->GetTimerManager().SetTimer(CloseTimerHandle,this,&ThisClass::ClosePreviewWidget,CameraConfig->DelayDisableTime,false);
		}
		else
		{
			ClosePreviewWidget();
		}
	}
	else
	{
		SetLifeSpan( 1.f);
	}
	
}

void ANeonMissileCameraRig::InitData(ANeonTrainCarriageBase* TrainCarriage,FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle)
{
	OwnerCarriage = TrainCarriage;
	SetCameraConfig(TrainCarriage->GetCarriageAnimDataConfig());
	PolicyInstanceHandle = NewPolicyInstanceHandle;
	
	
				
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);

	FNeonStatusMonitorChangeMessageData MessageData;
	MessageData.IsOpen = true;
	MessageData.CloseByContentTrigger = true;
	MessageData.Title = GetSkillDescribeString();
	MessageData.ContentWidgetClass = CameraConfig->UIContentWidgetClass;
	MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(STATUS_MONITOR_CHANGE_MESSAGE_TAG),MessageData);
}

void ANeonMissileCameraRig::SetCameraConfig(UUltimateTrainCameraConfig* NewCameraConfig)
{
	if (IsValid(NewCameraConfig) && NewCameraConfig != CameraConfig)
	{
		CameraConfig = NewCameraConfig;	
		if (IsValid(CameraConfig.Get()->CustomLogicClass))
		{
			CustomLogicObject = NewObject<UCustomUltimateTrainCameraLogicBase>(this);
			CustomLogicObject->Init(this);
		}
	}
}

void ANeonMissileCameraRig::AttachToTarget(AActor* TargetActor, USceneComponent* SKMComp, FName SocketName)
{
	// Skeletal Mesh
	if (SKMComp && SKMComp->DoesSocketExist(SocketName))
	{
		FTransform AttachTransform(FVector(0.0f, 0.0f, 0.0f));
		SetActorRelativeTransform(AttachTransform);
		RootComponent->AttachToComponent(SKMComp, FAttachmentTransformRules::KeepRelativeTransform, SocketName);
		AttachedTarget = TargetActor;
		return;
	}

	if (TargetActor)
	{
		// RootComponent
		if (USceneComponent* AttachTarget = TargetActor->GetRootComponent())
		{
			if (AttachTarget->DoesSocketExist(SocketName))
			{
				RootComponent->AttachToComponent(AttachTarget, FAttachmentTransformRules::KeepRelativeTransform, SocketName);
				AttachedTarget = TargetActor;
			}
		}
	}
}

void ANeonMissileCameraRig::DetachFromTarget()
{
	if (AttachedTarget)
	{
		RootComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		AttachedTarget = nullptr;
	}
}
