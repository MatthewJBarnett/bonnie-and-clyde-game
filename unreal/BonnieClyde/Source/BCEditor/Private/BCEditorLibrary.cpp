#include "BCEditorLibrary.h"

#include "Engine/EngineTypes.h"
#include "MaterialExpressionIO.h"
#include "Materials/MaterialExpression.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

void UBCEditorLibrary::SetSurfaceType(UPhysicalMaterial* Material, int32 Surface)
{
	if (Material && Surface >= 0 && Surface < SurfaceType_Max)
	{
		Material->Modify();
		Material->SurfaceType = static_cast<EPhysicalSurface>(Surface);
		Material->MarkPackageDirty();
	}
}

bool UBCEditorLibrary::ConnectPins(UMaterialExpression* From, int32 Output, UMaterialExpression* To, int32 Input)
{
	if (!From || !To || Input < 0 || !From->GetOutputs().IsValidIndex(Output))
	{
		return false;
	}
	FExpressionInput* Pin = To->GetInput(Input);
	if (!Pin)
	{
		return false;
	}
	To->Modify();
	Pin->Connect(Output, From);
	return true;
}

TArray<FString> UBCEditorLibrary::GetInputPins(UMaterialExpression* Node)
{
	TArray<FString> Names;
	for (int32 Index = 0; Node && Index < 256 && Node->GetInput(Index); ++Index)
	{
		const FName Name = Node->GetInputName(Index);
		Names.Add(Name.IsNone() ? FString() : Name.ToString());
	}
	return Names;
}
