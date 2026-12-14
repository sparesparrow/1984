using UnrealBuildTool;

public class Project1984 : ModuleRules
{
    public Project1984(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "HeadMountedDisplay",
            "UMG",
            "Slate",
            "SlateCore",
            "AIModule",
            "NavigationSystem"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "OpenXRHMD",
            "OpenXRHandTracking"
        });

        // Android headset vendor: XR_TARGET=pico builds against the PICO OpenXR plugin,
        // anything else (default) keeps the Meta XR plugin. See scripts/switch-xr-target.py.
        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            string xrTarget = System.Environment.GetEnvironmentVariable("XR_TARGET") ?? "quest";
            if (xrTarget.ToLowerInvariant() == "pico")
            {
                PublicDefinitions.Add("XR_TARGET_PICO=1");
            }
            else
            {
                PublicDefinitions.Add("XR_TARGET_PICO=0");
                PrivateDependencyModuleNames.Add("MetaXR");
            }
        }
    }
}
