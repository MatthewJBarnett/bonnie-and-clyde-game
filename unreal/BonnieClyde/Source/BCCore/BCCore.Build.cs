using UnrealBuildTool;

public class BCCore : ModuleRules
{
	public BCCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "Json", "JsonUtilities" });
	}
}
