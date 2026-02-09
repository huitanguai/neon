// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Navigation/NeonNavMarkerActor.h"


// Sets default values
ANeonNavMarkerActor::ANeonNavMarkerActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void ANeonNavMarkerActor::BeginPlay()
{
	Super::BeginPlay();
	
}

#if WITH_EDITOR
void ANeonNavMarkerActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

//	if (PropertyChangedEvent.Property)
//	{
// 		const FName PropertyName = PropertyChangedEvent.Property->GetFName();
// 		if (PropertyName == GET_MEMBER_NAME_CHECKED(ANavMarkerActor, NavAreaClass) ||
// 			PropertyName == GET_MEMBER_NAME_CHECKED(ANavMarkerActor, InfluenceRadius) ||
// 			PropertyName == GET_MEMBER_NAME_CHECKED(ANavMarkerActor, bEnabled))
// 		{
// 			UpdateNavigation();
// 		}
//	}
}
#endif

// Called every frame
void ANeonNavMarkerActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

