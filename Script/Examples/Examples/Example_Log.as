const int IntValue = 20;
const FString StringValue = "Hello";

// CategoryName 就是日志的类别名称, 通常用于过滤日志信息, 可以自定义
// void ::Log(
// 		FName CategoryName,
// 		FString Text
// )

// Condition 为输出条件，只有为true时才会输出
// void LogIf(bool Condition, const FName& CategoryName, const FString& Text)
// {
// 	if (Condition)
// 	{
// 		Log(CategoryName, Text);
// 	}
// }

UFUNCTION(BlueprintCallable, Category = "Example")
void LogExample()
{
	Log("This is an example log message from Example_Log.as");
    Log("IntValue = " + IntValue);
    Log(n"LogTemp1", "This is an example log message from Example_Log.as");

    bool Condition = true;
    LogIf(Condition,n"LogTemp1", "This is an example log message from Example_Log.as");
}

UFUNCTION(BlueprintCallable, Category = "Example")
void DisplayExample()
{
    LogDisplay("This is an example error log message from Example_Log.as");
    LogDisplay("StringValue = " + StringValue);
    LogDisplay(n"LogAbilitysystem", "This is an example error LogDisplay message from Example_Log.as");

    bool Condition = true;
    LogDisplayIf(Condition,n"LogAbilitysystem", "This is an example error LogDisplay message from Example_Log.as");
}

UFUNCTION(BlueprintCallable, Category = "Example")
void WarningExample()
{
    Warning("This is an example error log message from Example_Log.as");
    Warning("StringValue = " + StringValue);
    Warning(n"LogAbilitysystem", "This is an example Warning log message from Example_Log.as");

    bool Condition = true;
    WarningIf(Condition,n"LogAbilitysystem", "This is an example Warning log message from Example_Log.as");
}

UFUNCTION(BlueprintCallable, Category = "Example")
void ErrorExample()
{
    Error("This is an example error log message from Example_Log.as");
    Error("StringValue = " + StringValue);
    Error(n"LogAbilitysystem", "This is an example error log message from Example_Log.as");

    bool Condition = true;
    ErrorIf(Condition,n"LogAbilitysystem", "This is an example error log message from Example_Log.as");
}

UFUNCTION(BlueprintCallable, Category = "Example")
void VerboseExample()
{
    Verbose("This is an example verbose log message from Example_Log.as");
    Verbose("StringValue = " + StringValue);
    Verbose(n"LogAbilitysystem", "This is an example verbose log message from Example_Log.as");

    bool Condition = true;
    VerboseIf(Condition,n"LogAbilitysystem", "This is an example verbose log message from Example_Log.as");
}

UFUNCTION(BlueprintCallable, Category = "Example")
void VeryVerboseExample()
{
    VeryVerbose("This is an example very verbose log message from Example_Log.as");
    VeryVerbose("StringValue = " + StringValue);
    VeryVerbose(n"LogAbilitysystem", "This is an example very verbose log message from Example_Log.as");

    bool Condition = true;
    VeryVerboseIf(Condition,n"LogAbilitysystem", "This is an example very verbose log message from Example_Log.as");
}