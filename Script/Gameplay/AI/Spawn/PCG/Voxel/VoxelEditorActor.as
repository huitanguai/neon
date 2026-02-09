
class AVoxelEditorActor : AActor
{

    UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
        
	}

	UFUNCTION(BlueprintEvent, CallInEditor, Category = "Tools")
	void V1_GenLIData()
	{
		UWorld LocalWorld = GetWorld();
		if (LocalWorld == nullptr)
		{
			return;
		}
		GenerateLevelInstanceDataTool::Run(LocalWorld);
	}
}