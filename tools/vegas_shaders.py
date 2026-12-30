"""Prepare the pinned Vegas Shaders Win32 companion and stage its VR profile."""
from pathlib import Path
import re
import shutil
import sys
import tomllib


def prepare(root):
    # The plugin also intercepts INI reads before FNVVR sees the settings.
    hook = root / "src/NewVegas/Hooks/Settings.cpp"
    lines = hook.read_text(encoding="utf-8").splitlines(keepends=True)
    keys = ("bDoCanopyShadowPass", "bDoActorShadows", "iActorShadowCountExt", "iActorShadowCountInt")
    for a, b in zip(keys[::2], keys[1::2]):
        line, = [s for s in lines if f'"{a}:Display"' in s and f'"{b}:Display"' in s]
        lines.remove(line)
    hook.write_text("".join(lines), encoding="utf-8")
    rc = root / "NewVegasReloaded/NewVegasReloaded.rc"
    text = rc.read_text(encoding="ascii")
    assert '"ProductName", "Vegas Shaders"' in text
    rc.write_text(text.replace('"ProductName", "Vegas Shaders"',
                               '"ProductName", "Vegas Shaders UNOFFICIAL FNVVR"'), encoding="ascii")


def profile(defaults):
    # Use spatial AO. Sharing temporal histories across alternating eye views
    # would reproject the left eye into the right. Keep VR in charge of the camera.
    keep = {"AmbientLight", "ShadowsExteriors", "ShadowsInteriors", "SunFar",
            "PBR", "Terrain", "Skin", "POM", "Grass", "Tonemapping"}
    changes = {}
    settings = tomllib.loads(defaults)
    for effect, groups in settings["_Shaders"].items():
        if "Enabled" in groups.get("Status", {}):
            changes[f"_Shaders.{effect}.Status.Enabled"] = effect in keep
    for group in ("AmbientOcclusion.Interiors", "AmbientOcclusion.Exteriors",
                  "ShadowsExteriors.Main", "ShadowsExteriors.TerrainShadows",
                  "ShadowsExteriors.ScreenSpace", "PBR.MaterialRules", "PBR.Rmaos"):
        changes[f"_Shaders.{group}.Enabled"] = True
    changes["_Shaders.Terrain.Main.UsePBR"] = True
    for group in ("TAA.FSR", "TAA.DLSS", "AmbientOcclusion.RT", "ShadowsExteriors.RT",
                  "ShadowsInteriors.RT", "PipboyFit.Main", "Footprints.Main"):
        changes[f"_Shaders.{group}.Enabled"] = False
    changes["_Main.FlyCam.Main.Enabled"] = False
    for key in ("Misc.AssetHelper", "Misc.DxvkSkipUnusedIcd", "Misc.DxvkAdapterNameFromPrefs",
                "Misc.DxvkDescriptorHeapOff", "Performance.GpuDrivenWorld",
                "Performance.GpuDrivenWorldTwoPass", "Performance.NvrDxvkPasses",
                "Quality.DeferredFirstPerson", "Quality.DeferredFirstPersonLive"):
        changes["_Main.Main." + key] = False

    # AmbientLight provides half-size horizon AO with depth-aware upsampling.
    # Standalone AO stays off to avoid applying occlusion twice.
    for key in ("Temporal", "ComputeGI", "LowScaleFullRes"):
        changes["_Shaders.AmbientLight.Main." + key] = False
    changes["_Main.Main.ReducedQuality.ParallaxLite"] = True
    changes.update({
        "_Shaders.AmbientLight.Main.NormalSmoothing": 8,
        "_Shaders.AmbientLight.Main.OcclusionStrength": 1.65,
        "_Shaders.PBR.Main.SpecularDistance": 4200.0,
        "_Shaders.POM.Main.ShadowsMaxDistance": 1024.0,
        "_Shaders.Terrain.Parallax.MaxDistance": 3072,
        "_Shaders.Terrain.Parallax.ShadowsMaxDistance": 1024.0,
    })

    section = ""
    result = []
    for line in defaults.splitlines():
        if line.startswith("["):
            section = line[1:line.index("]")]
        key = section + "." + line.partition("=")[0].strip()
        if key in changes:
            line, count = re.subn(r"(?<==)(\s*)(true|false|[0-9]+(?:\.[0-9]+)?)\b",
                                  lambda m: m[1] + str(changes[key]).lower(), line, count=1)
            assert count == 1, key
        result.append(line)
    output = "\n".join(result) + "\n"
    parsed = tomllib.loads(output)
    for key, value in changes.items():
        actual = parsed
        for part in key.split("."):
            actual = actual[part]
        assert type(actual) is type(value) and actual == value, key
    for name in keep:
        assert parsed["_Shaders"][name]["Status"]["Enabled"]
    return output


def stage(root, out):
    data = out / "Data"
    plugins = data / "NVSE/Plugins"
    plugins.mkdir(parents=True, exist_ok=True)
    resource = root / "resource"
    shutil.copy2(root / "NewVegasReloaded/Release/VegasShaders.dll", plugins)
    for suffix in ("defaults.toml", "maxquality.toml", "materials.txt"):
        shutil.copy2(resource / ("VegasShaders." + suffix), plugins)
    config = profile((resource / "VegasShaders.defaults.toml").read_text(encoding="utf-8-sig"))
    (plugins / "VegasShaders.toml").write_text(config, encoding="utf-8")
    shaders = data / "Shaders/VegasShaders"
    for folder in ("Effects", "Shaders"):
        shutil.copytree(root / "src/hlsl/NewVegas" / folder, shaders / folder)
    shutil.copytree(resource / "Textures", data / "Textures")
    for name in ("AmbientOcclusion", "ShadowsExteriors", "ShadowsInteriors"):
        assert (shaders / "Effects" / (name + ".fx.hlsl")).is_file()
    docs = out / "FNVVR-VegasShaders"
    docs.mkdir(exist_ok=True)
    for name in ("COPYING.txt", "License.md"):
        shutil.copy2(root / name, docs)
    shutil.copy2(Path(__file__).with_name("VegasShaders.md"), docs)


if __name__ == "__main__":
    if sys.argv[1] == "prepare":
        prepare(Path(sys.argv[2]))
    elif sys.argv[1] == "stage":
        stage(Path(sys.argv[2]), Path(sys.argv[3]))
    else:
        sys.exit("expected prepare or stage")
