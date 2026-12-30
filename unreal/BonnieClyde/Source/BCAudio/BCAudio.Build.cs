using UnrealBuildTool;

public class BCAudio : ModuleRules
{
	public BCAudio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "EnhancedInput", "Json", "PhysicsCore" });
		SetupIrisSupport(Target);
	}
}
