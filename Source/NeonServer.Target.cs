// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

[SupportedPlatforms(UnrealPlatformClass.Server)]
public class NeonServerTarget : TargetRules
{
	public NeonServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;

		ExtraModuleNames.AddRange(new string[] { "NeonGame" });

		NeonGameTarget.ApplySharedNeonTargetSettings(this);

        // enable push model
        bWithPushModel = true;

        bUseChecksInShipping = true;

        // Lijiale modify begin: special config in shipping
        if (Configuration == UnrealTargetConfiguration.Shipping)
        {
            bUseConsoleInShipping = true;
            bUseLoggingInShipping = true;
            GlobalDefinitions.Add("UE_WITH_CHEAT_MANAGER=1");
            ProjectDefinitions.Add("USING_CHEAT_MANAGER=1");
            
            // xucongwei modify begin
            bUseGameplayDebugger = true;
            // xucongwei modify end
        }
        // Lijiale modify end
    }
}
