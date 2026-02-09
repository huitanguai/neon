class USaveDataMgr : UScriptWorldSubsystem
{
    FString FileName = "NeonConfig.txt";
    FNeonSaveData SaveData;
    bool bHasRead = false;


    void ReadSaveData()
    {
        if(!bHasRead)
        {
            FString DataStr;
            bool bRead = FFileHelper::LoadFileToString(DataStr,GetSavePath());
            if(bRead)
            {
                if(!DataStr.IsEmpty())
                {
                    bool bChange =  FJsonObjectConverter::JsonObjectStringToUStruct(DataStr,SaveData);
                }
            }
            bHasRead = true;
        }

    }

    void SaveDataToDir()
    {
        FString SaveStr;
        FJsonObjectConverter::UStructToJsonObjectString(SaveData,SaveStr);
        FFileHelper::SaveStringToFile(SaveStr,GetSavePath());
    }

    FString GetSavePath()
    {
        FString Path = FString::Format("{0}/{1}_{2}",FPaths::ProjectSavedDir(),TaskUtil::GetMyPlayerUID(),FileName);
        return Path;
    }

    // NeonSaveData fuc Start ========================================

    void SetFirstVideoHasShow(bool bValue)
    {
        ReadSaveData();
        SaveData.bFirstVideoHasShow = bValue;
        SaveDataToDir();
    }

    bool GetFirstVideoHasShow()
    {
        ReadSaveData();
        return SaveData.bFirstVideoHasShow;
    }
    // NeonSaveData fuc end ========================================

}


struct FNeonSaveData
{
    // CG只会首次播放, 第二次进入游戏不播CG
    bool bFirstVideoHasShow = false;
    
}