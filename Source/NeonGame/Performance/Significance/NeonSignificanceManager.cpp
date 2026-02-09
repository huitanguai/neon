#include "NeonSignificanceManager.h"

#include "NeonSignificanceProvider.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"

UNeonSignificanceManager::UNeonSignificanceManager()
{
	//allow disable via commandline
	if (FParse::Param(FCommandLine::Get(), TEXT("DisableSigMgr")))
	{
		bEnabled = false;
	}
	else
	{
		//CDO阶段调用，时机太早，不能使用UNeonSettingsLocal，只能直接读取配置文件.
		// if (UNeonSettingsLocal* Settings = UNeonSettingsLocal::Get())
		// {
		// 	bEnabled = Settings->GetEnableSignificanceManager();
		// }
		// FString ScriptEngineCategory = TEXT("/Script/Engine.Engine");
		// FString GameUserSettingsCategory = TEXT("/Script/Engine.GameUserSettings");
		//
		// GConfig->GetString(*ScriptEngineCategory, TEXT("GameUserSettingsClassName"), GameUserSettingsCategory, GEngineIni);
		// GConfig->GetBool(*GameUserSettingsCategory, TEXT("bEnableSignificanceManager"), bEnabled, GGameUserSettingsIni);

		// TODO: Temp 后续换成更合理的配置读取方式
		GConfig->GetBool(TEXT("[/Script/NeonGame.NeonGameSettings]"), TEXT("bEnableSignificanceManager"), bEnabled, GGameIni);
	}
}

void UNeonSignificanceManager::Update(TArrayView<const FTransform> InViewpoints)
{
	{
		//更新TickEventTrigger
		TRACE_CPUPROFILER_EVENT_SCOPE(UpdateTickEventTrigger);

		for (auto TickProvider : TickProviders)
		{
			TickProvider->Tick();
		}
	}
	Super::Update(InViewpoints);
}

void UNeonSignificanceManager::RegisterObject(UObject* Object, FName Tag,
	FManagedObjectSignificanceFunction SignificanceFunction, EPostSignificanceType InPostSignificanceType,
	FManagedObjectPostSignificanceFunction InPostSignificanceFunction)
{
	Super::RegisterObject(Object, Tag, SignificanceFunction, InPostSignificanceType, InPostSignificanceFunction);
}

void UNeonSignificanceManager::UnregisterObject(UObject* Object)
{
	Super::UnregisterObject(Object);
}

void UNeonSignificanceManager::DumpSignificanceManagedObjects()
{
}

float UNeonSignificanceManager::SpawnActorSignificanceFunction(const FTransform& InSpawnActorTrans)
{
	TWeakObjectPtr<ACharacter> CharacterRef = nullptr;
	// TODO: 替换为支持DS上多个玩家的情况
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		uint32 PlayerNum = UGameplayStatics::GetNumPlayerControllers(GetWorld());
		for (uint32 i = 0; i < PlayerNum; i++)
		{
			if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), i))
			{
				if (ACharacter* CandidateCharacter = PlayerController->GetCharacter())
				{
					if (!CharacterRef.IsValid() || 
						FVector::DistSquared(InSpawnActorTrans.GetLocation(), CandidateCharacter->GetActorLocation()) <
						FVector::DistSquared(InSpawnActorTrans.GetLocation(), CharacterRef.Get()->GetActorLocation()))
					{
						CharacterRef = CandidateCharacter;
					}
				}
			}
		}
	}
	else
	{
		CharacterRef = TWeakObjectPtr<ACharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	}
	
	if (CharacterRef.IsValid())
	{
		float DistToViewOrigin = FVector::DistSquared(InSpawnActorTrans.GetLocation(), CharacterRef.Get()->GetActorLocation());
		if (DistToViewOrigin > SpawnDistanceParameters.Last().Distance)
		{
			return SignificanceEnumToFloats[(uint8)SpawnDistanceParameters.Last().SignificanceLevel];
		}

		for (int i = 0; i < SpawnDistanceParameters.Num() - 1; i++)
		{
			if (DistToViewOrigin <= SpawnDistanceParameters[i].Distance)
			{
				return SignificanceEnumToFloats[(uint8)SpawnDistanceParameters[i].SignificanceLevel];
			}
		}
	}
	return SignificanceEnumToFloats[(uint8)ENeonSignificanceLevel::Highest];
}

FVector UNeonSignificanceManager::GetObjectLocation(UObject* obj)
{
	return FVector::ZeroVector;
}

void UNeonSignificanceManager::SetObjectTickRate(UObject* obj, float newTickRate)
{
}

void UNeonSignificanceManager::SetObjectTicks(UObject* obj, bool newTicks)
{
}

void UNeonSignificanceManager::SetObjectLOD(FManagedObjectInfo* objInfo, int32 newLod)
{
}
