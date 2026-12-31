using UnrealBuildTool;

public class BonnieClydeEditorTarget : TargetRules
{
	public BonnieClydeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		// The order of 5.8, which 5.9 knows too: with Latest, 5.9 drops includes that other headers used to bring along.
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new[] { "BCCore", "BCCharacter", "BCVehicles", "BCCombat", "BCWorldGen", "BCAI", "BCLaw", "BCEconomy", "BCMissions", "BCLife", "BCInteraction", "BCOnline", "BCUI", "BCAudio", "BCEnvironment", "BCMinigames", "BCSandbox", "BCEditor" });
	}
}
