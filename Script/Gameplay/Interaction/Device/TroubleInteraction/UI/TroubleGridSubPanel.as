enum EGridCellType
{
	Empty,
	Start,
	End,
	Block,
	Player,
    Path
}

struct FGridCoord
{
    int32 X = 0;
    int32 Y = 0;

    bool IsEqual(const FGridCoord& Other) const
    {
        return X == Other.X && Y == Other.Y;
    }

};

struct FGridCell
{
    FGridCoord Coord;
	EGridCellType Type = EGridCellType::Empty;
};

class UTroubleGridSubPanel : UInteractionSubPanelBase_AS
{
    UPROPERTY(BindWidget)
    UGridPanel GridPanel;
    UPROPERTY(BindWidget)
    UMissionOperation_StageTips WBP_MissionOperation_StageTips;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimComplete;

    UPROPERTY(Category = "Grid|Config")
    UAkAudioEvent RightSound;
    UPROPERTY(Category = "Grid|Config")
    UAkAudioEvent WrongSound;
    UPROPERTY(EditAnywhere, Category = "Grid|Config")
	int32 GridWidth = 4;
	UPROPERTY(EditAnywhere, Category = "Grid|Config")
	int32 GridHeight = 4;
	UPROPERTY(EditAnywhere, Category = "Grid|Config")
	int32 ObstacleCount = 5;
    UPROPERTY(EditAnywhere, Category = "Grid|Config")
	TSubclassOf<UTroubleGridCell> CellClass;
    UPROPERTY(EditAnywhere, Category = "Grid|Config")
    float GridCellAnimGap = 0.05f;

    TArray<FGridCell> GridData = TArray<FGridCell>();
    TArray<FGridCell> CurGridData = TArray<FGridCell>();
    TArray<FGridCell> PlayerPath = TArray<FGridCell>();
	FGridCoord PlayerPos;
	FGridCoord StartPos;
	FGridCoord EndPos;
    
    bool bIsArriveEnd = false;

    int32 PathArrIndex = 0;

