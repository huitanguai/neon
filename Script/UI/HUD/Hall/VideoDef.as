
namespace MediaTagName
{
    const FName EnterLevel = n"Video.Start.EnterLevel";
    const FName EndTask = n"Video.Task.EndTask";
    const FName FailEndTask = n"Video.Task.FailEndTask";
    const FName Test1 = n"Video.Test1";
}

struct FVideoData
{
    UPROPERTY()
    FGameplayTag MediaTag;

    UPROPERTY()
    UMediaSource Media;

    UPROPERTY()
    FName MediaCoverImage;

    UPROPERTY()
    TObjectPtr<UAkAudioEvent> MediaAkSound;
}
