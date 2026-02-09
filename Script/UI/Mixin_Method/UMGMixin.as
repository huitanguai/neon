mixin UWidget FindChildWidget(UUserWidget UserWidgetObj, const FName ChildWidgetName)
{
    return UMGFunc::FindChildWidgetByName(UserWidgetObj, ChildWidgetName);
}

mixin UWidget FindChildWidgetByPath(UUserWidget UserWidgetObj, const FString ChildWidgetPath)
{
    return UMGFunc::FindChildWidgetByPath(UserWidgetObj, ChildWidgetPath);
}   

