using UnrealBuildTool;

public class BCEconomy : ModuleRules
{
	public BCEconomy(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "JsonUtilities" });
		SetupIrisSupport(Target);
	}
}
