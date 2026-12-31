using UnrealBuildTool;

public class BCMissions : ModuleRules
{
	public BCMissions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "Json", "InputCore", "Slate", "SlateCore", "EnhancedInput", "CinematicCamera", "PhysicsCore", "ImageCore", "AudioMixer" });
		SetupIrisSupport(Target);
	}
}
