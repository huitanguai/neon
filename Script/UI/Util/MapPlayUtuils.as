namespace MapPlayUtils
{
    //通过地图Id + DiffId取得MapPlayCfgID, MapPlayCfgID参见表:DT_GameModeDifficulty
    int32 GetMapPlayCfgID(int32 MapId, int32 DifficultID)
	{
		return MapId * 10 + DifficultID;
	}

    // 从MapPlayCfgID计算得到MapID. MapID参见表: DT_GameModeMap
    int32 GetMapIDFromPlayCfgID(int32 MapPlayCfgID)
    {
        return Math::IntegerDivisionTrunc(MapPlayCfgID, 10);
    }
}