using UnrealBuildTool;

public class BCLife : ModuleRules
{
	public BCLife(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupIrisSupport(Target);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "NavigationSystem", "Slate", "SlateCore" });
	}
}
