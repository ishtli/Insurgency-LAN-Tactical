param(
    [string]$BundleRoot=(Split-Path $PSScriptRoot -Parent),
    [string]$ServerRoot=(Join-Path $env:LOCALAPPDATA 'InsurgencyLAN\server'),
    [switch]$Interactive,
    [switch]$SkipServerDownload,
    [switch]$ValidateOnly
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'common.ps1')
$BundleRoot=[IO.Path]::GetFullPath($BundleRoot)
$ServerRoot=[IO.Path]::GetFullPath($ServerRoot)
$driveRoot=[IO.Path]::GetPathRoot($ServerRoot)
if($ServerRoot.TrimEnd('\') -eq $driveRoot.TrimEnd('\') -or $ServerRoot -eq $BundleRoot -or $ServerRoot -eq $env:USERPROFILE -or $ServerRoot.StartsWith($env:WINDIR,[StringComparison]::OrdinalIgnoreCase)){throw 'Choose a dedicated server folder, not a drive root, Windows, user profile or launcher folder'}
if((Test-Path -LiteralPath $ServerRoot) -and ((Get-Item -LiteralPath $ServerRoot).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Server root must not be a link'}
$pluginFolder=Join-Path $BundleRoot 'server-plugins'
foreach($name in @('tactical_assist.smx','SuicideBomber.smx','gamedata\insurgency.games.txt')){if(-not (Test-Path -LiteralPath (Join-Path $pluginFolder $name))){throw "Incomplete release: server-plugins/$name missing. Download the Windows release ZIP, not GitHub Source code.zip."}}
if($ValidateOnly){
    foreach($path in @('srcds.exe','insurgency\gameinfo.txt','insurgency\addons\metamod.vdf','insurgency\addons\sourcemod\bin')){if(-not (Test-Path -LiteralPath (Join-Path $ServerRoot $path))){throw "Server prerequisite missing: $path"}}
    Write-Output "PASS: release and existing server prerequisites at $ServerRoot (read-only)"
    return
}
$running=@(Get-CimInstance Win32_Process -Filter "Name='srcds.exe'"|Where-Object {$_.ExecutablePath -and [String]::Equals($_.ExecutablePath,(Join-Path $ServerRoot 'srcds.exe'),[StringComparison]::OrdinalIgnoreCase)})
if($running.Count){throw 'This server is running. Exit its room before installation/update.'}
if($Interactive){
    Write-Host 'Insurgency LAN Tactical 1.0.1 - first-time server setup'
    Write-Host "Server directory: $ServerRoot"
    Write-Host 'Downloads Valve dedicated-server files (several GB) plus official Metamod/SourceMod; Workshop content is installed separately through Steam.'
    if((Read-Host 'Continue? [y/N]') -notmatch '^[Yy]$'){return}
}
$dependencies=Get-Content -LiteralPath (Join-Path $BundleRoot 'dependencies.json') -Raw|ConvertFrom-Json
$cache=Join-Path $env:LOCALAPPDATA 'InsurgencyLAN\downloads'
if(-not $SkipServerDownload){
    $archive=Get-VerifiedArchive $dependencies.steamcmd $cache
    $steamFolder=Join-Path $cache 'steamcmd'
    $steamcmd=Join-Path $steamFolder 'steamcmd.exe'
    if(-not (Test-Path -LiteralPath $steamcmd)){Expand-VerifiedArchive $archive $steamFolder}
    [IO.Directory]::CreateDirectory($ServerRoot)|Out-Null
    & $steamcmd '+force_install_dir' $ServerRoot '+login' 'anonymous' '+app_update' '237410' 'validate' '+quit'
    if($LASTEXITCODE -ne 0){throw "SteamCMD exited with $LASTEXITCODE; retry after checking its output"}
}
if(-not (Test-Path -LiteralPath (Join-Path $ServerRoot 'srcds.exe'))){throw 'srcds.exe missing; install Steam app 237410 first'}
if(-not (Test-Path -LiteralPath (Join-Path $ServerRoot 'insurgency\gameinfo.txt'))){throw 'Dedicated-server insurgency/gameinfo.txt missing'}
$game=Join-Path $ServerRoot 'insurgency'
foreach($runtime in @(@{Key='metamod';Marker='addons\metamod.vdf'},@{Key='sourcemod';Marker='addons\sourcemod\bin'})){
    if(Test-Path -LiteralPath (Join-Path $game $runtime.Marker)){continue}
    $dependency=$dependencies.($runtime.Key)
    $archive=Get-VerifiedArchive $dependency $cache
    Expand-VerifiedArchive $archive $game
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
    $maps=@(Get-ChildItem -LiteralPath (Join-Path $game 'maps') -Filter '*_coop.bsp' -File|Where-Object BaseName -match '^[a-z0-9_]+$'|Sort-Object BaseName|ForEach-Object {$_.BaseName+' checkpoint'})
    if(-not $maps.Count){throw 'No installed Checkpoint maps found; finish the dedicated-server download'}
    [IO.File]::WriteAllLines($cycle,$maps,[Text.UTF8Encoding]::new($false))
}
[IO.File]::WriteAllText((Join-Path $BundleRoot 'server-path.txt'),$ServerRoot,[Text.UTF8Encoding]::new($false))
Write-Output 'Setup complete. Subscribe to the listed Workshop items, then open InsurgencyLAN.exe. No game/server process was started.'
