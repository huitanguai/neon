class UNeonAIScriptEnvironmentSubsystem : UNeonAIEnvironmentSubsystem
{
    bool bAlawysAllowWeatherAffectLocation = true;

    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        UWorld World = Cast<UWorld>(Outer);
        if (IsValid(World))
        {
            return World.GetNetMode() != ENetMode::NM_Client;
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    bool IsWeatherRuleAffectingLocation(FGameplayTag EnvironmentTag, FVector Location) const
    {
        if (bAlawysAllowWeatherAffectLocation)
        {
            return true;
        }
        
        bool bFoundAnyMatchingWeather = false;

        TArray<AActor> WeatherActors;
        Gameplay::GetAllActorsOfClass(AWeatherActorBase_AS, WeatherActors);
        for (AActor Actor : WeatherActors)
        {
            AWeatherActorBase_AS WeatherActor = Cast<AWeatherActorBase_AS>(Actor);
            if (!IsValid(WeatherActor))
            {
                continue;
            }

            if (WeatherActor.AIEnvironmentTag != EnvironmentTag)
            {
                continue;
            }

            bFoundAnyMatchingWeather = true;

            // Only consider active weather.
            if (WeatherActor.WeatherStateData.WeatherState < WeatherActorType::EWeatherActorState::Open ||
                WeatherActor.WeatherStateData.WeatherState >= WeatherActorType::EWeatherActorState::Close)
            {
                continue;
            }

            // if (IsPointInArea2D(Location, WeatherActor.BoundLine))
            // {
            //     return true;
            // }

            if (WeatherActor.IsLocationInWeatherArea(Location))
            {
                return true;
            }
        }

        return false;
    }

    bool IsPointInArea2D(const FVector& WorldLocation, USplineComponent Spline) const
    {
        if (!IsValid(Spline) || !Spline.IsClosedLoop())
        {
            return true;
        }

        const int32 PointCount = Spline.GetNumberOfSplinePoints();
        if (PointCount < 3)
        {
            return true;
        }

        TArray<FVector2D> Vertices;
        Vertices.Reserve(PointCount);
        for (int32 Index = 0; Index < PointCount; ++Index)
        {
            FVector Point = Spline.GetLocationAtSplinePoint(Index, ESplineCoordinateSpace::World);
            Vertices.Add(FVector2D(Point.X, Point.Y));
        }

        return IsPointInPolygon(FVector2D(WorldLocation.X, WorldLocation.Y), Vertices);
    }

    bool IsPointInPolygon(const FVector2D& Point, const TArray<FVector2D>& Vertices) const
    {
        const int32 NumVertices = Vertices.Num();
        bool bIsInside = false;
        for (int32 i = 0; i < NumVertices; ++i)
        {
            const int32 j = (i + NumVertices - 1) % NumVertices;
            const bool bIntersects = ((Vertices[i].Y > Point.Y) != (Vertices[j].Y > Point.Y))
                && (Point.X < (Vertices[j].X - Vertices[i].X) * (Point.Y - Vertices[i].Y) / (Vertices[j].Y - Vertices[i].Y) + Vertices[i].X);
            if (bIntersects)
            {
                bIsInside = !bIsInside;
            }
        }
        return bIsInside;
    }
}
