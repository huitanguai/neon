// 本文件由脚本自动生成
// 仅生成一次，如需重新生成请删除
// 源文件: login.proto

class US2CModifyPlayerNameMsgAngelScriptHandler : UNeonBasePacketHandler
{
    UFUNCTION(BlueprintOverride)
    void OnASHandle(UBaseProtobufMsgObject message)
    {
        auto InMsgObj = GetPacket(message);

        int32 ErrorCode = InMsgObj.GetErrorCode();

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        if(ClientSysMgr != nullptr)
        {
            auto NewNickName = InMsgObj.GetNickName();
            if(ErrorCode == 0)
            {
                Log(f"US2CModifyPlayerNameMsgAngelScriptHandler, 执行改名, '{ClientSysMgr.LoginSys.PlayerName}' -> '{NewNickName}'");
                ClientSysMgr.LoginSys.SetPlayerNameInClient(NewNickName);  
            }
            else
            {
                Error(f"US2CModifyPlayerNameMsgAngelScriptHandler, 改名失败, Mesg:{InMsgObj.ToString()}");
            }

            FS2CModifyPlayerNameMsgData Data;
		    Data.ErrorCode = InMsgObj.GetErrorCode(); 
		    Data.NickName = InMsgObj.GetNickName();
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Login_ModifyPlayerName, Data);
        }
        else
        {
            // todo: 在ds中出现改名时，ds上应该执行对应的改名逻辑
			check(false);
        }
    }

    US2CModifyPlayerNameMsgObject GetPacket(UBaseProtobufMsgObject message)
    {
        return Cast<US2CModifyPlayerNameMsgObject>(message);
    }

}
