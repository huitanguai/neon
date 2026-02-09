struct FTaskScoreDesc
{

    //类型
    UPROPERTY()
    ETaskScoreType TaskScoreType;

    //权重
    UPROPERTY()
    int32 Score;
};

enum ETaskScoreType
{
	//主线分
	MainLine,
	//分支分
	Branch,
    //击杀分
    Kill,
    // 额外分
    Extra,
};

// enum ETaskEnGradeType
// {
// 	SSS,
// 	SS,
//     S,
//     A,
//     B,
//     C,
//     D,
// };

// USTRUCT(meta = (UserTableName = "TaskScoreTitle"))
// struct FTaskScoreTitle
// {

//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     int32 TaskScoreTitle_ID;

//     //评级
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     FText EnGrade;

//     //难度
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     int32 Difficulty;

//     //评级枚举
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     ETaskEnGradeType GradeType;

//     //大于等于
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     int32 OverScore;

//     //团队称号
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     FText Title;

//     //评语
//     UPROPERTY(EditAnywhere, BlueprintReadOnly)
//     TArray<FText> ReMarkList;
// };

struct FTaskScoreKill
{
    //难度
    UPROPERTY()
    EGameDifficultyLevel DifficultyLevel;

    //怪物ID
    UPROPERTY()
    int32 MonsterId;

    //怪物數量
    UPROPERTY()
    int32 MonsterNum;

    //任务名称
    UPROPERTY()
    FText TaskName;
};

struct FTaskScoreExtra
{
    //大于等于
    UPROPERTY()
    int32 PreRate;

    //小于等于
    UPROPERTY()
    int32 NextRate;

    //奖励分
    UPROPERTY()
    int32 Score;
};

