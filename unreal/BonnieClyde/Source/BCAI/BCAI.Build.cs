using UnrealBuildTool;

public class BCAI : ModuleRules
{
	public BCAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupIrisSupport(Target);
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "DeveloperSettings", "BCCore",
			"AIModule", "GameplayTasks", "NavigationSystem", "MassCore", "MassEntity",
			"StateTreeModule", "GameplayStateTreeModule", "SmartObjectsModule"
		});
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"Json", "ZoneGraph"
		});
		SetupIrisSupport(Target);
		if (Target.bBuildEditor)
		{
			// Only the State Tree builder, inside WITH_EDITOR.
			PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry", "StateTreeEditorModule", "PropertyBindingUtils" });
		}
	}
}
