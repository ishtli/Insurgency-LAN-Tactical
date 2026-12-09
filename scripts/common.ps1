$ErrorActionPreference = 'Stop'
function Get-CompilerRelativePath {
    param([string]$Base,[string]$Path)
    $baseUri=[Uri]([IO.Path]::GetFullPath($Base).TrimEnd('\')+'\')
    $pathUri=[Uri]([IO.Path]::GetFullPath($Path).TrimEnd('\')+'\')
    return [Uri]::UnescapeDataString($baseUri.MakeRelativeUri($pathUri).ToString()).Replace('/','\')
}
function Get-VerifiedArchive {
    param([Parameter(Mandatory=$true)]$Dependency,[Parameter(Mandatory=$true)][string]$CacheDirectory)
    [IO.Directory]::CreateDirectory($CacheDirectory) | Out-Null
    $leaf=[IO.Path]::GetFileName(([Uri]$Dependency.url).AbsolutePath)
    $path=Join-Path $CacheDirectory $leaf
    if(-not (Test-Path -LiteralPath $path)){
        $temporary=$path+'.download'
        [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
        Invoke-WebRequest -UseBasicParsing -Uri $Dependency.url -OutFile $temporary
        if((Get-FileHash -LiteralPath $temporary -Algorithm SHA256).Hash -ne $Dependency.sha256){throw "Download SHA256 mismatch: $leaf"}
        Move-Item -LiteralPath $temporary -Destination $path
    }
    if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $Dependency.sha256){throw "Cached SHA256 mismatch: $leaf"}
    return $path
}
function Expand-VerifiedArchive {
    param([string]$Archive,[string]$Destination)
    [IO.Directory]::CreateDirectory($Destination)|Out-Null
    Expand-Archive -LiteralPath $Archive -DestinationPath $Destination -Force
}
function Invoke-LauncherCommand {
    param([string]$Executable,[string]$Operation,[string]$Path)
    if($Path.Contains('"')){throw 'Unexpected quote in command path'}
    $process=Start-Process -FilePath $Executable -ArgumentList @($Operation,('"'+$Path+'"')) -WindowStyle Hidden -Wait -PassThru
    if($process.ExitCode -ne 0){throw "Launcher command failed: $Operation (exit $($process.ExitCode)); see $Path"}
}
