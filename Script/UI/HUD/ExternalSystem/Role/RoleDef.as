enum ESkillCategory
{
    Replacable,
    Core,
    Passive,
    None,
}

struct FRoleData
{
    int32 RoleID;
    bool bIsUnlocked = false;
    bool bIsEquipped = false;
    int32 SortId = 0;
}