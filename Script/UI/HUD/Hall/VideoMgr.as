UCLASS()
class UVideoMgr : UScriptGameInstanceSubsystem
{  
    UPROPERTY()
    TMap<FName, FVideoData> MediaTagDic; 

    UPROPERTY()
    UMediaPlayer MediaPlayer;

    UPROPERTY()
    UMediaTexture MediaTexture;

    UPROPERTY()
    UMaterialInstanceDynamic MediaMaterialInstance;

    int32 MediaAkSoundAudioEventID = 0;

    bool bIsPlayVideo = false;

    // PlayMediaByTagWithCallBack 使用的缓存回调对象与函数名（用于在回调执行后自动解绑）
    UObject MediaEndCallbackObj;
    FName MediaEndCallbackFuncName = NAME_None;

    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        bool bIsClient = Neon::IsClientOrStandalone(Outer);
        Log(f"UVideoMgr ShouldCreateSubsystem:{bIsClient}");
        return bIsClient;
    }

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        bool bIsClient = Neon::IsClientOrStandalone(GetWorld());
        Log(f"UVideoMgr Initialize:{bIsClient}");
        MediaTagDic.Empty();
        TArray<FVideoData> VideoList;
        UObject TempTableObject = LoadObject(this, "/Game/UI/UMG/Video/DT_Video.DT_Video");
        if(TempTableObject != nullptr)
        {
            UDataTable DataTable = Cast<UDataTable>(TempTableObject);
            if(DataTable.IsValid_())
            {
                DataTable.GetAllRows(VideoList);
            }
        }

        for(FVideoData Tmp : VideoList)
        {
            MediaTagDic.Add(Tmp.MediaTag.GetTagName(), Tmp);
        }

        _InitializeMediaObjects();
    }
    
    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        MediaTagDic.Empty();
        _DeinitializeMediaObjects();
    }

    void _InitializeMediaObjects()
    {
        // 创建 MediaPlayer
        MediaPlayer = NewObject(this, UMediaPlayer);
        
        // 创建 MediaTexture
        MediaTexture = NewObject(this, UMediaTexture);
        if(MediaTexture.IsValid_() && MediaPlayer.IsValid_())
        {
            MediaPlayer.PlayOnOpen = true;
            MediaTexture.SetMediaPlayer(MediaPlayer);
            //需要更新资源，否则不会切换资源
            MediaTexture.UpdateResource();
        }

        _CreateMediaMaterialInstance();
    }

    void _CreateMediaMaterialInstance()
    {
        FUMGExtResConfig ResCfg;
        auto DataHelper = UNeonUIMgr::Get().GetConfigDataHelper();
        if(DataHelper.IsValid_())
        {
            DataHelper.DT_ResCfgData.FindRow(n"M_DefaultVideoMat", ResCfg);
            UObject BaseMaterialObj = LoadObject(this, ResCfg.ResObjSoftPtr.GetLongPackageName());
            UMaterialInterface BaseMaterial = Cast<UMaterialInterface>(BaseMaterialObj);
            if(BaseMaterial.IsValid_())
            {
                MediaMaterialInstance = Material::CreateDynamicMaterialInstance(BaseMaterial);
                if(MediaMaterialInstance.IsValid_() && MediaTexture.IsValid_())
                {
                    // 默认MediaTexture材质参数名通常为"Texture"或"MediaTexture"
                    MediaMaterialInstance.SetTextureParameterValue(n"Texture", MediaTexture);
                }
            }   
        }
    }

    void _DeinitializeMediaObjects()
    {
        // 先关闭媒体播放，清理回调
        if(MediaPlayer.IsValid_())
        {
            _ClearMediaCallbacks();
            MediaPlayer.Close();
        }
        
        MediaPlayer = nullptr;
        MediaTexture = nullptr;
        MediaMaterialInstance = nullptr;
    }


    UFUNCTION()
    UMediaSource GetMediaSourceByTag(FName InMediaTag)
    {
        if(MediaTagDic.Contains(InMediaTag))
            return MediaTagDic[InMediaTag].Media;
        return nullptr;
    }

    // 播放指定标签的视频，并在播放结束时回调指定对象上的函数（参考 MediaPlayer.OnEndReached 的用法）
    // 第三个参数：bLoop，用于控制是否循环播放
    UFUNCTION()
    void PlayMediaByTagWithCallBack(FName InMediaTag, UObject RenderTarget = nullptr, bool bLoop = false, UObject InCallBackObj = nullptr, FName InCallBackFuncName = NAME_None)
    {
        // 使用初始化时创建的 MediaPlayer
        if(!MediaPlayer.IsValid_() || !MediaTexture.IsValid_())
            return;

        if(!MediaMaterialInstance.IsValid_())
        {
            _CreateMediaMaterialInstance();
        }
        if(!MediaMaterialInstance.IsValid_())
        {
            return;
        }

        // 获取对应的媒体源
        UMediaSource MediaSource = GetMediaSourceByTag(InMediaTag);
        if(!MediaSource.IsValid_())
            return;

        // 先清理旧的回调（包含一次性内部回调）
        _ClearMediaCallbacks();

        // 注册新的结束回调
        if(InCallBackObj.IsValid_() && InCallBackFuncName != NAME_None)
        {
            // 记录一次性回调信息
            MediaEndCallbackObj = InCallBackObj;
            MediaEndCallbackFuncName = InCallBackFuncName;

            // 绑定外部回调
            MediaPlayer.OnEndReached.AddUFunction(InCallBackObj, InCallBackFuncName);
            // 再额外绑定一个内部一次性回调，用于在第一次触发后自动解绑
            MediaPlayer.OnEndReached.AddUFunction(this, n"OnMediaEndReachedOnce");
        }

        // 设置循环播放
        MediaPlayer.SetLooping(bLoop);

        //需要更新资源，否则会闪一帧旧资源
        MediaTexture.UpdateResource();

        // 播放视频
        bool bOpenOk = MediaPlayer.OpenSource(MediaSource);
        if(bOpenOk)
        {
            if(RenderTarget.IsValid_())
            {
                UImage TargetImage = Cast<UImage>(RenderTarget);
                if(TargetImage.IsValid_())
                {
                    TargetImage.SetBrushFromMaterial(MediaMaterialInstance);
                }
                if(MediaTagDic[InMediaTag].MediaAkSound.Get().IsValid_())
                {
                    MediaAkSoundAudioEventID = AkGameplay::PostEvent(MediaTagDic[InMediaTag].MediaAkSound, nullptr, 0, FOnAkPostEventCallback());
                }
            }
        }
    }

    // 内部辅助函数：清理所有回调绑定
    void _ClearMediaCallbacks()
    {
        if(MediaPlayer.IsValid_())
        {
            // 解绑外部回调
            if(MediaEndCallbackObj.IsValid_() && MediaEndCallbackFuncName != NAME_None)
            {
                MediaPlayer.OnEndReached.Unbind(MediaEndCallbackObj, MediaEndCallbackFuncName);
            }
            // 解绑内部一次性回调
            MediaPlayer.OnEndReached.Unbind(this, n"OnMediaEndReachedOnce");
        }

        if (MediaAkSoundAudioEventID != 0)
		{
			Neon::StopSoundEvent(MediaAkSoundAudioEventID);
			MediaAkSoundAudioEventID = 0;
		}

        MediaEndCallbackObj = nullptr;
        MediaEndCallbackFuncName = NAME_None;
    }

    // 内部一次性回调：在 MediaPlayer.OnEndReached 第一次触发后，自动解绑用户回调和自身
    UFUNCTION()
    void OnMediaEndReachedOnce()
    {
        _ClearMediaCallbacks();
    }

    UFUNCTION()
    void CloseMedia()
    {
        if(!MediaPlayer.IsValid_())
            return;
        
        // 关闭前先清理所有回调绑定
        _ClearMediaCallbacks();
        
        MediaPlayer.Close();
    }


    // 切换播放/暂停状态
    UFUNCTION()
    void TogglePlayPause()
    {
        if(!MediaPlayer.IsValid_())
            return;
        if(MediaPlayer.IsPlaying())
        {
            MediaPlayer.Pause();
            Neon::PauseSoundEvent(MediaAkSoundAudioEventID);
        }
        else
        {
            MediaPlayer.Play();
            Neon::ResumeSoundEvent(MediaAkSoundAudioEventID);
        }
    }

    // 保持向后兼容的别名
    UFUNCTION()
    void PlayMedia()
    {
        TogglePlayPause();
    }

    UFUNCTION()
    bool IsPlaying()
    {
        if(!MediaPlayer.IsValid_())
            return false;
        return MediaPlayer.IsPlaying();
    }

    UFUNCTION()
    void MuteMedia()
    {
       
    }

    // 判断指定标签的视频是否有声音
    UFUNCTION()
    bool HasMediaSound(FName InMediaTag)
    {
        if(MediaTagDic.Contains(InMediaTag))
        {
            return MediaTagDic[InMediaTag].MediaAkSound.Get().IsValid_();
        }
        return false;
    }

}

    