Write-Host 'BIG ENGINE updater starting...' -ForegroundColor Cyan
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$current=[version]'8.3.1'
$root='https://raw.githubusercontent.com/adamboukouri15-oss/BIG-ENGINE/main/'
$tmp=$null
try {
  $engine=Get-Process -Id $enginePid -ErrorAction Stop
  $target=$engine.Path
  if (-not $target -or [IO.Path]::GetExtension($target) -ne '.exe') { throw 'Cannot identify the engine executable.' }
  Write-Host 'BIG ENGINE - Check for Updates' -ForegroundColor Cyan
  Write-Host ('Installed version: '+$current)
  $url=$root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks
  Write-Host 'Checking GitHub for updates (HTTPS)...'
  $response=Invoke-WebRequest -Uri $url -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 20
  if ($response.Content.Length -gt 16384) { throw 'Manifest too large.' }
  $m=$response.Content | ConvertFrom-Json
  if ($m.product -ne 'BIG ENGINE Native' -or $m.version -notmatch '^\d{1,5}\.\d{1,5}\.\d{1,5}$') { throw 'Invalid update manifest.' }
  $next=[version]$m.version
  if ($next -le $current) { Write-Host 'You are up to date.' -ForegroundColor Green; return }
  $expected='BIG_ENGINE_'+$m.version+'.exe'
  if ($m.file -cne $expected -or $m.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or [long]$m.bytes -lt 1024 -or [long]$m.bytes -gt 20971520) { throw 'Invalid release metadata.' }
  Write-Host ('New release: '+$next) -ForegroundColor Green
  Write-Host ('Download size: '+[long]$m.bytes+' bytes')
  Write-Host 'Only install releases from your trusted BIG ENGINE repository. Builds are not digitally signed.'
  if ((Read-Host 'Download and verify? (Y/N)') -ne 'Y') { return }
  $id=[guid]::NewGuid().ToString('N')
  $tmp=$target+'.'+$id+'.download'
  $backup=$target+'.'+$id+'.previous.exe'
  $before=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
  Invoke-WebRequest -Uri ($root+'native-releases/'+$expected+'?check='+[DateTime]::UtcNow.Ticks) -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 90 -OutFile $tmp
  if ((Get-Item -LiteralPath $tmp).Length -ne [long]$m.bytes -or (Get-FileHash -LiteralPath $tmp -Algorithm SHA256).Hash -ne $m.sha256) { throw 'Integrity verification failed. Existing engine untouched.' }
  $b=[IO.File]::ReadAllBytes($tmp)
  if ($b[0] -ne 77 -or $b[1] -ne 90) { throw 'Not a Windows executable.' }
  $off=[BitConverter]::ToInt32($b,60)
  if ($off -lt 64 -or $off -gt ($b.Length-26) -or [BitConverter]::ToUInt32($b,$off) -ne 17744 -or [BitConverter]::ToUInt16($b,$off+4) -ne 34404 -or [BitConverter]::ToUInt16($b,$off+24) -ne 523) { throw 'Not a Windows x64 executable.' }
  Write-Host 'SHA-256, file size and Windows x64 header verified.' -ForegroundColor Green
  Write-Host 'Save your projects, then close BIG ENGINE normally. The updater will wait for it to exit.'
  if ((Read-Host 'Install into the same EXE path and restart? (Y/N)') -ne 'Y') { return }
  if (-not $engine.WaitForExit(180000)) { throw 'Engine still running. No changes made.' }
  if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $before) { throw 'Engine changed during update. No changes made.' }
  [IO.File]::Replace($tmp,$target,$backup)
  $tmp=$null
  Write-Host ('Backup: '+$backup)
  try { Start-Process -FilePath $target; Write-Host 'Update installed. Engine restarted.' -ForegroundColor Green } catch { Write-Host 'Update installed; restart manually. Backup preserved.' -ForegroundColor Yellow }
} catch { Write-Host ('Update error: '+$_.Exception.Message) -ForegroundColor Red }
finally {
  if ($tmp -and (Test-Path -LiteralPath $tmp)) { Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue }
  [void](Read-Host 'Press Enter to close the updater')
}
