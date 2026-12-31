#include "BCEditorLibrary.h"

#include "AssetCompilingManager.h"
#include "Engine/EngineTypes.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "MaterialExpressionIO.h"
#include "Materials/MaterialExpression.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectIterator.h"

namespace
{
	TArray<FString> WritePackages(const TArray<UPackage*>& Packages)
	{
		TArray<FString> Failed;
		if (Packages.IsEmpty())
		{
			return Failed;
		}
		// Pictures and models are made ready in the background. Asked one by one, each would be waited for alone.
		FAssetCompilingManager::Get().FinishAllCompilation();
		for (UPackage* Package : Packages)
		{
			const FString Name = Package->GetName();
			UObject* Asset = Package->FindAssetInPackage();
			FString File;
			if (!Asset || Asset->IsA<UWorld>() || !FPackageName::TryConvertLongPackageNameToFilename(Name, File, FPackageName::GetAssetPackageExtension()))
			{
				Failed.Add(Name);
				continue;
			}
			Package->FullyLoad();
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
			// The editor's own way of saving renders thumbnails; this one, which it uses underneath, does not.
			FSavePackageArgs Arguments;
			Arguments.TopLevelFlags = RF_Public | RF_Standalone;
			Arguments.SaveFlags = SAVE_NoError;
			if (UPackage::SavePackage(Package, Asset, *File, Arguments))
			{
				Package->SetDirtyFlag(false);
			}
			else
			{
				Failed.Add(Name);
			}
		}
		return Failed;
	}
}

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

FLinearColor UBCEditorLibrary::GetAverageColor(UTexture2D* Texture)
{
	FImage Image;
	if (!Texture || !Texture->Source.IsValid() || !Texture->Source.GetMipImage(Image, 0))
	{
		return FLinearColor(0.05f, 0.05f, 0.05f);
	}
	Image.ChangeFormat(ERawImageFormat::RGBA32F, EGammaSpace::Linear);
	const TArrayView64<const FLinearColor> Pixels = Image.AsRGBA32F();
	double Red = 0.0, Green = 0.0, Blue = 0.0;
	int64 Count = 0;
	// Every 37th pixel is plenty for a mean, and not a divisor of any picture's width.
	for (int64 Index = 0; Index < Pixels.Num(); Index += 37)
	{
		const FLinearColor& Pixel = Pixels[Index];
		if (Pixel.R + Pixel.G + Pixel.B > 0.003f)
		{
			Red += Pixel.R;
			Green += Pixel.G;
			Blue += Pixel.B;
			++Count;
		}
	}
	const double Scale = Count > 0 ? 1.0 / Count : 0.0;
	return FLinearColor(static_cast<float>(Red * Scale), static_cast<float>(Green * Scale), static_cast<float>(Blue * Scale));
}

TArray<FString> UBCEditorLibrary::SaveQuietly(const TArray<UObject*>& Assets)
{
	TArray<UPackage*> Packages;
	for (const UObject* Asset : Assets)
	{
		if (IsValid(Asset))
		{
			Packages.AddUnique(Asset->GetOutermost());
		}
	}
	return WritePackages(Packages);
}

TArray<FString> UBCEditorLibrary::SaveChanged(const FString& Folder)
{
	TArray<UPackage*> Packages;
	const FString Start = Folder / FString();
	for (TObjectIterator<UPackage> It; It; ++It)
	{
		UPackage* Package = *It;
		const FString Name = Package->GetName();
		if (Name.StartsWith(Start) && !Package->HasAnyPackageFlags(PKG_CompiledIn | PKG_PlayInEditor) && Package->FindAssetInPackage() && (Package->IsDirty() || !FPackageName::DoesPackageExist(Name)))
		{
			Packages.Add(Package);
		}
	}
	return WritePackages(Packages);
}
