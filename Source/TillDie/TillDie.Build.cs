using UnrealBuildTool;

public class TillDie : ModuleRules
{
	public TillDie(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Slate",
			"SlateCore",
			"UMG",
			"Networking",
			"Sockets",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			"AudioMixer",
			"AudioCapture",
			"AudioCaptureCore",
			"AIModule",
			"ApplicationCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Json",
			"RenderCore",
			"RHI"
		});

		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			PrivateDependencyModuleNames.Add("AndroidPermission");
		}

		// Keep shipping builds lean for mobile.
		bUseUnity = true;
	}
}
