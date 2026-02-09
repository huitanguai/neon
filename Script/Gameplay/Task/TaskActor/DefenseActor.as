UCLASS()
class ADefenseActor : AScriptStateTreeStartActor
{
	ADefCircle_ST CircleActor;

	// 服务端调用
    void SetCircleActor(ADefCircle_ST M_CircleActor)
    {
        CircleActor = M_CircleActor;
    }

    // 服务端调用
    void RemoveSurviveCircle()
    {
        if(CircleActor != nullptr )
        {
            CircleActor.DestroyActor();
            CircleActor = nullptr;
        }

    }


}

