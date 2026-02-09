// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class NeonClientTarget : TargetRules
{
	public NeonClientTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Client;

		ExtraModuleNames.AddRange(new string[] { "NeonGame" });

        // enable push model
        bWithPushModel = true;

        NeonGameTarget.ApplySharedNeonTargetSettings(this);

        // Lijiale modify begin: special config in shipping
        if (Configuration == UnrealTargetConfiguration.Shipping)
        {
            bUseConsoleInShipping = true;
            bUseLoggingInShipping = true;
            GlobalDefinitions.Add("UE_WITH_CHEAT_MANAGER=1");
            GlobalDefinitions.Add("UE_ALLOW_MAP_OVERRIDE_IN_SHIPPING=1");
            GlobalDefinitions.Add("UE_ALLOW_EXECCMD_IN_SHIPPING=1"); 
            ProjectDefinitions.Add("USING_CHEAT_MANAGER=1");
        }
        // Lijiale modify end
        
        // hexingyuan
        bAllowProfileGPUInTest = true;
    }
}
