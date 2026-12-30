using UnrealBuildTool;

public class BonnieClydeServerTarget : TargetRules
{
	public BonnieClydeServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new[] { "BCCore", "BCCharacter", "BCVehicles", "BCCombat", "BCWorldGen", "BCAI", "BCLaw", "BCEconomy", "BCMissions", "BCLife", "BCInteraction", "BCOnline", "BCUI", "BCAudio", "BCEnvironment", "BCMinigames", "BCSandbox" });
	}
}
