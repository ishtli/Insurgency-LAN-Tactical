param(
    [string]$BundleRoot=(Split-Path $PSScriptRoot -Parent),
    [string]$ServerRoot,
    [switch]$Interactive,
    [switch]$SkipServerDownload,
    [switch]$ValidateOnly
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'common.ps1')
$BundleRoot=[IO.Path]::GetFullPath($BundleRoot)
if(-not $ServerRoot){
    if($env:INSURGENCY_LAN_SERVER_ROOT){$ServerRoot=$env:INSURGENCY_LAN_SERVER_ROOT}
    elseif(Test-Path -LiteralPath (Join-Path $BundleRoot 'server-path.txt')){$ServerRoot=(Get-Content -LiteralPath (Join-Path $BundleRoot 'server-path.txt') -Raw).Trim();if(-not $ServerRoot){throw 'server-path.txt is empty; choose a server folder or remove the empty file'}}
    else{$ServerRoot=Join-Path $env:LOCALAPPDATA 'InsurgencyLAN\server'}
    if(-not [IO.Path]::IsPathRooted($ServerRoot)){$ServerRoot=Join-Path $BundleRoot $ServerRoot}
}
if($ServerRoot.IndexOfAny([char[]]"`r`n`0`"") -ge 0){throw 'Server folder contains an invalid character'}
$ServerRoot=[IO.Path]::GetFullPath($ServerRoot)
$driveRoot=[IO.Path]::GetPathRoot($ServerRoot)
if($ServerRoot.TrimEnd('\') -eq $driveRoot.TrimEnd('\') -or $ServerRoot -eq $BundleRoot -or $ServerRoot -eq $env:USERPROFILE -or $ServerRoot.StartsWith($env:WINDIR,[StringComparison]::OrdinalIgnoreCase)){throw 'Choose a dedicated server folder, not a drive root, Windows, user profile or launcher folder'}
if((Test-Path -LiteralPath $ServerRoot) -and ((Get-Item -LiteralPath $ServerRoot).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Server root must not be a link'}
$pluginFolder=Join-Path $BundleRoot 'server-plugins'
foreach($name in @('tactical_assist.smx','SuicideBomber.smx','gamedata\insurgency.games.txt')){if(-not (Test-Path -LiteralPath (Join-Path $pluginFolder $name))){throw "Incomplete release: server-plugins/$name missing. Download the Windows release ZIP, not GitHub Source code.zip."}}
$runtimes=@(
    @{Key='metamod';Marker='addons\metamod.vdf';Files=@('addons\metamod.vdf','addons\metamod\bin\server.dll','addons\metamod\bin\metamod.2.insurgency.dll')},
    @{Key='sourcemod';Marker='addons\sourcemod';Files=@('addons\metamod\sourcemod.vdf','addons\sourcemod\bin\sourcemod_mm.dll','addons\sourcemod\bin\sourcemod.2.insurgency.dll','addons\sourcemod\bin\sourcemod.logic.dll','addons\sourcemod\extensions\dhooks.ext.dll','addons\sourcemod\extensions\sdktools.ext.2.insurgency.dll','addons\sourcemod\extensions\sdkhooks.ext.2.insurgency.dll')}
)
function Assert-SetupFiles([string]$Root,[string[]]$Files){foreach($relative in $Files){$file=Join-Path $Root $relative;if(-not (Test-Path -LiteralPath $file -PathType Leaf) -or (Get-Item -LiteralPath $file).Length -eq 0){throw "Server prerequisite missing or empty: $relative"}}}
function Get-CheckpointMaps([string]$Root){
    $directory=Join-Path $Root 'insurgency\maps'
    if(-not (Test-Path -LiteralPath $directory -PathType Container)){throw 'Checkpoint maps are missing; finish the Valve server download'}
    $maps=@(Get-ChildItem -LiteralPath $directory -Filter '*_coop.bsp' -File|Where-Object {$_.BaseName -match '^[a-z0-9_]+$' -and $_.Length -gt 0}|Sort-Object BaseName|ForEach-Object {$_.BaseName+' checkpoint'})
    if(-not $maps.Count){throw 'No installed Checkpoint maps found; finish the Valve server download'}
    return $maps
}
if($ValidateOnly){
    Assert-SetupFiles $ServerRoot @('srcds.exe','insurgency\gameinfo.txt','insurgency\bin\server.dll')
    foreach($runtime in $runtimes){Assert-SetupFiles (Join-Path $ServerRoot 'insurgency') $runtime.Files}
    $null=Get-CheckpointMaps $ServerRoot
    Write-Output "PASS: release, Windows server, maps and required runtime files at $ServerRoot (read-only; gameplay not tested)"
    if(-not (Test-Path -LiteralPath (Join-Path $ServerRoot 'insurgency\addons\sourcemod\plugins\healthkit.smx') -PathType Leaf)){Write-Warning 'REQUIRED: Lua Health Kit is not installed. See docs/DEPENDENCIES.md; the launcher will block gameplay until it is ready.'}
    return
}
$running=@(Get-CimInstance Win32_Process -Filter "Name='srcds.exe' OR Name='srcds_x64.exe'"|Where-Object {$_.ExecutablePath -and [String]::Equals([IO.Path]::GetDirectoryName($_.ExecutablePath),$ServerRoot.TrimEnd('\'),[StringComparison]::OrdinalIgnoreCase)})
if($running.Count){throw 'This server is running. Exit its room before installation/update.'}
if($Interactive){
    Write-Host 'Insurgency LAN Tactical - first-time server setup / update'
    Write-Host "Server directory: $ServerRoot"
    Write-Host 'Downloads Valve dedicated-server files (several GB) plus official Metamod/SourceMod; Workshop content is installed separately through Steam.'
    if((Read-Host 'Continue? [y/N]') -notmatch '^[Yy]$'){Write-Output 'Setup cancelled. No files changed.';return}
}
$dependencies=Get-Content -LiteralPath (Join-Path $BundleRoot 'dependencies.json') -Raw|ConvertFrom-Json
$cache=Join-Path $env:LOCALAPPDATA 'InsurgencyLAN\downloads'
if(-not $SkipServerDownload){
    $archive=Get-VerifiedArchive $dependencies.steamcmd $cache
    $steamFolder=Join-Path $cache 'steamcmd'
    $steamcmd=Join-Path $steamFolder 'steamcmd.exe'
    if(-not (Test-Path -LiteralPath $steamcmd)){Expand-VerifiedArchive $archive $steamFolder}
    [IO.Directory]::CreateDirectory($ServerRoot)|Out-Null
    $steamLog=Join-Path $steamFolder 'logs\console_log.txt'
    for($attempt=1;$attempt -le 3;$attempt++){
        Write-Output "Valve server download / validation (attempt $attempt of 3). SteamCMD log: $steamLog"
        # A fresh anonymous app cache can return Missing configuration on its first
        # request. Refresh metadata, then retry without deleting downloaded data.
        & $steamcmd '+force_install_dir' $ServerRoot '+login' 'anonymous' '+app_info_update' '1' '+app_update' '237410' 'validate' '+quit'
        $steamExit=$LASTEXITCODE
        if($steamExit -eq 0){break}
        if(Test-Path -LiteralPath $steamLog){Get-Content -LiteralPath $steamLog -Tail 12|Write-Output}
        if($attempt -eq 3){throw "SteamCMD failed after 3 attempts (exit $steamExit). See $steamLog. No project plugins or launcher server path were changed."}
        Write-Warning "SteamCMD exit $steamExit; retrying in 3 seconds. Existing download progress is retained."
        Start-Sleep -Seconds 3
    }
    $manifest=Join-Path $ServerRoot 'steamapps\appmanifest_237410.acf'
    if(-not (Test-Path -LiteralPath $manifest) -or (Get-Content -LiteralPath $manifest -Raw) -notmatch '"StateFlags"\s+"4"'){throw 'SteamCMD returned without a fully installed app 237410 manifest; installation is not complete'}
}
Assert-SetupFiles $ServerRoot @('srcds.exe','insurgency\gameinfo.txt','insurgency\bin\server.dll')
$maps=@(Get-CheckpointMaps $ServerRoot)
$game=Join-Path $ServerRoot 'insurgency'
foreach($runtime in $runtimes){
    if(Test-Path -LiteralPath (Join-Path $game $runtime.Marker)){Assert-SetupFiles $game $runtime.Files;continue}
    $dependency=$dependencies.($runtime.Key)
    Write-Output ("Installing official "+$runtime.Key+" "+$dependency.version)
    $archive=Get-VerifiedArchive $dependency $cache
    Expand-VerifiedArchive $archive $game
    Assert-SetupFiles $game $runtime.Files
}
$target=Join-Path $game 'addons\sourcemod\plugins'
$data=Join-Path $game 'addons\sourcemod\gamedata'
$backups=Join-Path $ServerRoot 'launcher-backups'
foreach($dir in @($target,$data,$backups)){[IO.Directory]::CreateDirectory($dir)|Out-Null}
foreach($item in @(@{From='tactical_assist.smx';To=(Join-Path $target 'tactical_assist.smx')},@{From='SuicideBomber.smx';To=(Join-Path $target 'SuicideBomber.smx')},@{From='gamedata\insurgency.games.txt';To=(Join-Path $data 'insurgency.games.txt')})){
    $from=Join-Path $pluginFolder $item.From
    if(Test-Path -LiteralPath $item.To){
        if((Get-FileHash -LiteralPath $from).Hash -eq (Get-FileHash -LiteralPath $item.To).Hash){continue}
        $backup=Join-Path $backups ([IO.Path]::GetFileName($item.To)+'.'+[Guid]::NewGuid().ToString('N')+'.bak')
        Copy-Item -LiteralPath $item.To -Destination $backup
    }
    Copy-Item -LiteralPath $from -Destination $item.To
}
$cycle=Join-Path $game 'mapcycle_checkpoint.txt'
if(-not (Test-Path -LiteralPath $cycle)){
    [IO.File]::WriteAllLines($cycle,$maps,[Text.UTF8Encoding]::new($false))
}
[IO.File]::WriteAllText((Join-Path $BundleRoot 'server-path.txt'),$ServerRoot,[Text.UTF8Encoding]::new($false))
Write-Output "Server runtime setup complete: $ServerRoot"
if(-not (Test-Path -LiteralPath (Join-Path $target 'healthkit.smx') -PathType Leaf)){
    Write-Warning 'NOT READY TO PLAY: required Lua Health Kit is missing. It is not included in this release or downloaded by this installer.'
    Write-Output ("Install a compatible healthkit.smx in: "+$target)
    Write-Output ("Source and instructions: "+(Join-Path $BundleRoot 'docs\DEPENDENCIES.md'))
}else{Write-Output 'Medical plugin file found; confirm its compatibility in the launcher dependency list.'}
Write-Output 'Next: finish the four Workshop downloads, open InsurgencyLAN.exe and refresh dependencies. No game/server process was started.'
