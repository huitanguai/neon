struct FItemQualityLoadingData
{
    UPROPERTY()
    float LoadingTime = 0.f;

    UPROPERTY()
    EItemAnimLoad ItemAnimLoad;

    // 在宝箱加载声音 
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> LoadingAudioInBox;

    // 在宝箱搜索声音 
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> SearchAudioInBox;

    // 开始掉落声音 
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> StartDropAudio;

    // 拾取声音 
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> InBagAudio;
};


// 道具品质加载配置
struct FItemQualityLoadingConfig
{
    // 道具品质 -- 加载时间
	UPROPERTY()
    TMap<EItemQuality, FItemQualityLoadingData> ItemQualityLoadingConfig;
};

enum EItemAnimLoad
{
    // 低级出现动画
    AnimLoadNormal,
    //中级出现动画  
    AnimLoadModerate,
    //高级出现动画 
    AnimLoadPremium2,  
    //超高级出现动画 
    AnimLoadPremium,    
};