param([Parameter(Mandatory)][string[]]$Files)
$ErrorActionPreference='Stop'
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
