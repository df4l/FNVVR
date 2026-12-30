# FNVVR with Vegas Shaders UNOFFICIAL

This is an experimental FNVVR build. Official Vegas Shaders support channels cannot be used for this version.
Report problems to the FNVVR fork. Do not sell the binaries.

1. Install xNVSE, LOD Flicker Fix and Vanilla Plus Terrain. The plugin exits the game if either required DLL is missing.
2. Disable other installations of New Vegas Reloaded, Vegas Shaders and VSDxvk. Back up dxvk.conf and Data/NVSE/Plugins/VegasShaders.toml before merging files.
3. Extract the combined archive beside FalloutNV.exe, keeping Data intact. Use FNVVR's d3d9.dll. Launch via xNVSE.
4. Check VegasShaders-Logs and d3d9.log. Test sun shadows, indoor lights, contact shading and terrain in both eyes. Press O for the shader settings.

Launcher actor settings are preserved. The separate shader profile controls world shadows, AO and materials.
The deferred renderer disables game MSAA for the session. TAA and upscalers are off to avoid sharing history across eyes.
PBR uses the material table and supports installed _rmaos maps. No replacement texture pack is included.
To disable the companion, disable Data/NVSE/Plugins/VegasShaders.dll.

Source from https://github.com/adeesababa/VegasShaders/tree/e2fedcb97ac6b27ef44bf034d2b0dad95d2146db
based on TESReloaded by Alessio Tamburini and contributors. See License.md and COPYING.txt.
The matching source artifact includes the modified tree and submodules. Build instructions and VR changes are in
.github/workflows/fnvvr.yml and tools/vegas_shaders.py in https://github.com/Danila228-vr/FNVVR.

## Stereo rendering

Use the paired FNVVR and VegasShaders binaries. The companion receives the eye and frame number from the VR shadow pass. Both eyes use the same outdoor sun atlas when the views match. An atlas change, camera cut, extra view or sun transition falls back to the normal pass. Lamp and character maps remain independent. Keep vrShareShadows off so FNVVR does not skip the companion's right-eye setup.

The half-resolution AO pass is under AmbientLight. Leave the separate AmbientOcclusion switch off. The effect uses spatial filtering and depth-aware upsampling. This profile reduces terrain parallax and relief shadow distances while retaining near-field materials.

Check the Vegas Shaders log for "FNVVR: stereo sun atlas reused" in direct sunlight. The VR log includes GPU timings. For a 72 Hz headset, the frame budget is 13.89 ms. Compare with the same save and headset resolution, especially at screen edges, doorways, in the scope and while turning.
