[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $GhidraRoot,
    [Parameter(Mandatory)] [string] $JavaExe,
    [Parameter(Mandatory)] [string] $ProjectDirectory,
    [Parameter(Mandatory)] [string] $OutputCsv,
    [string] $ProjectName = 'SmashCars',
    [string] $Program = 'SmashCars.exe.unpacked.exe',
    [ValidatePattern('^[0-9a-fA-F]{8}$')]
    [string[]] $Address = @(
        '00498e70', '00423880', '0061e590', '00696030', '00695ec0', '00695e00',
        '004341e0', '00433ea0', '0061c7d0', '00844153', '00828ca0'
    )
)

$ErrorActionPreference = 'Stop'
$ghidraPath = (Resolve-Path -LiteralPath $GhidraRoot).Path
$javaPath = (Resolve-Path -LiteralPath $JavaExe).Path
$projectPath = (Resolve-Path -LiteralPath $ProjectDirectory).Path
$csvPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputCsv)
if (Test-Path -LiteralPath $csvPath) { throw 'Choose a new instruction CSV filename.' }
$runtime = Join-Path ([IO.Path]::GetTempPath()) ('smashcars-ghidra-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runtime | Out-Null

$support = Join-Path $ghidraPath 'support\LaunchSupport.jar'
$bootstrap = Join-Path $ghidraPath 'Ghidra\Framework\Utility\lib\Utility.jar'
$vm = & $javaPath -cp $support LaunchSupport $ghidraPath -vmargs
if ($LASTEXITCODE -ne 0) { throw 'Could not read the Ghidra launcher options.' }
& $javaPath @vm "-Dapplication.settingsdir=$runtime" "-Dapplication.cachedir=$runtime" `
    "-Dapplication.tempdir=$runtime" "-Djava.io.tmpdir=$runtime" '-Xmx2G' -cp $bootstrap `
    ghidra.Ghidra ghidra.app.util.headless.AnalyzeHeadless $projectPath $ProjectName `
    -process $Program -readOnly -noanalysis -scriptPath $PSScriptRoot `
    -postScript ExportInstructionEvidence.java $csvPath @Address -log "$csvPath.log"
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $csvPath)) {
    throw 'Instruction export failed. Check the headless Ghidra log.'
}
