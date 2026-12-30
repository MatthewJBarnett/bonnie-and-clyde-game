using UnrealBuildTool;

public class BCVehicles : ModuleRules
{
	public BCVehicles(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "BCCore" });
	}
}
