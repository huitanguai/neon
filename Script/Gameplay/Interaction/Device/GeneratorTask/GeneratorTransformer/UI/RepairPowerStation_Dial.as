class URepairPowerStation_Dial : UUserWidget
{
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem01;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem02;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem03;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem04;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem05;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem06;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem07;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem08;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem09;
    UPROPERTY(BindWidget)
    private URepairPowerStation_DialItem WBPDialItem10;

    void SelectIcon(int32 Index)
    {
        switch(Index)
        {
            case 1:
            {
                WBPDialItem01.SelectIcon();
                break;
            }
            case 2:
            {
                WBPDialItem02.SelectIcon();
                break;
            }
            case 3:
            {
                WBPDialItem03.SelectIcon();
                break;
            }
            case 4:
            {
                WBPDialItem04.SelectIcon();
                break;
            }
            case 5:
            {
                WBPDialItem05.SelectIcon();
                break;
            }
            case 6:
            {
                WBPDialItem06.SelectIcon();
                break;
            }
            case 7:
            {
                WBPDialItem07.SelectIcon();
                break;
            }
            case 8:
            {
                WBPDialItem08.SelectIcon();
                break;
            }
            case 9:
            {
                WBPDialItem09.SelectIcon();
                break;
            }
        }
    }

    void ResetIcon()
    {
        WBPDialItem01.SelectIcon();
        WBPDialItem02.SelectIcon();
        WBPDialItem03.SelectIcon();
        WBPDialItem04.SelectIcon();
        WBPDialItem05.SelectIcon();
        WBPDialItem06.SelectIcon();
        WBPDialItem07.SelectIcon();
        WBPDialItem08.SelectIcon();
        WBPDialItem09.SelectIcon();
        WBPDialItem10.SelectIcon();
    }

    void PlayAnimAllError()
    {
        WBPDialItem01.PlayAnimError();
        WBPDialItem02.PlayAnimError();
        WBPDialItem03.PlayAnimError();
        WBPDialItem04.PlayAnimError();
        WBPDialItem05.PlayAnimError();
        WBPDialItem06.PlayAnimError();
        WBPDialItem07.PlayAnimError();
        WBPDialItem08.PlayAnimError();
        WBPDialItem09.PlayAnimError();
        WBPDialItem10.PlayAnimError();
    }
    void PlayAnimError(int32 Index)
    {
        switch(Index)
        {
            case 1:
            {
                WBPDialItem01.PlayAnimError();
                break;
            }
            case 2:
            {
                WBPDialItem02.PlayAnimError();
                break;
            }
            case 3:
            {
                WBPDialItem03.PlayAnimError();
                break;
            }
            case 4:
            {
                WBPDialItem04.PlayAnimError();
                break;
            }
            case 5:
            {
                WBPDialItem05.PlayAnimError();
                break;
            }
            case 6:
            {
                WBPDialItem06.PlayAnimError();
                break;
            }
            case 7:
            {
                WBPDialItem07.PlayAnimError();
                break;
            }
            case 8:
            {
                WBPDialItem08.PlayAnimError();
                break;
            }
            case 9:
            {
                WBPDialItem09.PlayAnimError();
                break;
            }
        }
    }

    void PlayAnimRight(int32 Index)
    {
        switch(Index)
        {
            case 1:
            {
                WBPDialItem01.PlayAnimRight();
                break;
            }
            case 2:
            {
                WBPDialItem02.PlayAnimRight();
                break;
            }
            case 3:
            {
                WBPDialItem03.PlayAnimRight();
                break;
            }
            case 4:
            {
                WBPDialItem04.PlayAnimRight();
                break;
            }
            case 5:
            {
                WBPDialItem05.PlayAnimRight();
                break;
            }
            case 6:
            {
                WBPDialItem06.PlayAnimRight();
                break;
            }
            case 7:
            {
                WBPDialItem07.PlayAnimRight();
                break;
            }
            case 8:
            {
                WBPDialItem08.PlayAnimRight();
                break;
            }
            case 9:
            {
                WBPDialItem09.PlayAnimRight();
                break;
            }
        }
    }

    void ResetAll()
    {
        WBPDialItem01.ResetAnim();
        WBPDialItem02.ResetAnim();
        WBPDialItem03.ResetAnim();
        WBPDialItem04.ResetAnim();
        WBPDialItem05.ResetAnim();
        WBPDialItem06.ResetAnim();
        WBPDialItem07.ResetAnim();
        WBPDialItem08.ResetAnim();
        WBPDialItem09.ResetAnim();
        WBPDialItem10.ResetAnim();
    }
};