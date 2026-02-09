// /Tools/GenerateLevelInstanceDataTool.as
namespace GenerateLevelInstanceDataTool
{
    namespace Impl
    {
        // 内部函数
        void RunInternal(UWorld InWorld)
        {
            // 1. 拿到目标 DataTable（硬编码路径）
            const FString DTPath = "/NeonBaseGame/PCG/Voxel/DA/DT_LevelInstanceInfoTable";
            UDataTable DT = Cast<UDataTable>(LoadObject(nullptr, DTPath));
            if (!IsValid(DT))
            {
                Print("DT_LevelInstanceData 未找到，路径：" + DTPath);
                return;
            }

            // 2. 先清空旧数据
            DT.EmptyTable();

            // 4. 从项目设置或全局表拿到 POI 列表（示例：直接扫 DataTable<FPOIInfo>）
            TArray<FPOIInfo> POIInfoList = TArray<FPOIInfo>();
            FString Path = "/NeonBaseGame/PCG/ToolsHoudini/DT_AllPOIInfo";
            UObject TempTableObject = LoadObject(nullptr, Path);
            if(TempTableObject != nullptr)
            {
                UDataTable DataTable = Cast<UDataTable>(TempTableObject);
                DataTable.GetAllRows(POIInfoList);
            }

#if EDITOR
            int32 Count = 0;
            DT.MarkPackageDirty();
            for(const FPOIInfo & Info : POIInfoList)
			{
                UWorld LIWorld = Info.POISoftPtr.EditorOnlyLoadSynchronous();
                if(IsValid(LIWorld))
                {
                    TArray<AActor> FoundActors;
                    Voxel::GetAllActorsOfClass(LIWorld,ALandscape, FoundActors);

                    //for(int32 i = 0;i<FoundActors.Num();i++)
                    //{
                    //    
                    //}

                    if(FoundActors.Num()<=0)
                    {
                        Print("[GenerateLevelInstanceDataTool] error: " + Info.POIName );
                        continue;
                    }
                    ALandscape Landscape = Cast<ALandscape>(FoundActors[0]);

                    if(!IsValid(Landscape))
                        continue;

                    FLevelInstanceInfoTable LILandscapeData;
               
                    Voxel::GetLandscapeInfoFromWorld(LIWorld,LILandscapeData);
                    
                    const FString sRowName = "POI_"+ Info.ID; 
                    FName RowName = FName(sRowName);
                    DT.AddRow(RowName, LILandscapeData);
                    Count++;
                }

			}

            DT.Modify();
            Print("LevelInstanceLandscapeData 已更新，共" + Count + "条记录");
#endif
        }
    }

    // 对外暴露的统一入口，与 SpawnFogTool 保持一致
    void Run(UWorld InWorld)
    {
        Impl::RunInternal(InWorld);
    }
} // namespace GenerateLevelInstanceDataTool