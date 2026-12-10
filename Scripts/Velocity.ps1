[CmdletBinding()]
param(
    [ValidateSet('Doctor', 'Build', 'Generate', 'Bootstrap', 'Test', 'Play', 'Editor', 'Package')]
    [string] $Action = 'Bootstrap',
    [string] $EngineRoot = $env:VELOCITY_UE_ROOT
)

$ErrorActionPreference = 'Stop'
$ProjectDirectory = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectDirectory 'VELOCITY.uproject'
$Association = (Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
$MapFile = Join-Path $ProjectDirectory 'Content\Maps\RelayYard.umap'
$BuildDirectory = Join-Path $ProjectDirectory 'Builds\Windows'
$ReadyMarker = Join-Path $ProjectDirectory 'Saved\Generated\RelayYard.ready'

function Find-VelocityEngine {
    if ($EngineRoot) {
        return $EngineRoot
    }
    $Registry = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Association"
    $Installed = Get-ItemProperty -LiteralPath $Registry -Name InstalledDirectory -ErrorAction SilentlyContinue
    $Candidates = @(
        $Installed.InstalledDirectory
        (Join-Path $env:ProgramFiles "Epic Games\UE_$Association")
        (Join-Path $env:USERPROFILE "Epic Games\UE_$Association")
    )
    foreach ($Candidate in $Candidates) {
        if ($Candidate -and (Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Binaries\Win64\UnrealEditor.exe'))) {
            return $Candidate
        }
    }
}

function Invoke-VelocityTool {
    param([string] $Tool, [string[]] $ToolArguments)
    if (-not (Test-Path -LiteralPath $Tool -PathType Leaf)) {
        throw "Required Unreal tool is missing: $Tool"
    }
    & $Tool @ToolArguments
    if ($LASTEXITCODE -ne 0) {
        throw "$(Split-Path -Leaf $Tool) failed with exit code $LASTEXITCODE."
    }
}

function Build-VelocityEditor {
    Invoke-VelocityTool -Tool $BuildTool -ToolArguments @(
        'VelocityEditor', 'Win64', 'Development', "-Project=$ProjectFile", '-WaitMutex', '-NoHotReloadFromIDE',
        '-NoUBA', '-MaxParallelActions=5'
    )
}

function Initialize-RelayYard {
    param([switch] $Refresh)
    $Materials = Join-Path $ProjectDirectory 'Content\Generated\Materials'
    if (-not $Refresh -and (Test-Path -LiteralPath $MapFile) -and
        (Test-Path -LiteralPath (Join-Path $Materials 'M_Ion.uasset')) -and
        (Test-Path -LiteralPath (Join-Path $Materials 'M_Suit.uasset'))) {
        return
    }
    $Python = Join-Path $PSScriptRoot 'GenerateRelayYard.py'
    Invoke-VelocityTool -Tool $EditorCmd -ToolArguments @(
        $ProjectFile, '/Engine/Maps/Entry', "-ExecutePythonScript=$Python",
        '-unattended', '-nullrhi', '-nosound', '-NoSplash', '-NoLiveCoding', '-stdout', '-FullStdOutLogOutput'
    )
    if (-not ((Test-Path -LiteralPath $MapFile) -and (Test-Path -LiteralPath $ReadyMarker))) {
        throw 'Unreal did not finish saving Relay Yard. See Saved\Logs for the asset generator error.'
    }
}

$EngineRoot = Find-VelocityEngine
if ($Action -eq 'Doctor') {
    $Available = [Math]::Round((Get-PSDrive -Name (Get-Item -LiteralPath $ProjectDirectory).PSDrive.Name).Free / 1GB, 1)
    "Project drive free space: $Available GiB"
    if ($EngineRoot) {
        $Version = Get-Content -Raw -LiteralPath (Join-Path $EngineRoot 'Engine\Build\Build.version') | ConvertFrom-Json
        "Unreal Engine: $($Version.MajorVersion).$($Version.MinorVersion).$($Version.PatchVersion) at $EngineRoot"
    }
    else {
        "Unreal Engine $Association is missing. Install it via Epic Games Launcher or pass -EngineRoot."
    }
    $VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $VsWhere) {
        $Compiler = & $VsWhere -latest -products '*' -requiresAny -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.14.44.17.14.x86.x64 -property installationPath
        if ($Compiler) {
            "MSVC: $Compiler"
        }
    }
    "Relay Yard map: $(Test-Path -LiteralPath $MapFile)"
    return
}
if (-not $EngineRoot) {
    throw "Unreal Engine $Association was not found. See BUILD_INSTRUCTIONS.md or pass -EngineRoot."
}

$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
$BuildTool = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$EditorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'

switch ($Action) {
    'Build' { Build-VelocityEditor }
    'Generate' { Initialize-RelayYard -Refresh }
    'Bootstrap' {
        Build-VelocityEditor
        Initialize-RelayYard
    }
    'Test' {
        Build-VelocityEditor
        Initialize-RelayYard
        $Report = Join-Path $ProjectDirectory 'Saved\Automation'
        $Started = [DateTime]::UtcNow
        Invoke-VelocityTool -Tool $EditorCmd -ToolArguments @(
            $ProjectFile, '/Game/Maps/RelayYard', '-ExecCmds=Automation RunTests Velocity.',
            '-TestExit=Automation Test Queue Empty', "-ReportExportPath=$Report",
            '-unattended', '-nullrhi', '-nosound', '-NoSplash', '-NoLiveCoding', '-stdout', '-FullStdOutLogOutput'
        )
        $Index = Join-Path $Report 'index.json'
        if (-not (Test-Path -LiteralPath $Index) -or (Get-Item -LiteralPath $Index).LastWriteTimeUtc -lt $Started) {
            throw 'Unreal did not produce the automation report.'
        }
        $Results = Get-Content -Raw -LiteralPath $Index | ConvertFrom-Json
        $Passed = @($Results.tests | Where-Object {
            $_.fullTestPath -like 'Velocity.*' -and $_.state -eq 'Success'
        }).Count
        if ($Results.failed -gt 0 -or $Passed -lt 4) {
            throw 'Unreal automation did not pass all expected traversal tests.'
        }
    }
    'Play' {
        Build-VelocityEditor
        Initialize-RelayYard
        Invoke-VelocityTool -Tool $Editor -ToolArguments @(
            $ProjectFile, '/Game/Maps/RelayYard', '-game', '-windowed', '-ResX=1600', '-ResY=900', '-NoSplash'
        )
    }
    'Editor' {
        Build-VelocityEditor
        Initialize-RelayYard
        Invoke-VelocityTool -Tool $Editor -ToolArguments @($ProjectFile, '/Game/Maps/RelayYard')
    }
    'Package' {
        Build-VelocityEditor
        Initialize-RelayYard
        $Uat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
        Invoke-VelocityTool -Tool $Uat -ToolArguments @(
            'BuildCookRun', "-project=$ProjectFile", '-target=Velocity', '-platform=Win64',
            '-clientconfig=Development', '-build', '-cook', '-stage', '-pak', '-archive',
            "-archivedirectory=$BuildDirectory", '-unattended', '-nop4', '-utf8output', '-prereqs'
        )
    }
}
