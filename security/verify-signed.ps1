# Run on the final, timestamped file, with the expected subject from an independent source.
param(
  [Parameter(Mandatory)][string]$Path,
  [Parameter(Mandatory)][string]$Publisher
)
$ErrorActionPreference='Stop'
$signature=Get-AuthenticodeSignature -LiteralPath $Path
if ($signature.Status -ne 'Valid' -or $signature.SignatureType -ne 'Authenticode' -or
    !$signature.TimeStamperCertificate -or $signature.SignerCertificate.Subject -cne $Publisher) {
  throw 'Missing trusted timestamped signature or unexpected publisher'
}
& signtool.exe verify /pa /all /tw /v $Path
if ($LASTEXITCODE -ne 0) { throw 'Windows SDK verification failed' }
Get-FileHash -Algorithm SHA256 -LiteralPath $Path
