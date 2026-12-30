using UnrealBuildTool;

public class BCLaw : ModuleRules
{
	public BCLaw(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json" });
		SetupIrisSupport(Target);
	}
}
