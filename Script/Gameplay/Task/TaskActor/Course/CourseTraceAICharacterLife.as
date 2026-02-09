// 当特定类型的怪物出生及其被火箭筒杀死时，切换自身状态
UCLASS()
class ACourseTraceAICharacterLife_AS : ATraceAICharacterLifeBase_AS
{
    // 需要关注的怪物类型，教学关卡中为Monster_MB_MB002
    UPROPERTY(Category = "任务|怪物", DisplayName = "Gameplay Tags")
    TArray<FGameplayTag> MonsterTags;

    // 记录场上所有Monster_MB_MB002
    UPROPERTY(Replicated)
    TArray<ANeonAICharacter> TracedMonsters;

    // 预计会出现几只Monster_MB_MB002，教学关卡中为1个
    UPROPERTY(Category = "任务|怪物", DisplayName = "怪物的预计出现数量")
    int32 MaxMonsterCount = 1;                  

    UPROPERTY(Category = "任务|怪物", DisplayName = "开始状态")
	ETaskItemState StartTaskState = ETaskItemState::State2;

	UPROPERTY(Category = "任务|怪物", DisplayName = "错误击杀状态")
	ETaskItemState WrongTaskState = ETaskItemState::State3;

	UPROPERTY(Category = "任务|怪物", DisplayName = "正确击杀状态")
	ETaskItemState RightTaskState = ETaskItemState::State4;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
    }

    // 怪物被正常杀死时，判断伤害来源是不是火箭筒
    UFUNCTION()
    void PostMonsterDead(FLyraLocationActorBaseParam InMsg)
    {
        // 若状态不是开始状态，说明怪物未生成或任务已失败
        if(GetTaskItemState() != StartTaskState)
        {
            Log(f"PostDead: Please restart the task.");
            return;
        }

        // DamageCausersAddtional是const，不能直接Cast
        UObject Weapon = InMsg.DamageContext.DamageCausersAddtional;
        UNeonRocketWeaponInstance RocketInstance = Cast<UNeonRocketWeaponInstance>(Weapon);
        // 当目标怪物被错误杀死，任务失败
        if(!IsValid(RocketInstance))
        { 
            Log(f"PostDead: Wrong Weapon! State3");
            SetTaskItemState(WrongTaskState);
        }
    }

    UFUNCTION()
    void TaskEnd()
    {
        // 当所有目标怪物都被正确杀死，任务完成
        if(GetTaskItemState() == StartTaskState)
        {
            Log(f"PostDead: Nice Shoot! State4");
            SetTaskItemState(RightTaskState);
        }
    }

    // 如果新出生的怪物符合关注类型，记录怪物
    void OnAICharacterBornImpl(ANeonCharacterBase Character) override
    {
        Log(f"ACourseTraceAICharacterLife_AS::OnAICharacterBornImpl");
        if(!IsValid(Character)){return;}
        ANeonAICharacter AI = Cast<ANeonAICharacter>(Character);
        for(auto Tag : MonsterTags)
        {
            // 如果已经记录够预期数量的怪物，说明怪物生成出现错误，不再记录
            if (!(TracedMonsters.Num() < MaxMonsterCount)) 
            { 
                Log(f"BornImpl: Something went wrong! The count of target monsters has reached the maximum.");
                break;
            }
            if (AI.GetAITag() == Tag)
            {
                TracedMonsters.Add(AI);
                Log(f"BornImpl: Monster added, traced monster count = {TracedMonsters.Num()}");
            }
        }
    }

    // 当被关注怪物正常死亡时，从记录中移出
    void OnAICharacterDeadImpl(FLyraLocationActorBaseParam InMsg) override
    {
        Log(f"ACourseTraceAICharacterLife_AS::OnAICharacterDeadImpl");
        if (TracedMonsters.Num() < 1) 
        { 
            Log(f"DeadImpl: All the monsters are already dead.");
            return;
        }
        if (!IsValid(InMsg.ActorTarget))
        {
            Log(f"DeadImpl: Monster invalid.");
            return;
        }
        ANeonAICharacter InMonster = Cast<ANeonAICharacter>(InMsg.ActorTarget);

        ANeonAICharacter HasCharacter = nullptr;
        for(auto TracedMonster : TracedMonsters)
        {
            if(TracedMonster == InMonster)
            {
                // 不能在for循环里遍历TracedMonsters的同时修改TracedMonsters的内容
                HasCharacter = TracedMonster;
                break;
            }
        }
        if(IsValid(HasCharacter))
        {
            Log(f"UnregisterImpl: Monster Dead!");
            TracedMonsters.Remove(HasCharacter);
            PostMonsterDead(InMsg);
        }
        // 目标怪物被全部击杀，任务结束
        if (TracedMonsters.Num() < 1)
        {
            TaskEnd();
        }
    }
    
    void OnAICharacterUnregisterImpl(ANeonCharacterBase Character) override
    {
        Log(f"ACourseTraceAICharacterLife_AS::OnAICharacterUnregisterImpl");
        if (TracedMonsters.Num() < 1) 
        { 
            Log(f"UnregisterImpl: The count of monsters is wrong.");
            return;
        }
        if (!IsValid(Character))
        {
            Log(f"UnregisterImpl: Monster invalid.");
            return;
        }
        ANeonAICharacter HasCharacter = nullptr;
        for(auto TracedMonster : TracedMonsters)
        {
            if(TracedMonster == Character)
            {
                // 不能在for循环里遍历TracedMonsters的同时修改TracedMonsters的内容
                HasCharacter = TracedMonster;
                break;
            }
        }
        if(IsValid(HasCharacter))
        {
            Log(f"UnregisterImpl: Monster unregister!");
            TracedMonsters.Remove(HasCharacter);
        }
        Log(f"UnregisterImpl: Monster miss!");
        SetTaskItemState(WrongTaskState);
    }
}