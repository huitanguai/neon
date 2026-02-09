#pragma once

#include "CoreMinimal.h"
#include "NavigationSystem.h"
#include "NavigationDetection.generated.h"


UCLASS()
class NEONEDITOR_API UNavigationDetection : public UObject
{
    GENERATED_BODY()

public:
    static void BuildPath();
    static void ClearPath();
    static void EnableNavigationAutoUpdate();
    static void DisableNavigationAutoUpdate();
    static void ShowLastBuildTime();
    static FDateTime GetCurrentLocalTime() { return CurrentLocalTime; };
private:
    static FDateTime CurrentLocalTime;
};