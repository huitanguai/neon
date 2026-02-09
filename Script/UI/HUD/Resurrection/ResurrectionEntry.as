// Unified entry for teammate and command center buttons/markers keyed by actor.
struct FResurrectionEntry
{
    TWeakObjectPtr<AActor> EntryActor;
    FText Label;
    bool bEnabled = true;
    bool bVisible = true;
    FVector2D MapPosition = FVector2D::ZeroVector;
}
