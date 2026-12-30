using UnrealBuildTool;

public class BCEnvironment : ModuleRules
{
	public BCEnvironment(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "DeveloperSettings", "NetCore", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "PhysicsCore", "MeshDescription", "StaticMeshDescription" });
		SetupIrisSupport(Target);
	}
}
