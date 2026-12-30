using UnrealBuildTool;

/** Test map and stand-in character, for trying things before the real ones are ready. No other module may depend on this one. */
public class BCSandbox : ModuleRules
{
	public BCSandbox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "EnhancedInput", "BCCharacter", "BCVehicles", "BCAI", "AIModule", "GameplayTags", "NetCore", "RenderCore", "RHI", "ChaosVehicles" });
	}
}
