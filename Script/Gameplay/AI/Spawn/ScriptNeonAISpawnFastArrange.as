
UENUM(Meta=(Displayname="生成类型"))
enum EArrangeSpawnType
{
    DefaultSpawn        UMETA(Displayname="默认"),
    Autofill            UMETA(Displayname="自动填满"),
}


UCLASS(Abstract, DefaultToInstanced, EditInlineNew, Meta=(Displayname="怪物数据"))
class UArrangeMonster : UPrimaryDataAsset
{
    UPROPERTY(EditAnywhere, Displayname="怪物标签", Category = "SpawnFast", Meta = (Categories = "AI.Type"))
    FGameplayTag SpawnTag;

    UPROPERTY(EditAnywhere, Displayname="行为覆盖", Category = "SpawnFast")
    FGameplayTag OverrideBehavior;

    UPROPERTY(EditAnywhere, Displayname="节能规则", Category = "SpawnFast")
    ENeonAISpawnPerformanceModifyFlag ModifyFlag = ENeonAISpawnPerformanceModifyFlag::Enable;

    UPROPERTY(EditAnywhere, Displayname="生成数量", Category = "SpawnFast", Meta=(UIMin=1))
    int SpawnCount = 1;

    int SpawnCountNow;
}

UCLASS(Meta=(Displayname="快速刷怪器"))
class AScriptNeonAISpawnFastArrange : ANeonAIPatrolShape
{
    UPROPERTY(EditAnywhere, Displayname="默认激活", Category = "SpawnFast")
    bool bIsActive = true;

    UPROPERTY(EditAnywhere, Displayname="开启无敌", Category = "SpawnFast")
    bool bInvincible;

    UPROPERTY(EditAnywhere, Displayname="生成类型", Category = "SpawnFast")
    EArrangeSpawnType SpawnType;
    
    UPROPERTY(EditAnywhere, Displayname="刷新次数", Category = "SpawnFast")
    int RefreshLoopCount = 10;
    
    UPROPERTY(EditAnywhere, Displayname="刷新频率", Category = "SpawnFast")
    float RefreshTime = 10;

    UPROPERTY(EditAnywhere, Instanced, EditInline, Displayname="怪物数据", Category = "SpawnFast", Meta = (NotNull))
    TArray<UArrangeMonster> ArrangeMonsters;
    
    float RefreshTimeNow;

    TMap<ACharacter, UArrangeMonster> AllArrangeMonsters;

    AScriptNeonAISpawnFastArrange()
    {
        
    }

    UFUNCTION(BlueprintOverride, Category = "SpawnFast")
    void BeginPlay()
    {
    }
    
    UFUNCTION(BlueprintOverride, Category = "SpawnFast")
    void EndPlay(EEndPlayReason EndPlayReason)
    {
    }

    
    UFUNCTION(BlueprintOverride, Category = "SpawnFast")
    void Tick(float DeltaSeconds)
    {
        if(!bIsActive)
        {
            return;
        }
        UWorld LocalWorld = GetWorld();
        if (LocalWorld == nullptr)
        {
            return;
        }
        UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if(AISpawnSubsystem == nullptr)
        {
            return;
        }
        if(RefreshLoopCount <= 0)
        {
            return;
        }
        //UNeonAISpawnFunctionLibrary.
        if(UpdateTickTimeBefore(DeltaSeconds, RefreshTimeNow))
        {
            if(SpawnType == EArrangeSpawnType::DefaultSpawn)
            {
                RefreshTimeNow = RefreshTime;
                RefreshLoopCount--;
            }
            else if(SpawnType == EArrangeSpawnType::Autofill)
            {
                RefreshTimeNow = RefreshTime;
                RefreshLoopCount--;
            }
            else
            {
                RefreshTimeNow = RefreshTime;
            }

            for(UArrangeMonster LocalMonster : ArrangeMonsters)
            {
                if(LocalMonster == nullptr)
                {
                    continue;
                }
                for(int Index = 0; Index < LocalMonster.SpawnCount - LocalMonster.SpawnCountNow; Index++)
                {
                    FTransform LocalTransform;
                    LocalTransform.SetLocation(this.FindRandomPoint());
                    FNeonAISpawnResult Result = AISpawnSubsystem.SpawnAI(LocalMonster.SpawnTag, LocalTransform, LocalMonster.OverrideBehavior, LocalMonster.ModifyFlag);
                    if(Result.SpawnSuccess)
                    {
                        ANeonAICharacter LocalChar = Cast<ANeonAICharacter>(Result.Pawn);
                        if(LocalChar != nullptr)
                        {
                            LocalMonster.SpawnCountNow++;

                            if(SpawnType == EArrangeSpawnType::Autofill)
                            {
                                LocalChar.OnCharacterDeath.AddUFunction(this, n"OnSpawnedAIDeadUpdate");
                                AllArrangeMonsters.Add(LocalChar, LocalMonster);
                            }
                        }
                    }
                }
            }
        }
    }

    UFUNCTION()
    void OnSpawnedAIDeadUpdate(ACharacter Character)
    {
        UArrangeMonster LocalMonster;
        if(AllArrangeMonsters.RemoveAndCopyValue(Character, LocalMonster))
        {
            LocalMonster.SpawnCountNow--;
        }
    }

    bool UpdateTickTimeBefore(float DeltaSeconds, float& TickTimeNow)
    {
        if(TickTimeNow >= 0)
        {
            TickTimeNow -= DeltaSeconds;
            if(TickTimeNow < 0)
            {
                return true;
            }
        }
        return false;
    }

    // bool GetbIsActive()
    // {
    //     return bIsActive;
    // }
}