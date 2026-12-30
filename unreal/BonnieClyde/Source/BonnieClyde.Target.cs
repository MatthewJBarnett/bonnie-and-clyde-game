using UnrealBuildTool;

public class BonnieClydeTarget : TargetRules
{
	public BonnieClydeTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new[] { "BCCore", "BCCharacter", "BCVehicles", "BCCombat", "BCWorldGen", "BCAI", "BCLaw", "BCEconomy", "BCMissions", "BCLife", "BCInteraction", "BCOnline", "BCUI", "BCAudio", "BCEnvironment", "BCMinigames", "BCSandbox" });
	}
}
