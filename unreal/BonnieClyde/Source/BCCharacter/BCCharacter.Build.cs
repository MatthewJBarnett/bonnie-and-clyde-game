using UnrealBuildTool;

public class BCCharacter : ModuleRules
{
	public BCCharacter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "BCCore",
			"InputCore", "EnhancedInput", "DeveloperSettings", "AIModule"
		});
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"AnimationCore", "CoreOnline", "AnimGraphRuntime", "PhysicsCore", "NavigationSystem", "Json", "MotionWarping", "HairStrandsCore", "Slate", "SlateCore"
		});

		SetupIrisSupport(Target);

		// Motion matching sits in one file, BCMotionMatching.cpp. If its experimental headers changed, set this to false:
		// characters then use the built-in clip blending, and nothing else changes.
		bool bMotionMatching = true;
		if (bMotionMatching)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "PoseSearch", "BlendStack" });
		}
		PrivateDefinitions.Add("BC_MOTION_MATCHING=" + (bMotionMatching ? "1" : "0"));
	}
}
