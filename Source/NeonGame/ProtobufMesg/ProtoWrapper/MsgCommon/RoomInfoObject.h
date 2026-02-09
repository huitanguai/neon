// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"


#include "RoomInfoObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API URoomInfoObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    URoomInfoObject();
    virtual ~URoomInfoObject() = default;

    // 设置底层Protobuf消息对象
    void SetProtobufMessage(PBMsg::RoomInfo* Msg);
	// 获取RoomId字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetRoomId() const;

	// 设置RoomId字段的值
	UFUNCTION(BlueprintCallable)
	void SetRoomId(int64 Value);

	// 获取RoomName字段的值
	UFUNCTION(BlueprintCallable)
	FString GetRoomName() const;

	// 设置RoomName字段的值
	UFUNCTION(BlueprintCallable)
	void SetRoomName(const FString& Value);

	// 获取Difficulty字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetDifficulty() const;

	// 设置Difficulty字段的值
	UFUNCTION(BlueprintCallable)
	void SetDifficulty(int32 Value);

	// 获取Status字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetStatus() const;

	// 设置Status字段的值
	UFUNCTION(BlueprintCallable)
	void SetStatus(int32 Value);

	// 获取CurMembers字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetCurMembers() const;

	// 设置CurMembers字段的值
	UFUNCTION(BlueprintCallable)
	void SetCurMembers(int32 Value);

	// 获取MaxMembers字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMaxMembers() const;

	// 设置MaxMembers字段的值
	UFUNCTION(BlueprintCallable)
	void SetMaxMembers(int32 Value);

	// 获取MapId字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetMapId() const;

	// 设置MapId字段的值
	UFUNCTION(BlueprintCallable)
	void SetMapId(int32 Value);

	// 获取Password字段的值
	UFUNCTION(BlueprintCallable)
	FString GetPassword() const;

	// 设置Password字段的值
	UFUNCTION(BlueprintCallable)
	void SetPassword(const FString& Value);

	// 获取OwnerPlayerId字段的值
	UFUNCTION(BlueprintCallable)
	int64 GetOwnerPlayerId() const;

	// 设置OwnerPlayerId字段的值
	UFUNCTION(BlueprintCallable)
	void SetOwnerPlayerId(int64 Value);

	// 获取DSIP字段的值
	UFUNCTION(BlueprintCallable)
	FString GetDSIP() const;

	// 设置DSIP字段的值
	UFUNCTION(BlueprintCallable)
	void SetDSIP(const FString& Value);

	// 获取DSPort字段的值
	UFUNCTION(BlueprintCallable)
	int32 GetDSPort() const;

	// 设置DSPort字段的值
	UFUNCTION(BlueprintCallable)
	void SetDSPort(int32 Value);

	// 获取DownloadLink字段的值
	UFUNCTION(BlueprintCallable)
	FString GetDownloadLink() const;

	// 设置DownloadLink字段的值
	UFUNCTION(BlueprintCallable)
	void SetDownloadLink(const FString& Value);

	// 获取MapName字段的值
	UFUNCTION(BlueprintCallable)
	FString GetMapName() const;

	// 设置MapName字段的值
	UFUNCTION(BlueprintCallable)
	void SetMapName(const FString& Value);

	// 获取CustomMap字段的值
	UFUNCTION(BlueprintCallable)
	FString GetCustomMap() const;

	// 设置CustomMap字段的值
	UFUNCTION(BlueprintCallable)
	void SetCustomMap(const FString& Value);


    // 从已有的子结构对象拷贝创建独立对象
	UFUNCTION(BlueprintCallable)
	static URoomInfoObject* CreateFrom(URoomInfoObject* Source, UObject* Outer = nullptr);

	// 将当前对象数据导出到目标对象
	UFUNCTION(BlueprintCallable)
	bool ExportTo(URoomInfoObject* Dest) const;
		
	virtual PBMsg::RoomInfo* GetProtobufMessage() override { return Message; }

	virtual void BeginDestroy() override;

private:
    // 底层Protobuf消息指针
    PBMsg::RoomInfo* Message;
    
    // 是否为独立对象
	bool IsStandaloneObject = false;
};
