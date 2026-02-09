#include "NeonMapComponent.h"

#include "Engine/Texture2D.h"
#include "Rendering/Texture2DResource.h"
	
#include "datatype.h"
#include <vector>

#include "Compression/OodleDataCompression.h"

UNeonMapComponent::UNeonMapComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
	
	FogLayerResolution = 1024;
	SourceBuffer = nullptr;
	ExploredCells.Owner = this;
}

void UNeonMapComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonMapComponent,TaskSubjectDatas);
	DOREPLIFETIME(UNeonMapComponent,ExploredCells);
}

void UNeonMapComponent::InitInternalBuffers()
{
	CleanupInternalBuffers();
	check(FMath::IsPowerOfTwo(FogLayerResolution));
	
	SourceBufferLength = FogLayerResolution * FogLayerResolution * sizeof(uint8);
	SourceBuffer = new uint8[FogLayerResolution * FogLayerResolution];
	FMemory::Memset(SourceBuffer, 0, SourceBufferLength);
	
	if (GetOwnerRole() != ROLE_Authority)
	{
		SourceUpdateRegion = FUpdateTextureRegion2D(0, 0, 0, 0, FogLayerResolution, FogLayerResolution);
		SourceTexture = UTexture2D::CreateTransient(FogLayerResolution, FogLayerResolution, EPixelFormat::PF_G8);
		SourceTexture->CompressionSettings = TextureCompressionSettings::TC_Grayscale;
		SourceTexture->SRGB = false;
		SourceTexture->Filter = TextureFilter::TF_Nearest;
		SourceTexture->AddressX = TextureAddress::TA_Clamp;
		SourceTexture->AddressY = TextureAddress::TA_Clamp;
		SourceTexture->UpdateResource();	
	}
}

void UNeonMapComponent::CleanupInternalBuffers()
{
	if (SourceTexture)
	{
		SourceTexture = nullptr;
	}
	
	if (SourceBuffer)
	{
		delete [] SourceBuffer;
		SourceBuffer = nullptr;
	}
}

void UNeonMapComponent::UpdateTextureFromBuffer(UTexture2D* DestinationTexture, uint8* SrcBuffer, int32 SrcBufferLength, FUpdateTextureRegion2D& UpdateTextureRegion)
{
	struct FTextureData
	{
		FTexture2DResource* Texture2DResource;
		FUpdateTextureRegion2D* Region;
		uint32 SrcPitch;
		uint8* SrcData;
	};

	// Copy original data fro GPU
	uint8* Buffer = new uint8[SrcBufferLength];
	FMemory::Memcpy(Buffer, SrcBuffer, SrcBufferLength);
	
	FTextureData* TextureData = new FTextureData();
	TextureData->Texture2DResource = static_cast<FTexture2DResource*>(DestinationTexture->GetResource());
	TextureData->SrcPitch = UpdateTextureRegion.Width;
	TextureData->SrcData = Buffer;
	TextureData->Region = &UpdateTextureRegion;

	ENQUEUE_RENDER_COMMAND(UpdateTexture)
	(
		[TextureData](FRHICommandListImmediate& RHICmdList)
		{
			int32 CurrentFirstMip = TextureData->Texture2DResource->GetCurrentFirstMip();
			if (CurrentFirstMip <= 0)
			{
				RHIUpdateTexture2D(
					TextureData->Texture2DResource->GetTexture2DRHI(),
					0 - CurrentFirstMip,
					*TextureData->Region,
					TextureData->SrcPitch,
					TextureData->SrcData);
			}
			delete[] TextureData->SrcData;
			delete TextureData;
		});
}

void UNeonMapComponent::BeginPlay()
{
	Super::BeginPlay();
	InitInternalBuffers();
	
	// UpdateGridCount = 0;
}

void UNeonMapComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	CleanupInternalBuffers();

	TaskSubjectDatas.Items.Empty();
	TaskSubjectDatas.MarkArrayDirty();
	
	ExploredCells.Items.Empty();
	ExploredCells.MarkArrayDirty();
}

void UNeonMapComponent::UpdateLayer(float DeltaSeconds)
{
	if (GetOwnerRole() == ROLE_Authority) 
	{
		UpdateAgents(DeltaSeconds);
		
		for (int i = 0; i < UpdateCellCountOnce; ++i)
		{
			if (UpdatedIndexes.IsEmpty())
			{
				break;
			}
			
			auto CellIndex = UpdatedIndexes.PopFrontValue();
			auto NewEntry = ExploredCells.Items.Emplace_GetRef(CellIndex);
			ExploredCells.MarkItemDirty(NewEntry);
			// UpdateGridCount--;
		}
	}else
	{
		UpdateBuffers(DeltaSeconds);
	}
}

