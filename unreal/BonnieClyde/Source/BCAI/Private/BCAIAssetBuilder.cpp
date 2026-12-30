#include "BCAIAssetBuilder.h"

#include "BCAITypes.h"
#include "BCStateTreeNodes.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/StateTreeComponentSchema.h"
#include "Misc/PackageName.h"
#include "StateTree.h"
#include "StateTreeCompiler.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeState.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

static bool BuildTree(const FString& Folder, EBCAIRole Role, FString& OutPath)
{
	const FString Name = UBCBrainComponent::GetTreeName(Role);
	OutPath = Folder / Name;
	UPackage* Package = CreatePackage(*OutPath);
	Package->FullyLoad();
	UStateTree* Tree = FindObject<UStateTree>(Package, *Name);
	const bool bNew = Tree == nullptr;
	if (bNew)
	{
		Tree = NewObject<UStateTree>(Package, *Name, RF_Public | RF_Standalone);
	}

	UStateTreeEditorData* Data = NewObject<UStateTreeEditorData>(Tree, NAME_None, RF_Transactional);
	Tree->EditorData = Data;
	Data->Schema = NewObject<UStateTreeComponentSchema>(Data);

	UStateTreeState& Root = Data->AddRootState();
	Root.SelectionBehavior = EStateTreeStateSelectionBehavior::TrySelectChildrenInOrder;
	// The brain sends this whenever the first true fact changes; the tree then looks through its states from the top.
	Root.AddTransition(EStateTreeTransitionTrigger::OnEvent, BCAITags::Rethink, EStateTreeTransitionType::GotoState, &Root);

	for (const FBCDecisionRow& Row : UBCBrainComponent::GetTable(Role))
	{
		const FString FactName = StaticEnum<EBCFact>()->GetNameStringByValue(static_cast<int64>(Row.Fact));
		const FString BehaviorName = StaticEnum<EBCAIBehavior>()->GetNameStringByValue(static_cast<int64>(Row.Behavior));
		UStateTreeState& State = Root.AddChildState(FName(*(Row.Fact == EBCFact::Always ? BehaviorName : BehaviorName + TEXT(" if ") + FactName)));
		if (Row.Fact != EBCFact::Always)
		{
			State.AddEnterCondition<FBCFactCondition>().GetInstanceData().Fact = Row.Fact;
		}
		State.AddTask<FBCBehaviorTask>().GetInstanceData().Behavior = Row.Behavior;
	}

	FStateTreeCompilerLog Log;
	FStateTreeCompiler Compiler(Log);
	const bool bCompiled = Compiler.Compile(*Tree);
	Log.DumpToLog(LogBCAI);
	if (!bCompiled)
	{
		return false;
	}
	if (bNew)
	{
		FAssetRegistryModule::AssetCreated(Tree);
	}
	Package->MarkPackageDirty();
	FSavePackageArgs Arguments;
	Arguments.TopLevelFlags = RF_Public | RF_Standalone;
	const FString File = FPackageName::LongPackageNameToFilename(OutPath, FPackageName::GetAssetPackageExtension());
	return UPackage::SavePackage(Package, Tree, *File, Arguments);
}
#endif

TArray<FString> UBCAIAssetBuilder::BuildStateTrees(const FString& Folder)
{
	TArray<FString> Built;
#if WITH_EDITOR
	for (const EBCAIRole Role : {EBCAIRole::Civilian, EBCAIRole::Clerk, EBCAIRole::Guard, EBCAIRole::Police, EBCAIRole::Gunman, EBCAIRole::Companion})
	{
		FString Path;
		if (BuildTree(Folder, Role, Path))
		{
			Built.Add(Path);
		}
		else
		{
			UE_LOG(LogBCAI, Error, TEXT("Could not build the State Tree %s. The same rules still run in code."), *Path);
		}
	}
#endif
	return Built;
}
