// Copyright Epic Games, Inc. All Rights Reserved.

using System;
using System.Collections.Generic;
using System.IO;
using UnrealBuildTool;

public class NeonGame : ModuleRules
{
	public NeonGame(ReadOnlyTargetRules Target) : base(Target)
	{
        // Lijiale change begin: Strict compile checking
        IWYUSupport = IWYUSupport.Full;
        bUseUnity = false;
        PCHUsage = PCHUsageMode.NoPCHs;
		// Lijiale change end: Strict compile checking

		// zhouyang, gsdk
		// raodi, Hades
		if (Target.Platform == UnrealTargetPlatform.Win64 && Target.Type != TargetType.Server)
		{
			PublicDependencyModuleNames.AddRange(new string[]
			{
				"gsdkcn",
				"Hades",
			});
		}
		// gsdk
		
		//wmz pb include
		string enginePath = EngineDirectory; 
		// 库在 "Engine/Source/ThirdParty/Protobuf/30.0/"
		string protobufIncludePath = Path.Combine(enginePath, "Source", "ThirdParty", "Protobuf", "30.0", "include");
		System.Console.WriteLine("Protobuf include path: " + protobufIncludePath);
		PublicIncludePaths.Add(protobufIncludePath);
		//pb

		OptimizeCode = CodeOptimization.InShippingBuildsOnly;
		PublicIncludePaths.AddRange(
			new string[] {
				"NeonGame",
				"NeonGame/ShooterCore/Public"
			}
		);

		PrivateIncludePaths.AddRange(
			new string[] {
				"NeonGame/ShooterCore/Private",
			}
		);

		PublicDependencyModuleNames.AddRange(
			new string[] {
				"Core",
				"CoreOnline",
				"CoreUObject",
				"ApplicationCore",
				"Engine",
				"PhysicsCore",
				"GameplayTags",
				"GameplayTasks",
				"GameplayAbilities",
				"AIModule",
				"ModularGameplay",
				"ModularGameplayActors",
				"DataRegistry",
				"ReplicationGraph",
				"GameFeatures",
				"SignificanceManager",
				"Hotfix",
				"CommonLoadingScreen",
				"Niagara",
				"AsyncMixin",
				"ControlFlows",
				"PropertyPath",
                "NeonFramework",
                "AkAudio",
                "AnimGraphRuntime",
                "NavigationSystem",
                "Navmesh",
                "WorldConditions",
                "HairStrandsCore",
                "GeometryCollectionEngine",
                "Sockets",
                "Networking",
				"Chooser",
				"CommonUI",
				"ChaosCaching",
				"UMGExt",
				"HTTP",
				"MovieScene",
				"MovieSceneTracks",
				"TimeManagement",
                "OnlineSubsystem",
                "OnlineSubsystemUtils",
                "LibeventRuntime",
				"NeonNetSDK",
                "PakFile",
                "AssetRegistry",
                "ImGui",
				"RenderCore",
				"Landscape",
				"Foliage",
				"ProceduralMeshComponent",
				"RHI",
				"Skelot",
				"ExtendDataTableRowHandleStruct",
                "PCG"
            }
		);

		PrivateDependencyModuleNames.AddRange(
			new string[] {
				"InputCore",
				"Slate",
				"SlateCore",
				"RenderCore",
				"DeveloperSettings",
				"EnhancedInput",
				"NetCore",
				"RHI",
				"Projects",
				"Gauntlet",
				"UMG",
				"CommonInput",
				"GameSettings",
				"CommonGame",
				"CommonUser",
				"GameSubtitles",
				"GameplayMessageRuntime",
				"AudioMixer",
				"NetworkReplayStreaming",
				"UIExtension",
				"ClientPilot",
				"AudioModulation",
				"EngineSettings",
				"DTLSHandlerComponent",
				"Json",
				"JsonUtilities",
                "NeonFramework",
                "AkAudio",
                "AnimGraphRuntime",
                "NavigationSystem",
                "Navmesh",
				"GameplayCameras",
                "MotionWarping",
                "CinematicCamera", 
                "GameplayBehaviorsModule",
                "GameplayDebugger",
                "FlexPatrol",
                "PhysicsControl", 
                "AngelscriptGAS",
				"Protobuf",
				"Sockets",
				"SignalProcessing",
                "ExtendRewindDebuggerCore",
                "GameplayStateTreeModule",
				"AngelscriptCode",
				"StateTreeModule",
                "MassEntity",
                "MassActors",
                "MassCommon",
                "MassRepresentation",
                "MassLOD",
                "MassGameplayDebug",
                "MassSpawner",
                "MassSignals", 
                "DrawDebugLibrary"
			}
        );

		DynamicallyLoadedModuleNames.AddRange(
			new string[] {
			}
		);

		// Generate compile errors if using DrawDebug functions in test/shipping builds.
		PublicDefinitions.Add("SHIPPING_DRAW_DEBUG_ERROR=1");

        // Enable GM in Shipping mode, such as GOD
        PublicDefinitions.Add("ENABLE_GM_IN_SHIPPING=1");

        // Basic setup for External RPC Framework.
        // Functionality within framework will be stripped in shipping to remove vulnerabilities.
        PrivateDependencyModuleNames.Add("ExternalRpcRegistry");
		PrivateDependencyModuleNames.Add("HTTPServer"); // Dependency for ExternalRpcRegistry
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("WITH_RPC_REGISTRY=0");
			PublicDefinitions.Add("WITH_HTTPSERVER_LISTENERS=0");
		}
		else
		{
			PublicDefinitions.Add("WITH_RPC_REGISTRY=1");
			PublicDefinitions.Add("WITH_HTTPSERVER_LISTENERS=1");
		}

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(
				new string[]
				{
					"UnrealEd",
					"RewindDebuggerInterface",
				});
			PublicDependencyModuleNames.AddRange(
				new string[]
				{
					"ExtendRewindDebuggerTrack",
				}
			);
		}

		SetupGameplayDebuggerSupport(Target);
		SetupIrisSupport(Target);
	}
}
