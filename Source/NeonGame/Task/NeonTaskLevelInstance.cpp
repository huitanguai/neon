#include "NeonTaskLevelInstance.h"
#if WITH_EDITOR
#include "LevelInstance/LevelInstanceSubsystem.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#endif
#include "StateTree/Schema/NeonTaskContextActor.h"

ANeonTaskLevelInstance::ANeonTaskLevelInstance()
{
	PrimaryActorTick.bCanEverTick = true;

#if WITH_EDITORONLY_DATA
	SetDesiredRuntimeBehavior(ELevelInstanceRuntimeBehavior::LevelStreaming);
#endif
}

void ANeonTaskLevelInstance::RegisterTaskContextActor(ANeonTaskContextActor* InActor)
{
	TaskContextActor = InActor;
}

FGuid ANeonTaskLevelInstance::GetTaskContextActorUniqueId() const
{
	if (!GetValid(TaskContextActor))
	{
		return FGuid();
	}

	return TaskContextActor->GetTaskContextActorUniqueId();
}

#if WITH_EDITOR
TArray<AActor*> ANeonTaskLevelInstance::GetActorsByLocationId(int32 TargetId) const
{
	TArray<AActor*> Result;
	ULevel* InnerLevel = GetLoadedLevel();
	if (!InnerLevel) return Result;

	for (AActor* Actor : InnerLevel->Actors)
	{
		if (IsValid(Actor))
		{
			if (Actor->GetClass()->ImplementsInterface(ULocationActorIdInterface::StaticClass()))
			{
				if (const auto LocationActor = Cast<ILocationActorIdInterface>(Actor))
				{
					if (LocationActor->GetActorLocationId() == TargetId)
					{
						Result.Add(Actor);
					}
				}
			}
		}
	}
	return Result;
}

bool ANeonTaskLevelInstance::IsEditingMode() const
{
	if (GIsEditor)
	{
		if (ULevelInstanceSubsystem* LIS = GEditor->GetEditorWorldContext().World()->GetSubsystem<ULevelInstanceSubsystem>())
		{
			return LIS->IsEditingLevelInstance(this);
		}
	}
	return false;
}

void ANeonTaskLevelInstance::FocusOnActor(AActor* TargetActor)
{
	if (!TargetActor) return;

	// 获取 Level Editor viewport
	if (GEditor)
	{
		for (FEditorViewportClient* ViewClient : GEditor->GetAllViewportClients ())
		{
			if (ViewClient && ViewClient->IsPerspective ())
			{
				ViewClient->SetViewLocation(TargetActor->GetActorLocation());
				break;
			}
		}
	}
}
#endif
