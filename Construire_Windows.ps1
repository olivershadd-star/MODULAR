$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake est introuvable. Installer CMake et les outils C++ de Visual Studio, puis relancer.'
}
$commit = '51a8a6d7aeae7326956d747737ccf1575e61e209' # JUCE 8.0.6
$deps = Join-Path $PSScriptRoot '.deps'
$juce = Join-Path $deps ('JUCE-' + $commit)
if (-not (Test-Path (Join-Path $juce 'CMakeLists.txt'))) {
    New-Item -ItemType Directory -Force -Path $deps | Out-Null
    $archive = Join-Path $deps 'JUCE_8_0_6.zip'
    Write-Host 'Telechargement des sources officielles JUCE 8.0.6...'
    Invoke-WebRequest -Uri ('https://github.com/juce-framework/JUCE/archive/' + $commit + '.zip') -OutFile $archive
    Expand-Archive -Path $archive -DestinationPath $deps -Force
}
cmake -S . -B build-win -A x64 -DANKS_BUILD_PLUGIN=ON "-DANKS_JUCE_PATH=$juce"
if ($LASTEXITCODE -ne 0) { throw 'Configuration echouee. Verifier Visual Studio C++ et le SDK Windows.' }
cmake --build build-win --config Release --parallel 2 --target test_control_lot4 test_variants test_live_pair test_post_rack test_sampler_transitions test_control_suite test_master test_kinetakt_loops test_kinetakt_sequence test_kinetakt_ui test_drawing_curve test_mixer test_factory_bank test_bounce test_loop_sync bench_performance test_performance test_light_modules test_morph_source bench_catalog test_tone test_simple_sequence test_granular_v2 test_native_latency test_fm_input_v2 test_stereo_source test_surge test_generators test_control_math test_lightweight_modules test_life_modules test_engine_life test_kick_module test_chassis_sources test_osc_types test_module_refinement test_voice_budget test_six_slots test_core test_bypass_clicks test_realtime bench_audio bench_modules bench_granular_v2 test_fm test_creative test_effects test_rack test_audio_io test_plugin test_mplus
if ($LASTEXITCODE -ne 0) { throw 'Compilation echouee.' }
ctest --test-dir build-win -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Les tests ont echoue.' }
cmake --build build-win --config Release --parallel 2 --target Modular_VST3 Modular_Standalone
if ($LASTEXITCODE -ne 0) { throw 'Compilation des produits echouee.' }
& (Join-Path $PSScriptRoot 'build-win/Release/bench_audio.exe') --full | Out-File -Encoding utf8 (Join-Path $PSScriptRoot 'build-win/performance.csv')
if ($LASTEXITCODE -ne 0) { throw 'Le banc audio a echoue.' }
& (Join-Path $PSScriptRoot 'build-win/Release/bench_modules.exe') | Out-File -Encoding utf8 (Join-Path $PSScriptRoot 'build-win/performance-modules.csv')
if ($LASTEXITCODE -ne 0) { throw 'Le banc des modules a echoue.' }
$plugin = Get-ChildItem -Path 'build-win/Modular_artefacts/Release/VST3' -Directory -Filter '*.vst3' | Select-Object -First 1
if (-not $plugin) { throw 'Compilation terminee mais dossier VST3 introuvable.' }
Write-Host ('VST3 cree : ' + $plugin.FullName)
Write-Host 'Le script ne copie rien dans les dossiers Ableton ou systeme.'

