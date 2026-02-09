#pragma once
#include <google/protobuf/message.h>
#include "Containers/Map.h"
#include "Templates/SubclassOf.h"
#include "BaseProtobufMsgObject.h"
#include "ProtoWrapperCache.generated.h"

UCLASS()
class NEONGAME_API UProtoWrapperCache : public UObject 
{
	GENERATED_BODY()
public:
	virtual ~UProtoWrapperCache() override
	{
		m_cacheMap.Reset();
	}
	
	void SetOuterObject(UObject* Object)
	{
		OuterObject = Object;
	}

	UBaseProtobufMsgObject* GetOrCreate(google::protobuf::Message* ProtobufMessage, const TSubclassOf<UBaseProtobufMsgObject>& ClassType)
	{
		const uint64 Key = reinterpret_cast<uint64>(ProtobufMessage);
		if (auto* CacheObj = m_cacheMap.Find(Key))
		{
			return *CacheObj;
		}
		UBaseProtobufMsgObject* NewObj = NewObject<UBaseProtobufMsgObject>(OuterObject, ClassType);
		m_cacheMap.Add(Key, NewObj);

		return NewObj;
	}

	void DeleteCache(google::protobuf::Message* ProtobufMessage)
	{
		uintptr_t Key = reinterpret_cast<uintptr_t>(ProtobufMessage);
		m_cacheMap.Remove(Key);
	}

private:
	UPROPERTY(Transient)
	TMap<uint64, TObjectPtr<UBaseProtobufMsgObject>> m_cacheMap;
	
	UObject* OuterObject = nullptr;
};
