using UnrealBuildTool;

public class BCWorldGen : ModuleRules
{
	public BCWorldGen(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "PhysicsCore" });
		SetupIrisSupport(Target);
		if (Target.bBuildEditor)
		{
			// Only the map builder, inside WITH_EDITOR. The game itself needs neither module: landscape and water actors load by class.
			PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry", "Landscape", "MeshDescription", "StaticMeshDescription", "Water" });
		}
	}
}
