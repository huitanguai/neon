// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CollectionManagerTypes.h"
#include "Commandlets/Commandlet.h"
#include "PCGMapGeneratorCommandlet.generated.h"


/**
 * lvzx pcg自动化
 */
UCLASS()
class UPCGMapGeneratorCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	// Begin UCommandlet Interface
	virtual int32 Main(const FString& Params) override;
	// End UCommandlet Interface

	//static void ParseCommandLine(const FString& CmdLine, TArray<FString>& Tokens, TArray<FString>& Switches)
	//{
	//	ParseCommandLine(*CmdLine, Tokens, Switches);
	//}

};
