using UnrealBuildTool;

public class BCWorldGen : ModuleRules
{
	public BCWorldGen(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "BCCore" });
	}
}