void UNeonMapComponent::DrawVisionCircle(const FVector2D& Center, int32 Radius)
{
	int32 RadiusError = -Radius;
	int32 X = FMath::Min(Radius, FogLayerResolution);  //这样写死，导致策划配置在某些情况下不生效
	int32 Y = 0;

	while (X >= Y)
	{
		int lastY = Y;

		RadiusError += Y;
		++Y;
		RadiusError += Y;

		Plot4Points(Center, X, lastY);

		if (RadiusError >= 0)
		{
			if (X != lastY)
				Plot4Points(Center, lastY, X);

			RadiusError -= X;
			--X;
			RadiusError -= X;
		}
	}
}

bool UNeonMapComponent::IsGridExplored(int32 CellIndex)
{
	if (SourceBuffer == nullptr || CellIndex < 0 || CellIndex >= SourceBufferLength) return false;
	return  SourceBuffer[CellIndex] != 0;
}

void UNeonMapComponent::SetGridExplored(int32 CellIndex)
{
	if (SourceBuffer == nullptr || CellIndex < 0 || CellIndex >= SourceBufferLength) return;

	// SourceBuffer[CellIndex] = 0xFF;
	NewExploredCells.Add(CellIndex);
}

void UNeonMapComponent::Plot4Points(const FVector2D& Center, int32 X, int32 Y)
{
	DrawHorizontalLine(Center.X - X, Center.Y + Y, Center.X + X);
	if (Y != 0)
	{
		DrawHorizontalLine(Center.X - X, Center.Y - Y, Center.X + X);
	}
}

void UNeonMapComponent::DrawHorizontalLine(int32 x0, int32 y0, int32 x1)
{
	if (y0 < 0 || y0 >= FogLayerResolution || x0 > FogLayerResolution || x1 < 0) return;
	
	int32 x0opt = FMath::Max(x0, 0);
	int32 x1opt = FMath::Clamp(x1, x0opt, FogLayerResolution - 1);
	
	int32 beg = y0 * FogLayerResolution + x0opt;
	for (int i = 0; i < x1opt - x0opt + 1; i++)
	{
		if (SourceBuffer[beg + i] == 0)
		{
			// UpdateGridCount++;
			UpdatedIndexes.Add(beg + i);
		}
	}
	
	FMemory::Memset(&SourceBuffer[y0 * FogLayerResolution + x0opt], 0xFF, x1opt - x0opt + 1);
}

void UNeonMapComponent::UpdateBuffers(float DeltaSeconds)
{
	if (SourceBuffer)
	{
		int FinishedCount = 0;
		for (auto CellIndex : NewExploredCells)
		{
			SourceBuffer[CellIndex] = FMath::Min(SourceBuffer[CellIndex] + DeltaSeconds * (1/ExploreTime) * 0xFF, 0xFF);
			if (SourceBuffer[CellIndex] == 0xFF)
			{
				FinishedCount++;
			}
		}
		if (FinishedCount > 0)
		{
			NewExploredCells.PopFront(FinishedCount);
		}
	}
	
	if (SourceTexture)
	{
		UpdateTextureFromBuffer(SourceTexture, SourceBuffer, SourceBufferLength, SourceUpdateRegion);
	}
}

TMap<FGuid, FNeonMapTaskSubjectData> UNeonMapComponent::GetMapTaskSubjectDatas()
{
	TMap<FGuid, FNeonMapTaskSubjectData> Result;
	for (const auto& Pair : TaskSubjectDatas.Items)
	{
		Result.Add(Pair.TaskGuid, Pair);
	}
	return Result;
}

ENeonMapSubjectState UNeonMapComponent::GetMapTaskSubjectStateByGuid(FGuid TaskGuid)
{
	ENeonMapSubjectState Data = ENeonMapSubjectState::Hidden;
	for (const auto& Pair : TaskSubjectDatas.Items)
	{
		if (Pair.TaskGuid == TaskGuid)
		{
			Data = Pair.State;
		}
	}
	return Data;
}


void UNeonMapComponent::MarkTaskSubjectDataDirtyInternal(const int32& Index)
{
	TaskSubjectDatas.MarkTaskSubjectDataDirty(Index);
}

void UNeonMapComponent::MarkTaskSubjectArrayDirtyInternal()
{
	TaskSubjectDatas.MarkTaskSubjectDataListDirty();
}

void UNeonMapComponent::MarkExploredCellDirtyInternal(const int32& Index)
{
	ExploredCells.MarkExploredCellDirty(Index);
}

void UNeonMapComponent::MarkTaskExploredCellArrayDirtyInternal()
{
	ExploredCells.MarkExploredCellListDirty();
}

