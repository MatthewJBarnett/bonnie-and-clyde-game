using UnrealBuildTool;

public class BCOnline : ModuleRules
{
	public BCOnline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"ApplicationCore", "CoreOnline", "InputCore", "EngineSettings", "Json", "JsonUtilities", "Networking", "Sockets", "OnlineSubsystem", "OnlineSubsystemUtils"
		});
		// File-local helpers have short names.
		bUseUnity = false;
		SetupIrisSupport(Target);
	}
}
