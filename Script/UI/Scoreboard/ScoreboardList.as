class UScoreboardList_as : UCommonActivatableWidget
{
    
    UPROPERTY(BindWidget) 
    UDynamicEntryBox RowList;

    TArray<FWholeGameCountData>  WholeGameCountDatas;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }
        InitWholeGameCountDatas();
        RowList.Reset();
        for(int32 i = 0; i < WholeGameCountDatas.Num(); ++i)
        {
            UScoreboardListIItem_as Item= Cast<UScoreboardListIItem_as>(RowList.CreateEntry());
            Item.ShowWholeCountDataUI(WholeGameCountDatas[i]);
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    void InitWholeGameCountDatas()
    {
        SortPlayerList();
        PollPlayerStates();
    }

    void SortPlayerList()
    {
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }
        WholeGameCountDatas= GS.GetPlayerCountDatas();

        int32 size = WholeGameCountDatas.Num();
        for(int32 i = 0; i < size - 1; ++i)
        {
            int32 MaxIndex = i;
            for(int32 j = i + 1; j < size; ++j)
            {   
                if(WholeGameCountDatas[MaxIndex].WholeGameDamage < WholeGameCountDatas[j].WholeGameDamage)
                {
                    MaxIndex = j;
                }
                if(Math::IsNearlyEqual(WholeGameCountDatas[MaxIndex].WholeGameDamage, WholeGameCountDatas[j].WholeGameDamage, 0.00001) && WholeGameCountDatas[MaxIndex].PlayerUID > WholeGameCountDatas[j].PlayerUID)
                {
                    MaxIndex = j;
                }
            }
            if(MaxIndex != i)
            {
                WholeGameCountDatas.Swap(MaxIndex, i);
            }
        }
    }

    void PollPlayerStates()
    {
        int32 size = WholeGameCountDatas.Num();
        int32 LowDeathCount = MAX_int32;
        float MaxDamage = -1;
        int32 MaxKills = -1;
        float MaxHealing = -1;
        int32 LowDeathCountIndex = -1;
        int32 MaxDamageIndex  = -1;
        int32 MaxKillsIndex  = -1;
        int32 MaxHealingIndex  = -1;
        for(int32 i = 0; i < size; ++i)
        {
            if(WholeGameCountDatas[i].WholeGameDamage > MaxDamage)
            {
                MaxDamage = WholeGameCountDatas[i].WholeGameDamage;
                MaxDamageIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameKills > MaxKills)
            {
                MaxKills = WholeGameCountDatas[i].WholeGameKills;
                MaxKillsIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameHealing > MaxHealing)
            {
                MaxHealing = WholeGameCountDatas[i].WholeGameHealing;
                MaxHealingIndex = i;
            }
            if(WholeGameCountDatas[i].DeathCount < LowDeathCount)
            {
                LowDeathCount = WholeGameCountDatas[i].DeathCount;
                LowDeathCountIndex = i;
            }
        }
        
        for(int32 i = 0; i < size; ++i)
        {
            WholeGameCountDatas[i].IsMVP = i == MaxDamageIndex;
            WholeGameCountDatas[i].bHighestWholeGameDamage = (MaxDamage > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameDamage, MaxDamage);
            WholeGameCountDatas[i].bHighestWholeGameKills =  (MaxKills > 0) && WholeGameCountDatas[i].WholeGameKills == MaxKills;
            WholeGameCountDatas[i].bHighestWholeGameHealing = (MaxHealing > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameHealing, MaxHealing);
            WholeGameCountDatas[i].bLowestDeathCount = WholeGameCountDatas[i].DeathCount == LowDeathCountIndex;
        }
    }

    bool PassesFilter(ALyraPlayerState PlayerState)
    {
        ULyraTeamSubsystem TeamSystem=  ULyraTeamSubsystem::Get();
        if(!IsValid(TeamSystem))
        {
            return true;
        }
        bool bIsPartOfTeam = false;
        int32 TTeamId = -1;
        TeamSystem.FindTeamFromActor(PlayerState, bIsPartOfTeam, TTeamId);
        bool bSIsPartOfTeam = false;
        int32 STeamId = -1;
        TeamSystem.FindTeamFromActor(GetOwningPlayer().PlayerState, bSIsPartOfTeam, STeamId);
        return (bIsPartOfTeam && bSIsPartOfTeam) && (STeamId == TTeamId);
    }
}