# FNVVR with Vegas Shaders UNOFFICIAL

This is an experimental FNVVR build. Official Vegas Shaders support channels cannot be used for this version.
Report problems to the FNVVR fork. Do not sell the binaries.

1. Install xNVSE, LOD Flicker Fix and Vanilla Plus Terrain. The plugin exits the game if either required DLL is missing.
2. Disable other installations of New Vegas Reloaded, Vegas Shaders and VSDxvk. Back up dxvk.conf and Data/NVSE/Plugins/VegasShaders.toml before merging files.
3. Extract the combined archive beside FalloutNV.exe, keeping Data intact. Use FNVVR's d3d9.dll. Launch via xNVSE.
4. Check VegasShaders-Logs and d3d9.log. Test sun shadows, indoor lights, contact shading and terrain in both eyes.

## Matching runtime

Update both the root d3d9.dll and Data/NVSE/Plugins/VegasShaders.dll from the same package. Keep dxvk.conf. The VR runtime exports FNVVR_D3D9_Runtime_v1. The companion uses D3D9 shader passes through FNVVR and leaves ID3D9NvrExt features off. It does not load a second runtime from VSDxvk. Look for "FNVVR: D3D9 shader passes" in the VegasShaders log.

## Launcher controls

Set Shadows in FalloutNVLauncher and save before starting the game via xNVSE. Restart the game after changing the launcher settings. The plugin reads Display in Fallout.ini and then FalloutPrefs.ini at startup. No in-game menu is required.

- bDrawShadows switches world shadows and ambient occlusion together. The original actor limits stay with the game.
- iShadowMapResolution sets the edge in pixels of each sun cascade, lamp cube face, character map and per-eye AO buffer. A 1024 setting gives four 1024-square cascades packed into a 2048-square atlas. The headset resolution is independent.
- iShadowFilter selects regular PCF at zero and smooth PCF above zero.
- Missing keys or resolutions outside 128 through 2048 keep the corresponding defaults. AO follows shadow resolution because the launcher has no separate AO setting.

Look for "FNVVR launcher" and "AmbientLight: prep" in the Vegas Shaders log to check the selected and allocated sizes.

The deferred renderer disables game MSAA for the session. TAA and upscalers are off to avoid sharing history across eyes.
PBR uses the material table and supports installed _rmaos maps. No replacement texture pack is included.
To disable the companion, disable Data/NVSE/Plugins/VegasShaders.dll.

Source from https://github.com/adeesababa/VegasShaders/tree/e2fedcb97ac6b27ef44bf034d2b0dad95d2146db
based on TESReloaded by Alessio Tamburini and contributors. See License.md and COPYING.txt.
The matching source artifact includes the modified tree and submodules. Build instructions and VR changes are in
.github/workflows/fnvvr.yml and tools/vegas_shaders.py in https://github.com/Danila228-vr/FNVVR.

## Stereo rendering

Use the paired FNVVR and VegasShaders binaries. The companion receives the eye and frame number from the VR shadow pass. Both eyes use the same outdoor sun atlas when the views match. An atlas change, camera cut, extra view or sun transition falls back to the normal pass. Lamp and character maps remain independent. Keep vrShareShadows off so FNVVR does not skip the companion's right-eye setup.

The launcher-sized AO pass is under AmbientLight. Leave the separate AmbientOcclusion switch off. The effect uses spatial filtering and depth-aware upsampling. This profile reduces terrain parallax and relief shadow distances while retaining near-field materials.

Check the Vegas Shaders log for "FNVVR: stereo sun atlas reused" in direct sunlight. The VR log includes GPU timings. For a 72 Hz headset, the frame budget is 13.89 ms. Compare with the same save and headset resolution, especially at screen edges, doorways, in the scope and while turning.

## GPU memory

With the matching AmbientLight shader, spatial AO feeds the filtered visibility directly to the depth-aware upsample. Look for "FNVVR: spatial AO, no history pass" in the plugin log. Temporal mode, diagnostic views, RT or an older shader cache can trigger the original history path. The four history targets use 32 bytes per AO pixel in total, so a 1024-square buffer avoids 32 MiB before allocator overhead.

Lamp shadow cubes are allocated when a light first needs its slot. A 1024-square R32F cube uses 24 MiB for six faces. Savings vary with the lights encountered during play. The resolution and number of shadow-casting lights are unchanged.

## Depth-aware AO in stereo

For uncropped spatial AO at or below eye resolution the vertical filter stores visibility, split depth and a first-person mask in one RGBA16F texture. The upsample reuses these values for each of its four neighbours. The plugin logs "spatial AO with packed depth and view-model mask" when selected. The regular path remains available for other rendering modes and older shader caches. Check thin edges, weapon silhouettes and close corners in each eye.
