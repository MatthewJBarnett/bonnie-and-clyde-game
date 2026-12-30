using UnrealBuildTool;

public class BCMissions : ModuleRules
{
	public BCMissions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "InputCore", "EnhancedInput", "CinematicCamera", "PhysicsCore" });
		SetupIrisSupport(Target);
	}
}
