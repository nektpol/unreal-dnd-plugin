param(
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$Package,
    [Parameter(Mandatory)][string]$OutputRoot,
    [switch]$FullSuite
)

$ErrorActionPreference = 'Stop'
$packageDirectory = (Resolve-Path -LiteralPath $Package).Path
$descriptorPath = Join-Path $packageDirectory 'Dnd5e.uplugin'
$descriptor = Get-Content -LiteralPath $descriptorPath -Raw | ConvertFrom-Json
if (-not $descriptor.Installed) { throw 'Expected an installed Dnd5e package.' }

$requiredFiles = @(
    'README.MD', 'LICENSE', 'Resources/Icon128.png', 'docs/distribution.md',
    'Binaries/Win64/UnrealEditor-Dnd5e.dll',
    'Binaries/Win64/UnrealEditor-Dnd5eJson.dll',
    'Binaries/Win64/UnrealEditor-Dnd5eEditor.dll'
)
foreach ($relativePath in $requiredFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $packageDirectory $relativePath) -PathType Leaf)) {
        throw "Missing package file $relativePath"
    }
}

$packageFiles = Get-ChildItem -LiteralPath $packageDirectory -Recurse -File -Force
$packagePaths = @($packageFiles | ForEach-Object { $_.FullName.Substring($packageDirectory.Length + 1).Replace('\', '/') })
$unexpected = @($packagePaths | Where-Object {
    $_ -notmatch '^(Dnd5e\.uplugin$|README\.MD$|LICENSE$|Binaries/|Intermediate/|Source/|Resources/Icon128\.png$|Config/FilterPlugin\.ini$|docs/[^/]+\.md$)' -or
    $_ -match '(?:^|/)(?:Saved|DerivedDataCache|LocalDatasets|\.git)(?:/|$)|\.(?:json|uasset|umap|pak|ucas|utoc|webp|jpe?g|gif|ogg|mp3|wav)$'
})
if ($unexpected.Count) { throw "Unexpected package entries: $($unexpected -join ', ')" }
foreach ($configuration in @('Development', 'Shipping')) {
    foreach ($module in @('Dnd5e', 'Dnd5eJson')) {
        $relativeManifestPaths = @($packagePaths -match "/UnrealGame/$configuration/$module/$module\.precompiled$")
        if ($relativeManifestPaths.Count -ne 1) {
            throw "Expected one precompiled runtime manifest for $module ($configuration)."
        }

        $manifestPath = Join-Path $packageDirectory $relativeManifestPaths[0]
        $manifestDirectory = Split-Path -LiteralPath $manifestPath
        $outputs = (Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json).OutputFiles
        if (-not $outputs.Count) { throw "No build products listed in $manifestPath" }
        foreach ($output in $outputs) {
            $outputPath = [IO.Path]::GetFullPath((Join-Path $manifestDirectory $output))
            if (-not $outputPath.StartsWith($packageDirectory + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) -or
                -not (Test-Path -LiteralPath $outputPath -PathType Leaf)) {
                throw "Missing or nonportable build product $output in $manifestPath"
            }
        }
    }
}

$run = New-Item -ItemType Directory -Path (Join-Path $OutputRoot ('Install-' + [guid]::NewGuid().ToString('N')))
$runPath = $run.FullName
$packagePaths | Sort-Object | Set-Content -LiteralPath (Join-Path $runPath 'package-manifest.txt')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'ReleaseSmoke.uproject') -Destination $runPath
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Source') -Destination $runPath -Recurse
$pluginsDirectory = New-Item -ItemType Directory -Path (Join-Path $runPath 'Plugins')
Copy-Item -LiteralPath $packageDirectory -Destination (Join-Path $pluginsDirectory.FullName 'Dnd5e') -Recurse

$engine = (Resolve-Path -LiteralPath $EngineRoot).Path
$project = Join-Path $runPath 'ReleaseSmoke.uproject'
$build = Join-Path $engine 'Engine/Build/BatchFiles/Build.bat'
$buildLog = Join-Path $runPath 'build.log'
Write-Output "Building clean install in $runPath"
& $build ReleaseSmokeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE > $buildLog 2>&1
if ($LASTEXITCODE -ne 0) { throw "Consumer build failed. See $buildLog" }

$editor = Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$testPrefix = if ($FullSuite) { 'Dnd5e' } else { 'Dnd5e.Distribution.Install.NativeAndCompiledBlueprint' }
$testLog = Join-Path $runPath 'automation.log'
$report = Join-Path $runPath 'Report'
$process = Start-Process -FilePath $editor -WindowStyle Hidden -PassThru -Wait -ArgumentList @(
    "`"$project`"", '-Unattended', '-NullRHI', '-NoSound', '-NoSplash',
    "`"-ExecCmds=Automation RunTests $testPrefix`"", '"-TestExit=Automation Test Queue Empty"',
    "`"-abslog=$testLog`"", "`"-ReportExportPath=$report`""
)
if ($process.ExitCode -ne 0) { throw "Automation exited with $($process.ExitCode). See $testLog" }

$results = Get-Content -LiteralPath (Join-Path $report 'index.json') -Raw | ConvertFrom-Json
$smoke = $results.tests | Where-Object fullTestPath -eq 'Dnd5e.Distribution.Install.NativeAndCompiledBlueprint'
if ($smoke.state -ne 'Success' -or $results.failed -ne 0 -or $results.inProcess -ne 0 -or $results.notRun -ne 0) {
    throw "Automation did not complete successfully. See $report"
}
Write-Output "Package checks and clean-install automation passed. See $runPath"
