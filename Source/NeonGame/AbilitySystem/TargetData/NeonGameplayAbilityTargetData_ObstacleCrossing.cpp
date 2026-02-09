#include "NeonGameplayAbilityTargetData_ObstacleCrossing.h"


bool FNeonGameplayAbilityTargetData_ObstacleCrossing::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << ActorLocation;
	Ar << ActorRotator;
	Ar << ObstacleCrossingType;
	Ar << NeonCharacterState;
	Ar << FootType;
	Ar << ArmSupportTarget;
	Ar << ObstacleTargetUp;
	Ar << ObstacleTargetDown;
	Ar << ObstacleTargetGround;
	Ar << ObstacleRotation;
	Ar << ObstacleHeight;
	Ar << ObstacleDepth;
	Ar << AllowGroundTarget;
	Ar << Dist2DToObstacle;
	
	bOutSuccess = true;
	return true;
}
