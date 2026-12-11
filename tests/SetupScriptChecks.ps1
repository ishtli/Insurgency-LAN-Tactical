param([Parameter(Mandatory=$true)][string]$OutputDirectory,[string]$BuildDirectory)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$work=Join-Path ([IO.Path]::GetFullPath($OutputDirectory)) 'installer checks & spaces'
[IO.Directory]::CreateDirectory($work)|Out-Null
$bundle=Join-Path $work 'bundle'
[IO.Directory]::CreateDirectory((Join-Path $bundle 'scripts'))|Out-Null
Copy-Item -LiteralPath (Join-Path $repo 'SetupServer.cmd') -Destination $bundle
foreach($name in @('common.ps1','setup-server.ps1')){Copy-Item -LiteralPath (Join-Path $repo ('scripts\'+$name)) -Destination (Join-Path $bundle 'scripts')}
Copy-Item -LiteralPath (Join-Path $repo 'dependencies.json') -Destination $bundle
$built=if($BuildDirectory){[IO.Path]::GetFullPath($BuildDirectory)}else{Join-Path $repo 'artifacts\build'}
Copy-Item -LiteralPath (Join-Path $built 'server-plugins') -Destination $bundle -Recurse
$results=New-Object 'Collections.Generic.List[string]'
function Check([bool]$Condition,[string]$Message){if(-not $Condition){throw $Message}}
function Run-Cmd([string]$Name,[string]$Arguments,[string]$InputText){
    $start=New-Object Diagnostics.ProcessStartInfo
    $start.FileName=$env:ComSpec
    $start.Arguments='/d /s /c ""'+(Join-Path $bundle 'SetupServer.cmd')+'" '+$Arguments+'"'
    $start.WorkingDirectory=$bundle
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true
    $start.RedirectStandardInput=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
    $start.EnvironmentVariables['LOCALAPPDATA']=Join-Path $work 'local data'
    $start.EnvironmentVariables.Remove('INSURGENCY_LAN_SERVER_ROOT')
    # Reproduce a pwsh -> cmd -> powershell chain without changing host settings.
    $start.EnvironmentVariables['PSModulePath']=(Join-Path $env:ProgramFiles 'PowerShell\7\Modules')+';'+$env:PSModulePath
    # .NET Framework's redirected stdin inherits Console.InputEncoding. On
    # UTF-8 CI hosts that can prepend a BOM to "y", unlike actual keyboard input.
    $inputEncoding=[Console]::InputEncoding
    try{
        if($inputEncoding.CodePage -eq 65001){[Console]::InputEncoding=New-Object Text.UTF8Encoding $false}
        $process=[Diagnostics.Process]::Start($start)
    }finally{[Console]::InputEncoding=$inputEncoding}
    $stdout=$process.StandardOutput.ReadToEndAsync();$stderr=$process.StandardError.ReadToEndAsync()
    $process.StandardInput.Write($InputText);$process.StandardInput.Close()
    if(-not $process.WaitForExit(30000)){$process.Kill();throw "Installer test timed out: $Name"}
    $output=$stdout.Result+"`r`n"+$stderr.Result
    [IO.File]::WriteAllText((Join-Path $work ($Name+'.txt')),$output,[Text.UTF8Encoding]::new($false))
    return @{Exit=$process.ExitCode;Output=$output}
}
$cancel=Run-Cmd 'cancel' '' "n`r`n"
Check ($cancel.Exit -eq 0 -and $cancel.Output.Contains('Setup cancelled')) 'CMD cancellation failed'
Check (-not (Test-Path -LiteralPath (Join-Path $work 'local data\InsurgencyLAN'))) 'Cancelled setup changed server/cache files'
$results.Add('PASS: real CMD cancellation, path with spaces and ampersand, inherited PowerShell 7 module path')

$plugin=Join-Path $bundle 'server-plugins\tactical_assist.smx'
Move-Item -LiteralPath $plugin -Destination ($plugin+'.held')
try{$missing=Run-Cmd 'missing-release-plugin' '' "`r`n"}finally{Move-Item -LiteralPath ($plugin+'.held') -Destination $plugin}
Check ($missing.Exit -ne 0 -and $missing.Output.Contains('Incomplete release')) 'CMD swallowed the installation failure exit code'
$results.Add('PASS: incomplete release fails before downloading; CMD preserves nonzero exit code after pause')

# These are inert file-layout fixtures, not executable game binaries. No game,
# SteamCMD or network download is started by these regression checks.
$server=Join-Path $bundle 'existing server'
$files=@('srcds.exe','insurgency\gameinfo.txt','insurgency\bin\server.dll','insurgency\maps\contact_coop.bsp','insurgency\addons\metamod.vdf','insurgency\addons\metamod\bin\server.dll','insurgency\addons\metamod\bin\metamod.2.insurgency.dll','insurgency\addons\metamod\sourcemod.vdf','insurgency\addons\sourcemod\bin\sourcemod_mm.dll','insurgency\addons\sourcemod\bin\sourcemod.2.insurgency.dll','insurgency\addons\sourcemod\bin\sourcemod.logic.dll','insurgency\addons\sourcemod\extensions\dhooks.ext.dll','insurgency\addons\sourcemod\extensions\sdktools.ext.2.insurgency.dll','insurgency\addons\sourcemod\extensions\sdkhooks.ext.2.insurgency.dll')
foreach($file in $files){$path=Join-Path $server $file;[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))|Out-Null;[IO.File]::WriteAllText($path,'inert installer fixture')}
[IO.File]::WriteAllText((Join-Path $bundle 'server-path.txt'),'existing server')
$before=@(Get-ChildItem -LiteralPath $server -Recurse -File|Sort-Object FullName|ForEach-Object {$_.FullName+' '+(Get-FileHash -LiteralPath $_.FullName).Hash}) -join "`n"
$validation=Run-Cmd 'readonly-validation' '-ValidateOnly' "`r`n"
Check ($validation.Exit -eq 0 -and $validation.Output.Contains('read-only; gameplay not tested')) 'Read-only file-layout validation failed'
Check (-not $validation.Output.Contains('Lua Health Kit') -and -not $validation.Output.Contains('NOT READY TO PLAY')) 'Removed medical dependency still blocks setup validation'
$after=@(Get-ChildItem -LiteralPath $server -Recurse -File|Sort-Object FullName|ForEach-Object {$_.FullName+' '+(Get-FileHash -LiteralPath $_.FullName).Hash}) -join "`n"
Check ($before -ceq $after) 'ValidateOnly mutated server files'
Check ([IO.File]::ReadAllText((Join-Path $bundle 'server-path.txt')) -ceq 'existing server') 'ValidateOnly changed the selected server path'
$results.Add('PASS: relative server-path selection, read-only file/hash preservation, no retired medical dependency warning')

$dhooks=Join-Path $server 'insurgency\addons\sourcemod\extensions\dhooks.ext.dll'
Move-Item -LiteralPath $dhooks -Destination ($dhooks+'.held')
try{$partial=Run-Cmd 'partial-runtime' '-ValidateOnly' "`r`n"}finally{Move-Item -LiteralPath ($dhooks+'.held') -Destination $dhooks}
Check ($partial.Exit -ne 0 -and $partial.Output.Contains('dhooks.ext.dll')) 'Partial SourceMod runtime was accepted'
$results.Add('PASS: a SourceMod directory alone is insufficient; missing DHooks is rejected')

$install=Run-Cmd 'offline-deploy' '-SkipServerDownload' "y`r`n"
Check ($install.Exit -eq 0 -and $install.Output.Contains('Server runtime setup complete:') -and -not $install.Output.Contains('NOT READY TO PLAY') -and -not $install.Output.Contains('healthkit')) ("Offline runtime deployment failed or requires the retired medical dependency (exit $($install.Exit))`r`n"+$install.Output)
Check ([IO.File]::ReadAllText((Join-Path $bundle 'server-path.txt')) -ceq $server) 'Installer changed to another server folder'
Check ((Get-FileHash -LiteralPath $plugin).Hash -eq (Get-FileHash -LiteralPath (Join-Path $server 'insurgency\addons\sourcemod\plugins\tactical_assist.smx')).Hash) 'Project plugin was not copied intact'
Check ([IO.File]::ReadAllText((Join-Path $server 'insurgency\mapcycle_checkpoint.txt')).Trim() -eq 'contact_coop checkpoint') 'Checkpoint-only map cycle was not generated'
$results.Add('PASS: offline deployment uses the selected folder, preserves plugin bytes and creates Checkpoint-only maps without requiring a medical plugin')
[IO.File]::WriteAllLines((Join-Path $OutputDirectory 'installer.txt'),$results,[Text.UTF8Encoding]::new($false))
$results|Write-Output
