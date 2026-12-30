using UnrealBuildTool;

public class BCMinigames : ModuleRules
{
	public BCMinigames(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupIrisSupport(Target);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "AudioMixer", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "Slate", "SlateCore", "Json", "JsonUtilities", "RenderCore", "RHI", "ImageCore", "ImageWrapper" });
	}
}
