using UnrealBuildTool;

public class BCCore : ModuleRules
{
	public BCCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "CoreOnline", "InputCore", "EnhancedInput", "GameplayTags", "NetCore", "PhysicsCore", "Json", "JsonUtilities" });
		PrivateDependencyModuleNames.AddRange(new[] { "RHI", "RenderCore", "ImageCore" });
		SetupIrisSupport(Target);
	}
}
