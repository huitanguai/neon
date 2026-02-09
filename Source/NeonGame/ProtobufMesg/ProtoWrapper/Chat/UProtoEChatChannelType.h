// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "UProtoEChatChannelType.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProtoEChatChannelType : public UObject
{
    GENERATED_BODY()
public:
	static constexpr int32 _CHAT_CHANNEL_TYPE_NONE = 0;
	UFUNCTION(BlueprintCallable)
	static int32 CHAT_CHANNEL_TYPE_NONE() { return _CHAT_CHANNEL_TYPE_NONE; }

	// 世界频道
	static constexpr int32 _CHAT_CHANNEL_TYPE_WORLD = 1;
	UFUNCTION(BlueprintCallable)
	static int32 CHAT_CHANNEL_TYPE_WORLD() { return _CHAT_CHANNEL_TYPE_WORLD; }

	// 房间频道
	static constexpr int32 _CHAT_CHANNEL_TYPE_ROOM = 2;
	UFUNCTION(BlueprintCallable)
	static int32 CHAT_CHANNEL_TYPE_ROOM() { return _CHAT_CHANNEL_TYPE_ROOM; }

	// 好友频道
	static constexpr int32 _CHAT_CHANNEL_TYPE_FRIEND = 3;
	UFUNCTION(BlueprintCallable)
	static int32 CHAT_CHANNEL_TYPE_FRIEND() { return _CHAT_CHANNEL_TYPE_FRIEND; }

};
