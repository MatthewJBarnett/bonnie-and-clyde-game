using UnrealBuildTool;

public class BCInteraction : ModuleRules
{
	public BCInteraction(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "EnhancedInput", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "Json" });
		SetupIrisSupport(Target);
	}
}
