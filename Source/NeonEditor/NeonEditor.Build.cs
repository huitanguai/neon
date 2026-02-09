// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class NeonEditor : ModuleRules
{
    public NeonEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        //OptimizeCode = CodeOptimization.Never;
        // Lijiale change begin: Strict compile checking
        IWYUSupport = IWYUSupport.Full;
        bUseUnity = false;
        PCHUsage = PCHUsageMode.NoPCHs;
        // Lijiale change end: Strict compile checking
        string ModulePath = Path.GetDirectoryName(ModuleDirectory);
        PublicIncludePaths.AddRange(
			new string[] {
				"NeonEditor",
            }
		);

		PrivateIncludePaths.AddRange(
			new string[] {
               // Path.Combine(ModulePath, "..", "Plugins", "Source", "Public"),
            }
		);

		PublicDependencyModuleNames.AddRange(
            new string[] {
                "Core",
                "CoreUObject",
                "Engine",
                "EditorFramework",
                "UnrealEd",
				"PhysicsCore",
				"GameplayTagsEditor",
				"GameplayTasksEditor",
				"GameplayAbilities",
				"GameplayAbilitiesEditor",
				"StudioTelemetry",
				"NeonGame",
				"Blutility",
				"UMG",
				"UMGEditor",
				"Niagara",
				"DeveloperSettings",
				"Json",
                "LandscapeEditor",
				"Foliage",
                "RenderCore",
                "LevelEditor",
                "EditorScriptingUtilities",
                "PropertyEditor",
                "NavigationSystem",
                "UnrealEd", 
                "EditorSubsystem", 
                "SkeletalMeshEditor",
                "ChooserEditor",
                "Chooser",
                "StructUtils",
                "SkeletalMeshUtilitiesCommon",
                "UnrealEd",                   
                "EditorFramework",           
                "AssetRegistry",             
				"AssetTools",
                "PCG",
                "GameplayTags",
				"InterchangeEngine",
				"InterchangeCore",
				"Core",
				"CoreUObject",
				"Engine",
				"InterchangeCore",
				"InterchangeEngine",
				"Sockets",
				"Networking",
				"PythonScriptPlugin",
                "HoudiniEngineEditor",
                "HoudiniEngineRuntime",
                "HoudiniEngine",
                "RHI",
                "VirtualAnimationToolsEditor", 
                "SequencerWidgets",
                "Slate",
                "SlateCore",
                "AdvancedPreviewScene",
                "ApplicationCore",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[] {
				"InputCore",
				"Slate",
				"SlateCore",
				"ToolMenus",
				"EditorStyle",
				"DataValidation",
				"MessageLog",
				"Projects",
				"DeveloperToolSettings",
				"CollectionManager",
				"SourceControl",
				"Chaos",
				"Landscape",
				"MeshDescription",
				"StaticMeshDescription",
                "LandscapeEditor",
                "UnrealEd",
				"UMGExtEditor",
                "AssetRegistry",
                "ContentBrowser",
                "InterchangeCore",        
                "InterchangeEngine",
                "InterchangePipelines",
                "InterchangeFactoryNodes",
                "InterchangeNodes" ,
                 "HoudiniEngineEditor",
                "HoudiniEngineRuntime",
                "HoudiniEngine", 
                "WorkspaceMenuStructure",
                "Common", 
                "TemplateSequence",
                "MovieScene",
                "MovieSceneTracks",
                "HTTP",
                "HTTPServer",
                "WebSocketNetworking",
                "FBX",
                "AkAudio",
                "AngelscriptCode",
            }
        );

		DynamicallyLoadedModuleNames.AddRange(
			new string[] {
			}
		);
		// Basic setup for External RPC Framework.
		// Functionality within framework will be stripped in shipping to remove vulnerabilities.
		PrivateDependencyModuleNames.Add("ExternalRpcRegistry");
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("WITH_RPC_REGISTRY=0");
			PublicDefinitions.Add("WITH_HTTPSERVER_LISTENERS=0");
		}
		else
		{
			PrivateDependencyModuleNames.Add("HTTPServer");
			PublicDefinitions.Add("WITH_RPC_REGISTRY=1");
			PublicDefinitions.Add("WITH_HTTPSERVER_LISTENERS=1");
		}
		// Generate compile errors if using DrawDebug functions in test/shipping builds.
		PublicDefinitions.Add("SHIPPING_DRAW_DEBUG_ERROR=1");
    }
}
