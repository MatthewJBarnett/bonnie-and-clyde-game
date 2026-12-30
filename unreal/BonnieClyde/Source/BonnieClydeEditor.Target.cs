using UnrealBuildTool;

public class BonnieClydeEditorTarget : TargetRules
{
	public BonnieClydeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new[] { "BCCore", "BCCharacter", "BCVehicles", "BCCombat", "BCWorldGen", "BCAI", "BCLaw", "BCEconomy", "BCMissions", "BCLife", "BCInteraction", "BCOnline", "BCUI", "BCAudio", "BCEnvironment", "BCMinigames", "BCSandbox", "BCEditor" });
	}
}