    void Start() override
    {
        Super::Start();

        FMO_StageTipsData MO_StageTipsData;
        MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_W);
        MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_A);
        MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_S);
        MO_StageTipsData.KeyTags.Add(GameplayTags::InputTag_Interact_Device_D);
        WBP_MissionOperation_StageTips.SetData(MO_StageTipsData);

        PlayAnimation(AnimStart);
        InitGrid();
        Log(f"UTroubleGridSubPanel::Start GridData : {GridData.Num()}");
    }

    void End() override
    {
        PlayAnimation(AnimOut);
        Super::End();
    }

    void Input_InteractPressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        //Print("Pressed : " + InputTag);
        Super::Input_InteractPressed(InputActionInstance, InputTag);

        if(!bIsArriveEnd)
        {
            FGridCoord Delta;
            if (InputTag == GameplayTags::InputTag_Interact_Device_W) Delta.X = -1;
            else if (InputTag == GameplayTags::InputTag_Interact_Device_S) Delta.X = 1;
            else if (InputTag == GameplayTags::InputTag_Interact_Device_A) Delta.Y = -1;
            else if (InputTag == GameplayTags::InputTag_Interact_Device_D) Delta.Y = 1;

            if (!Delta.IsEqual(FGridCoord()))
            {
                MovePlayer(Delta);
            }
        }
    }

    void Input_InteractReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        //Print("Released : " + InputTag);
        Super::Input_InteractReleased(InputActionInstance, InputTag);
        
        
    }

    void ReceiveMessage(FName InMessage) override
    {
        Super::ReceiveMessage(InMessage);
        
        if(InMessage == InteractDeviceMessage::RestoreAllInteractionMsg)
        {
            GridData.Empty();
            CurGridData.Empty();
            PlayerPath.Empty();

            RenderGrid();
        }
    }

    UFUNCTION()
    void InitGrid()
    {
        if(!GridData.IsEmpty())
            return;

        PlayerPath.Empty();
        bool bIsFirst = true;
        StartPos.X = 0;
        StartPos.Y = 0;
        EndPos.X = 3;
        EndPos.Y = 3;

        while(bIsFirst || !HasValidPath())
        {
            bIsFirst = false;
            int32 Len = GridWidth * GridHeight;
            for(int32 i = 0; i < Len; i++)
            {
                if(GridData.IsValidIndex(i))
                {
                    GridData[i].Type = EGridCellType::Empty;
                    IndexToXY(i, GridData[i].Coord.X, GridData[i].Coord.Y);
                }
                else
                {
                    FGridCell CD;
                    CD.Type = EGridCellType::Empty;
                    IndexToXY(i, CD.Coord.X, CD.Coord.Y);
                    GridData.Add(CD);
                }
            }

            // 设置起点、终点
            GridData[GetIndex(StartPos.X, StartPos.Y)].Type = EGridCellType::Start;
            GridData[GetIndex(EndPos.X, EndPos.Y)].Type = EGridCellType::End;

            // 添加障碍
            int ObstaclesPlaced = 0;
            while (ObstaclesPlaced < ObstacleCount)
            {
                FGridCoord Pos = RandCoord();
                int32 Index = GetIndex(Pos.X, Pos.Y);
                if (GridData[Index].Type == EGridCellType::Empty)
                {
                    GridData[Index].Type = EGridCellType::Block;
                    ++ObstaclesPlaced;
                }
            }
        }

        CurGridData = GridData;
        // 设置玩家初始位置
        PlayerPos = StartPos;
        CurGridData[GetIndex(PlayerPos.X, PlayerPos.Y)].Type = EGridCellType::Player;

        FGridCell NewStep;
        NewStep.Coord = PlayerPos;
        NewStep.Type = GridData[PlayerPos.Y * GridWidth + PlayerPos.X].Type;
        PlayerPath.Add(NewStep);

        RenderGrid();         
    }

    void RenderGrid()
    {
        if(GridData.IsEmpty())
        {
            GridPanel.ClearChildren();
            return;
        }

        if(GridPanel.GetChildrenCount() < GridWidth * GridHeight)
        {
            GridPanel.ClearChildren();
            APlayerController PC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
            if(!IsValid(PC))
                return;

            for (int32 Y = 0; Y < GridHeight; ++Y)
            {
                for (int32 X = 0; X < GridWidth; ++X)
                {
                    const FGridCell& Cell = CurGridData[GetIndex(X, Y)];

                    UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(WidgetBlueprint::CreateWidget(CellClass, PC));
                    if (!IsValid(ImageWidget))
                        continue;

                    GridPanel.AddChildToGrid(ImageWidget, X, Y);
                }
            }

            //动画
            for (int32 Y = 0; Y < GridHeight; ++Y)
            {
                for (int32 X = 0; X < GridWidth; ++X)
                {
                    UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(GetIndex(X, Y)));
                    if(IsValid(ImageWidget))
                        ImageWidget.PlayAnimStart();
                }
            }
            
        }

        for (int32 Y = 0; Y < GridHeight; ++Y)
        {
            for (int32 X = 0; X < GridWidth; ++X)
            {
                const FGridCell& Cell = CurGridData[GetIndex(X, Y)];
                UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(GetIndex(X, Y)));
                ImageWidget.UpdateCell(Cell.Type);
            }
        }
        
    }

    /** 当前网格是否有有效路径 */
    bool HasValidPath()
    {
        TArray<FGridCoord> Visited;
        TArray<FGridCoord> OpenList;
        int32 HeadIndex = 0;

        OpenList.Add(StartPos);
        Visited.Add(StartPos);

        TArray<FGridCoord> Directions;
        Directions.Add(NewCoord(1, 0));
        Directions.Add(NewCoord(-1, 0));
        Directions.Add(NewCoord(0, 1));
        Directions.Add(NewCoord(0, -1));

        while (HeadIndex < OpenList.Num())
        {
            FGridCoord Current = OpenList[HeadIndex];
            HeadIndex++;

            if (Current.IsEqual(EndPos))
            {
                return true;
            }

            for (const FGridCoord& Dir : Directions)
            {
                FGridCoord Next = NewCoord(Current.X + Dir.X, Current.Y + Dir.Y);

                if (!IsValidCoord(Next) || Visited.Contains(Next))
                {
                    continue;
                }

                const FGridCell& Cell = GridData[GetIndex(Next.X, Next.Y)];
                if (Cell.Type == EGridCellType::Block)
                {
                    continue;
                }

                OpenList.Add(Next);
                Visited.Add(Next);
            }
        }

        return false;
    }

    UFUNCTION()
    void MovePlayer(const FGridCoord& Delta)
    {
        FGridCoord NewPos = NewCoord(PlayerPos.X + Delta.X, PlayerPos.Y + Delta.Y);
        if (!IsValidCoord(NewPos))  //超出界限
        {
            return;
        }

        int32 NewIndex = NewPos.Y * GridWidth + NewPos.X;
        int32 OldIndex = PlayerPos.Y * GridWidth + PlayerPos.X;

        if (CurGridData[NewIndex].Type == EGridCellType::Block) //障碍物
        {
            AkGameplay::PostEvent(WrongSound, InteractDevice, 0);
            UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(NewIndex));
            if(IsValid(ImageWidget))
                ImageWidget.PlayAnimError();
            return;
        }

        // 回退：如果目标格子是 Path
        if (CurGridData[NewIndex].Type == EGridCellType::Path)
        {
            // 当前位置
            CurGridData[GetIndex(PlayerPos.X, PlayerPos.Y)].Type = GridData[GetIndex(PlayerPos.X, PlayerPos.Y)].Type;
            // 弹出路径直到找到这个格子
            while (PlayerPath.Num() > 0)
            {
                FGridCell LastStep = PlayerPath[PlayerPath.Num() - 1];
                int32 LastIndex = GetIndex(LastStep.Coord.X, LastStep.Coord.Y);
                CurGridData[LastIndex].Type = GridData[LastIndex].Type;

                if (LastStep.Coord.IsEqual(NewPos))
                {
                    break;
                }
                else
                {
                    PlayerPath.RemoveAt(PlayerPath.Num() - 1);
                }
            }
            PlayerPos = NewPos;
        }
        else
        {
            PlayerPos = NewPos;
            FGridCell NewStep;
            NewStep.Coord = PlayerPos;
            NewStep.Type = GridData[OldIndex].Type;
            PlayerPath.Add(NewStep);
            CurGridData[OldIndex].Type = EGridCellType::Path;
        }
        AkGameplay::PostEvent(RightSound, InteractDevice, 0);
        UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(NewIndex));
        if(IsValid(ImageWidget))
            ImageWidget.PlayAnimLink();

        //GridData[OldIndex].Type = EGridCellType::Empty;
        CurGridData[NewIndex].Type = EGridCellType::Player;

        //Print(f"PlayerPath.Num={PlayerPath.Num()}");

        RenderGrid();
        if(PlayerPos.IsEqual(EndPos))
            OnComplete();
    }

    UFUNCTION()
    void OnComplete()
    {
        bIsArriveEnd = true;
        FWidgetAnimationDynamicEvent AnimCompleteFinish;
        AnimCompleteFinish.BindUFunction(this, n"End"); 
        BindToAnimationFinished(AnimComplete, AnimCompleteFinish);
        PlayAnimation(AnimComplete, 0.f, 1, EUMGSequencePlayMode::Forward, 4.f, false);

        PathArrIndex = 0;
        System::SetTimerByName(this, n"StartPathAnim", GridCellAnimGap, true);
        
        StartPathAnim();

        //TODO: ZLY
        //任务上报
        // if(IsValid(InteractDevice) && InteractDevice.TaskData != nullptr)
        // {
        //     UTaskNodeBase CurNode = InteractDevice.TaskData.GetCurNode();
        //     if(CurNode != nullptr)
        //     {
        //         Log(f"UTroubleGridSubPanel::OnComplete Neon::InteractionToASEvent ActorId={InteractDevice.ActorId} DoneEvent={CurNode.NodePram.DoneEvent}");
        //         Neon::InteractionToASEvent(this, InteractDevice.ActorId, CurNode.NodePram.DoneEvent);
        //     }
        // }
    }

    UFUNCTION()
    void StartPathAnim()
    {
        if(PlayerPath.IsValidIndex(PathArrIndex))
        {
            FGridCell CurCell = PlayerPath[PathArrIndex]; 
            int32 CurIndex = GetIndex(CurCell.Coord.X, CurCell.Coord.Y);
            UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(CurIndex));
            if(IsValid(ImageWidget))
            {
                // ImageWidget.UnbindAllFromAnimationFinished(ImageWidget.AnimComplete);
                // FWidgetAnimationDynamicEvent AnimCompleteFinish;
                // AnimCompleteFinish.BindUFunction(this, n"OnGridCellAnimCompleteFinish"); 
                // ImageWidget.BindToAnimationFinished(ImageWidget.AnimComplete, AnimCompleteFinish);
                ImageWidget.PlayAnimComplete();
                Log(f"UTroubleGridSubPanel::StartPathAnim PlayAnimComplete PlayerPath PathArrIndex={PathArrIndex}");
            }
            PathArrIndex++;
        }
        else
        {
            System::ClearTimer(this, "StartPathAnim");
            Log(f"UTroubleGridSubPanel::StartPathAnim PathArrIndex Is InValid Index PlayerPath PathArrIndex={PathArrIndex}");
        }
    }

    // UFUNCTION()
    // void OnGridCellAnimCompleteFinish()
    // {
    //     if(PlayerPath.IsValidIndex(PathArrIndex))
    //     {
    //         FGridCell CurCell = PlayerPath[PathArrIndex]; 
    //         int32 CurIndex = GetIndex(CurCell.Coord.X, CurCell.Coord.Y);
    //         UTroubleGridCell ImageWidget = Cast<UTroubleGridCell>(GridPanel.GetChildAt(CurIndex));
    //         if(IsValid(ImageWidget))
    //         {
    //             PathArrIndex++;
                
    //         }
            
    //     }
    //     else
    //     {
    //         Log(f"UTroubleGridSubPanel::OnGridCellAnimCompleteFinish PathArrIndex Is InValid Index PlayerPath PathArrIndex={PathArrIndex}");
    //     }
        
    // }

    int32 GetIndex(int32 X, int32 Y) 
    { 
        return Y * GridWidth + X; 
    }

    void IndexToXY(int32 Index, int32& OutX, int32& OutY)
    {
        OutY = Math::IntegerDivisionTrunc(Index, GridWidth);
        OutX = Index % GridWidth;
    }

    FGridCoord RandCoord()
    {
        FGridCoord NewCoord;
        NewCoord.X = Math::RandRange(0, GridWidth - 1);
        NewCoord.Y = Math::RandRange(0, GridHeight - 1);
        return NewCoord;
    }

    FGridCoord NewCoord(int32 InX, int32 InY)
    {
        FGridCoord NewCoord;
        NewCoord.X = InX;
        NewCoord.Y = InY;
        return NewCoord;
    }

    bool IsValidCoord(FGridCoord InCoord) 
    {
        return InCoord.X >= 0 && InCoord.X < GridWidth && InCoord.Y >= 0 && InCoord.Y < GridHeight;
    }
}