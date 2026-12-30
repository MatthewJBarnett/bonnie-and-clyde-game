using UnrealBuildTool;

public class BCVehicles : ModuleRules
{
	public BCVehicles(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupIrisSupport(Target);
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "BCCore",
			"AIModule", "ChaosVehicles", "ChaosVehiclesCore", "PhysicsCore", "DeveloperSettings"
		});
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "InputCore", "EnhancedInput", "Niagara", "Chaos" });
	}
}
