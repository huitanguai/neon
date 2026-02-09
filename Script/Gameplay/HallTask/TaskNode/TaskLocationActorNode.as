
class UTaskLocationActorNode:UTaskNodeBase
{

    UFUNCTION(BlueprintOverride)
    void StartDoNode()
    {

    }

    UFUNCTION(BlueprintOverride)
    void EndNode()
    {
        Super::EndNode();
        
    }


};