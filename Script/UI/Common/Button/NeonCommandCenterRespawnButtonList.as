class UNeonCommandCenterRespawnButtonList : UNeonButtonList
{
    // External controller should call AddEntry(CommandCenter) / RemoveEntry(CommandCenter).
    bool AddEntry(ANeonCommandCenterAS CommandCenter)
    {
        if (!IsValid(CommandCenter))
        {
            return false;
        }

        FName ButtonId = GetCommandCenterId(CommandCenter);
        if (HasEntry(ButtonId))
        {
            return false;
        }

        FNeonButtonListEntry Entry;
        Entry.ButtonId = ButtonId;
        Entry.ButtonText = FText::FromString(ButtonId.ToString());
        Entry.PayloadActor = CommandCenter;
        // Entry.ButtonClass = DefaultButtonClass;
        ButtonEntries.Add(Entry);
        return true;
    }

    bool RemoveEntry(ANeonCommandCenterAS CommandCenter)
    {
        if (!IsValid(CommandCenter))
        {
            return false;
        }
        FName ButtonId = GetCommandCenterId(CommandCenter);
        for (int32 i = 0; i < ButtonEntries.Num(); ++i)
        {
            if (ButtonEntries[i].ButtonId == ButtonId)                                                                                                                                                     
            {                                                                                                                                                                                              
                ButtonEntries.RemoveAtSwap(i);                                                                                                                                  
                return true;                                                                                                                                                                                     
            }                                                                                                                                                                                              
        }                                                                                                                                                                                                  
        return false; 
    }

    bool HasEntry(FName ButtonId) const
    {
        for (auto& Entry : ButtonEntries)
        {
            if (Entry.ButtonId == ButtonId)
            {
                return true;
            }
        }
        return false;
    }

    bool HasEntry(ANeonCommandCenterAS CommandCenter) const
    {
        return IsValid(CommandCenter) && HasEntry(GetCommandCenterId(CommandCenter));
    }

    // External controller owns lifecycle; keep helper for id
    FName GetCommandCenterId(ANeonCommandCenterAS CC) const
    {
        return CC.GetName();
    }
}
