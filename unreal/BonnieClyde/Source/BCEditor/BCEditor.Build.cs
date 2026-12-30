using UnrealBuildTool;

public class BCEditor : ModuleRules
{
	public BCEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "BCCore", "UnrealEd", "AssetTools", "BCWorldGen" });
	}
}
