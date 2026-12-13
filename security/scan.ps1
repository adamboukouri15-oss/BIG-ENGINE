param([Parameter(Mandatory)][string[]]$Files)
$ErrorActionPreference='Stop'
# Strengthen protections only on a disposable hosted Windows runner.
if ($env:GITHUB_ACTIONS -eq 'true' -and $env:RUNNER_ENVIRONMENT -eq 'github-hosted') {
  foreach ($drive in @('C:\','D:\')) {
    if ((Get-MpPreference).ExclusionPath -contains $drive) {
      Remove-MpPreference -ExclusionPath $drive
    }
  }
  Set-MpPreference -DisableArchiveScanning $false -DisableRealtimeMonitoring $false -DisableScriptScanning $false
  Start-Sleep 3
}
$policy=Get-MpPreference
if ($policy.DisableArchiveScanning -or $policy.DisableScriptScanning -or
    $policy.ExclusionPath -contains 'C:\' -or $policy.ExclusionPath -contains 'D:\') { throw 'Insufficient scan coverage' }
$status=Get-MpComputerStatus
if (!$status.AntivirusEnabled -or !$status.AMServiceEnabled) { throw 'Defender unavailable' }
if ($status.AntivirusSignatureAge -gt 1) { Update-MpSignature }
$status=Get-MpComputerStatus
$status | Format-List AMServiceEnabled,AntivirusEnabled,AntivirusSignatureLastUpdated,AntivirusSignatureVersion
if ($null -eq $status.AntivirusSignatureAge -or $status.AntivirusSignatureAge -gt 1) { throw 'Outdated definitions' }
# GitHub runner checkouts can be excluded by the image. Never change exclusions.
$dir=New-Item -ItemType Directory -Path (Join-Path $env:LOCALAPPDATA ([guid]::NewGuid().ToString()))
$incomplete=$false
foreach ($file in $Files) {
  $path=Join-Path $dir.FullName (Split-Path -Leaf $file)
  $hash=(Get-FileHash -LiteralPath $file).Hash
  Copy-Item -LiteralPath $file -Destination $path
  Write-Host "$hash $path"
  $output=& "$env:ProgramFiles\Windows Defender\MpCmdRun.exe" -Scan -ScanType 3 -File $path 2>&1
  $code=$LASTEXITCODE
  $text=$output -join [Environment]::NewLine
  Write-Host $text
  if ($code -ne 0 -or $text -match 'skipped|excluded|failed' -or $text -notmatch 'found no threats|no threats found' -or (Get-MpThreatDetection)) {
    $incomplete=$true
  }
  if ((Get-FileHash -LiteralPath $path).Hash -ne $hash) { throw 'File changed during scan' }
}
if ($incomplete) { throw 'Missing explicit clean scan or detection reported' }
