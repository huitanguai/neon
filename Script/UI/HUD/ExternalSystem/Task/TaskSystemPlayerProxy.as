class ATaskSystemPlayerProxy : AActor
{
    default bOnlyRelevantToOwner = true;

    ATaskSystemPlayerProxy()
    {
        SetReplicates(true);
        bAlwaysRelevant = false;
    }
   
    UFUNCTION(Client)
    private void Client_UpdateTaskProcess(const int64 PlayerUID, const int32 SubTaskId, int32 NewProgress)
    {
        Log(f"ATaskSystemPlayerProxy:Client_UpdateTaskProcess   PlayerUID:{PlayerUID} SubTaskId:{SubTaskId} NewProgress:{NewProgress}");
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(GetOwner());
        if(IsValid(LyraPC))
        {
            ALyraPlayerState LyraPS = LyraPC.GetLyraPlayerState();
            if(IsValid(LyraPS) && LyraPS.GetPlayerUID() == PlayerUID)
            {
                UTaskSystemMgr::Get().DS_UpdateSubTaskProcess(SubTaskId, NewProgress);
            }
        }
    }

    void Server_CallClientTaskProcess(const int64 PlayerUID, const int32 SubTaskId, int32 NewProgress)
    {
        if(UTaskSystemMgr::Get().IsDedicatedServer())
        {
            Client_UpdateTaskProcess(PlayerUID, SubTaskId, NewProgress);
        }
    }
}