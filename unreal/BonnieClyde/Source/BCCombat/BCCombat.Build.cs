using UnrealBuildTool;

public class BCCombat : ModuleRules
{
	public BCCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "GameplayTags", "GameplayTasks", "GameplayAbilities", "NetCore", "BCCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "Json", "PhysicsCore", "Niagara", "GeometryCore", "GeometryFramework" });
		SetupIrisSupport(Target);
	}
}
