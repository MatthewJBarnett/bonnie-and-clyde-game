using UnrealBuildTool;

public class BCUI : ModuleRules
{
	public BCUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "BCCore",
			"InputCore", "EnhancedInput", "UMG", "Slate", "SlateCore", "CommonUI", "CommonInput"
		});
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "ApplicationCore" });
	}
}
