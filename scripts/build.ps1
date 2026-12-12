param([string]$SourceModScripting,[switch]$SelfTest,[string]$OutputDirectory)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'common.ps1')
$output=if($OutputDirectory){[IO.Path]::GetFullPath($OutputDirectory)}else{Join-Path $repo 'artifacts\build'}
$cache=Join-Path $repo 'artifacts\upstream'
[IO.Directory]::CreateDirectory((Join-Path $output 'server-plugins\gamedata'))|Out-Null
if(-not $SourceModScripting){
    $dependencies=Get-Content -LiteralPath (Join-Path $repo 'dependencies.json') -Raw|ConvertFrom-Json
    $archive=Get-VerifiedArchive $dependencies.sourcemod $cache
    $sdk=Join-Path $repo 'artifacts\sourcemod-sdk'
    if(-not (Test-Path -LiteralPath (Join-Path $sdk 'addons\sourcemod\scripting\spcomp.exe'))){Expand-VerifiedArchive $archive $sdk}
    $SourceModScripting=Join-Path $sdk 'addons\sourcemod\scripting'
}
$compiler=Join-Path $SourceModScripting 'spcomp.exe'
$includes=Join-Path $SourceModScripting 'include'
if(-not (Test-Path -LiteralPath $compiler)){throw 'SourceMod scripting folder must contain spcomp.exe and include/'}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe'
if(-not (Test-Path -LiteralPath $csc)){throw '.NET Framework 4.x C# compiler was not found on this Windows installation'}
$launcher=Join-Path $output 'InsurgencyLAN.exe'
$sources=@(Get-ChildItem -LiteralPath (Join-Path $repo 'src\launcher') -Filter '*.cs' -File|Sort-Object Name|ForEach-Object FullName)
$manifest=Join-Path $repo 'src\launcher\launcher.manifest'
& $csc /nologo /target:winexe /platform:anycpu /main:Launcher ('/win32manifest:'+$manifest) ('/resource:'+(Join-Path $repo 'src\launcher\LauncherEnglish.json')+',LauncherEnglish.json') ('/resource:'+(Join-Path $repo 'dependencies.json')+',Dependencies.json') ('/out:'+$launcher) /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll @sources
if($LASTEXITCODE -ne 0){throw 'C# compilation failed'}
$pluginRoot=Join-Path $repo 'src\plugin'
$relativeIncludes=Get-CompilerRelativePath $pluginRoot $includes
Push-Location $pluginRoot
try{& $compiler 'tactical_assist.sp' ('-i'+$relativeIncludes) '-i.' ('-o'+(Join-Path $output 'server-plugins\tactical_assist.smx'));if($LASTEXITCODE -ne 0){throw 'Tactical plugin compilation failed'}}finally{Pop-Location}
$vendorRoot=Join-Path $repo 'vendor\suicide-bomber'
$relativeIncludes=Get-CompilerRelativePath $vendorRoot $includes
Push-Location $vendorRoot
try{& $compiler 'SuicideBomber.sp' ('-i'+$relativeIncludes) ('-o'+(Join-Path $output 'server-plugins\SuicideBomber.smx'));if($LASTEXITCODE -ne 0){throw 'SuicideBomber compilation failed'}}finally{Pop-Location}
Copy-Item -LiteralPath (Join-Path $repo 'gamedata\insurgency.games.txt') -Destination (Join-Path $output 'server-plugins\gamedata\insurgency.games.txt')
Invoke-LauncherCommand $launcher '--seed-public-presets' (Join-Path $output 'presets')
$legacyFactory=Join-Path $output 'presets\preset-AAA9C91EF513D933A123211F.json'
if(Test-Path -LiteralPath $legacyFactory){
    $legacy=Get-Content -LiteralPath $legacyFactory -Raw|ConvertFrom-Json
    if($legacy.Name -eq '35ABMAIN' -and $legacy.Enemies -eq 15 -and $legacy.Difficulty -eq 6 -and $legacy.FriendlyBots -eq 0){Remove-Item -LiteralPath $legacyFactory}
}
if($SelfTest){
    $testRun=Join-Path $repo ('artifacts\test-results\'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'-'+[Guid]::NewGuid().ToString('N').Substring(0,8))
    Invoke-LauncherCommand $launcher '--self-test' $testRun
    $life=Join-Path $repo 'artifacts\LifeBudgetChecks.exe'
    & $csc /nologo ('/out:'+$life) (Join-Path $repo 'tests\LifeBudgetChecks.cs')
    if($LASTEXITCODE -ne 0){throw 'Life-budget test build failed'}
    & $life $pluginRoot (Join-Path $testRun 'life-budget.txt')
    if($LASTEXITCODE -ne 0){throw 'Life-budget checks failed'}
    $balance=Join-Path $repo 'artifacts\AiBalanceChecks.exe'
    & $csc /nologo ('/out:'+$balance) (Join-Path $repo 'tests\AiBalanceChecks.cs')
    if($LASTEXITCODE -ne 0){throw 'AI balance test build failed'}
    & $balance $pluginRoot (Join-Path $testRun 'ai-balance.txt')
    if($LASTEXITCODE -ne 0){throw 'AI balance checks failed'}
    $production=Join-Path $repo 'artifacts\ProductionPluginChecks.exe'
    & $csc /nologo /r:System.IO.Compression.dll ('/out:'+$production) (Join-Path $repo 'tests\ProductionPluginChecks.cs')
    if($LASTEXITCODE -ne 0){throw 'Production plugin check build failed'}
    & $production (Join-Path $output 'server-plugins\tactical_assist.smx')
    if($LASTEXITCODE -ne 0){throw 'Production plugin contains stale/test paths or lacks required features'}
    Write-Output "Self-test results: $testRun"
}
Write-Output "Build complete: $output"