$previewApp = Get-ChildItem -Path 'build-win/test_plugin_artefacts/Release' -Filter '*.exe' | Select-Object -First 1
& $previewApp.FullName --export-presets (Join-Path $PSScriptRoot 'build-win/Presets')
if ($LASTEXITCODE -ne 0) { throw 'Export de la banque atelier echoue.' }
& $previewApp.FullName --preview-arranger (Join-Path $PSScriptRoot 'build-win/Modular-preview-arranger.png')
if ($LASTEXITCODE -ne 0) { throw 'Apercu arrangeur echoue.' }
& $previewApp.FullName --preview-variants (Join-Path $PSScriptRoot 'build-win/Modular-preview-variants.png')
if ($LASTEXITCODE -ne 0) { throw 'Apercu des variantes echoue.' }
& $previewApp.FullName --preview-controls (Join-Path $PSScriptRoot 'build-win/Modular-preview-controls.png')
if ($LASTEXITCODE -ne 0) { throw 'Verification interface controles lot 4 echouee.' }
& $previewApp.FullName --preview-live-a (Join-Path $PSScriptRoot 'build-win/Modular-preview-live-a.png')
if ($LASTEXITCODE -ne 0) { throw 'Verification interface Live A echouee.' }
& $previewApp.FullName --preview-live-b (Join-Path $PSScriptRoot 'build-win/Modular-preview-live-b.png')
if ($LASTEXITCODE -ne 0) { throw 'Verification interface Live B echouee.' }
& $previewApp.FullName --bench-live | Tee-Object -FilePath 'build-win/performance-live-pair.csv'
if ($LASTEXITCODE -ne 0) { throw 'Mesure des deux racks Live echouee.' }
& $previewApp.FullName --preview-post (Join-Path $PSScriptRoot 'build-win/Modular-preview-post-rack.png')
if ($LASTEXITCODE -ne 0) { throw 'Verification rack aval echouee.' }
$env:ANKS_UI_MIXER = '1'
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview-mixer.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification mixage echouee.' }
Remove-Item Env:ANKS_UI_MIXER
$env:ANKS_UI_SUITE = '1'
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview-suite.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification Suite echouee.' }
Remove-Item Env:ANKS_UI_SUITE
$env:ANKS_UI_PRESETS = '1'
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview-presets.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification browser echouee.' }
Remove-Item Env:ANKS_UI_PRESETS
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification interface echouee.' }
$env:ANKS_UI_MINIMUM = '1'
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview-minimum.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification taille minimum echouee.' }
Remove-Item Env:ANKS_UI_PREVIEW
Remove-Item Env:ANKS_UI_MINIMUM

$toneApp = Get-ChildItem -Path 'build-win/test_tone_artefacts/Release' -Filter '*.exe' | Select-Object -First 1
& $toneApp.FullName --bench | Tee-Object -FilePath 'build-win/performance-tone.csv'
if ($LASTEXITCODE -ne 0) { throw 'Banc TONE en echec.' }

$env:ANKS_UI_MORPH = '1'
$env:ANKS_UI_PREVIEW = Join-Path $PSScriptRoot 'build-win/Modular-preview-morph.png'
& $previewApp.FullName
if ($LASTEXITCODE -ne 0) { throw 'Verification interface morphing echouee.' }
Remove-Item Env:ANKS_UI_MORPH
Remove-Item Env:ANKS_UI_PREVIEW

& (Join-Path $PSScriptRoot 'build-win/Release/bench_catalog.exe') | Out-File -Encoding utf8 (Join-Path $PSScriptRoot 'build-win/performance-catalog.csv')
if ($LASTEXITCODE -ne 0) { throw 'Mesure du catalogue en echec.' }
$referenceCPU = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name
$referenceSystem = (Get-CimInstance Win32_OperatingSystem).Caption
@{cpu=$referenceCPU;system=$referenceSystem;logical_cpus=$env:NUMBER_OF_PROCESSORS} | ConvertTo-Json | Set-Content -Encoding utf8 'build-win/reference-machine.json'
& (Join-Path $PSScriptRoot 'build-win/Release/bench_performance.exe') | Out-File -Encoding utf8 'build-win/performance-workspace.csv'
if ($LASTEXITCODE -ne 0) { throw 'Banc performance workspace en echec.' }
python tools/build_manual.py --csv build-win/performance-catalog.csv --metadata build-win/reference-machine.json --fx-csv build-win/performance-workspace.csv --output build-win/Mode_emploi.html
if ($LASTEXITCODE -ne 0) { throw 'Generation du mode emploi en echec.' }

Write-Host 'MODULAR_REFERENCE_JSON_START'
Get-Content 'build-win/reference-machine.json'
Write-Host 'MODULAR_REFERENCE_JSON_END'
Write-Host 'MODULAR_CATALOG_CSV_START'
Get-Content 'build-win/performance-catalog.csv'
Write-Host 'MODULAR_CATALOG_CSV_END'
