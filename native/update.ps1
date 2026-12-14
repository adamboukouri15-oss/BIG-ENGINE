$ErrorActionPreference='Stop'
$versionText='@NOVA_VERSION@'
if($versionText.StartsWith('@')){
 if($args -notcontains '-SelfTest'){throw 'Run the embedded Update Center, not the template.'}
 $versionText=(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -Raw).Trim()
}
$current=[version]$versionText
$root='https://raw.githubusercontent.com/adamboukouri15-oss/NOVA-ENGINE/main/'
function Validate-Manifest {param($m,[version]$v)
 if($m.product -cne 'BIG ENGINE Native' -or [string]$m.version -notmatch '^\d{1,5}\.\d{1,5}\.\d{1,5}$'){throw 'Invalid release manifest.'}
 if($m.file -cne ('BIG_ENGINE_'+$m.version+'.exe') -or [string]$m.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or [long]$m.bytes -lt 1024 -or [long]$m.bytes -gt 20971520){throw 'Invalid release metadata.'}
 [pscustomobject]@{stable=[string]$m.version;newer=([version]$m.version -gt $v)}
}
function Select-Dev {param($runs,$artifacts,[datetime]$now)
 $best=$null
 foreach($a in $artifacts){
  if($a.expired -ne $false -or [string]$a.name -cnotmatch '^NOVA-ENGINE-V(\d{1,5}\.\d{1,5}\.\d{1,5})-DEV-([a-f0-9]{40})$'){continue}
  $v=[version]$Matches[1];$sha=$Matches[2]
  if([string]$a.digest -notmatch '^sha256:[0-9a-fA-F]{64}$' -or [long]$a.size_in_bytes -lt 1 -or [long]$a.size_in_bytes -gt 20971520){continue}
  $expiry=[datetime]::MinValue
  if(![datetime]::TryParse([string]$a.expires_at,[ref]$expiry) -or $expiry.ToUniversalTime() -le $now.ToUniversalTime()){continue}
  $rid=[string]$a.workflow_run.id;$aid=[string]$a.id
  if($rid -notmatch '^[1-9]\d{0,19}$' -or $aid -notmatch '^[1-9]\d{0,19}$' -or $a.workflow_run.head_sha -cne $sha -or $a.workflow_run.repository_id -ne 1495444582 -or $a.workflow_run.head_repository_id -ne 1495444582){continue}
  $r=$runs|Where-Object { [string]$_.id -ceq $rid -and $_.head_sha -ceq $sha -and $_.head_branch -clike 'dev/*' -and $_.path -ceq '.github/workflows/native-dev.yml' -and $_.status -ceq 'completed' -and $_.conclusion -ceq 'success' }|Select-Object -First 1
  if(!$r){continue}
  if(!$best -or $v -gt [version]$best.version -or ($v -eq [version]$best.version -and $expiry -gt $best.expiry)){
   $best=[pscustomobject]@{version=$v.ToString();run=$rid;artifact=$aid;expiry=$expiry;digest=([string]$a.digest).Substring(7);bytes=[long]$a.size_in_bytes}
  }
 }
 $best
}
function Test-Package($path,$bytes,$digest){
 if([string]$digest -notmatch '^[a-fA-F0-9]{64}$' -or $bytes -lt 1 -or $bytes -gt 20971520){return $false}
 $f=[IO.File]::Open($path,'Open','Read','Read')
 try{if($f.Length -ne $bytes){return $false}
 $h=[Security.Cryptography.SHA256]::Create()
 try{return ([BitConverter]::ToString($h.ComputeHash($f)).Replace('-','') -ieq $digest)}finally{$h.Dispose()}
 }finally{$f.Dispose()}
}
if($args -contains '-SelfTest'){
 $m=[pscustomobject]@{product='BIG ENGINE Native';version='99.0.0';file='BIG_ENGINE_99.0.0.exe';bytes=200000;sha256=('a'*64)}
 $r=Validate-Manifest $m $current
 if($r.stable -ne '99.0.0' -or !$r.newer){throw 'Valid manifest failed'}
 if((Validate-Manifest $m ([version]'100.0.0')).newer){throw 'Downgrade test failed'}
 if((Validate-Manifest $m ([version]'99.0.0')).newer){throw 'Equal version test failed'}
 foreach($field in @('product','version','file','bytes','sha256')){
  $old=$m.$field;$m.$field='invalid';$rejected=$false
  try{[void](Validate-Manifest $m $current)}catch{$rejected=$true}
  $m.$field=$old;if(-not $rejected){throw ('Failed rejection: '+$field)}
 }
 $m.version='8.6.1';$m.file='BIG_ENGINE_8.6.1.exe'
 $r=Validate-Manifest $m $current
 if($r.stable -ne '8.6.1' -or $r.newer){throw 'Stable versus development channel failed'}
 $ps=[PowerShell]::Create()
 try{
  [void]$ps.AddScript((Get-Command Validate-Manifest).Definition).AddArgument($m).AddArgument($current)
  $r=$ps.Invoke()
  if($ps.HadErrors -or $r.Count -ne 1 -or $r[0].stable -ne '8.6.1'){throw 'Worker validator failed'}
 }finally{$ps.Dispose()}
 $sha='a'*40
 $run=[pscustomobject]@{id=123;head_sha=$sha;head_branch='dev/test';path='.github/workflows/native-dev.yml';status='completed';conclusion='success'}
 $a=[pscustomobject]@{id=456;name=('NOVA-ENGINE-V9.1.1-DEV-'+$sha);expired=$false;digest=('sha256:'+('a'*64));size_in_bytes=100;expires_at='2099-01-01T00:00:00Z';workflow_run=[pscustomobject]@{id=123;head_sha=$sha;repository_id=1495444582;head_repository_id=1495444582}}
 $now=[datetime]::UtcNow
 if((Select-Dev @($run) @($a) $now).version -ne '9.1.1'){throw 'DEV discovery failed'}
 $run.conclusion='failure';if($null -ne (Select-Dev @($run) @($a) $now)){throw 'Failed run offered'};$run.conclusion='success'
 $run.status='in_progress';if($null -ne (Select-Dev @($run) @($a) $now)){throw 'Pending run offered'};$run.status='completed'
 $a.expired=$true;if($null -ne (Select-Dev @($run) @($a) $now)){throw 'Expired artifact offered'};$a.expired=$false
 $a.workflow_run.head_sha='b'*40;if($null -ne (Select-Dev @($run) @($a) $now)){throw 'Wrong SHA offered'};$a.workflow_run.head_sha=$sha
 $a.expires_at='2000-01-01T00:00:00Z';if($null -ne (Select-Dev @($run) @($a) $now)){throw 'Stale artifact offered'}
 $tmp=[IO.Path]::GetTempFileName()
 try{
  [IO.File]::WriteAllBytes($tmp,[byte[]](97,98,99))
  $hash='ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad'
  if(!(Test-Package $tmp 3 $hash) -or (Test-Package $tmp 2 $hash) -or (Test-Package $tmp 3 ('0'*64))){throw 'Package validation failed'}
 }finally{Remove-Item -LiteralPath $tmp -Force}
 Write-Output ('Update checks passed for '+$current)
 return
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form=[Windows.Forms.Form]::new()
$form.Text='NOVA ENGINE | Update Center';$form.ClientSize=[Drawing.Size]::new(640,405);$form.StartPosition='CenterScreen';$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
function C($r,$g,$b){[Drawing.Color]::FromArgb($r,$g,$b)}
$form.BackColor=C 16 18 27;$form.ForeColor=C 237 240 250;$form.Font=[Drawing.Font]::new('Segoe UI',10)
function Label($t,$x,$y,$w,$h){$l=[Windows.Forms.Label]::new();$l.Text=$t;$l.SetBounds($x,$y,$w,$h);$form.Controls.Add($l);$l}
function Button($t,$x,$y,$w){$b=[Windows.Forms.Button]::new();$b.Text=$t;$b.SetBounds($x,$y,$w,40);$b.FlatStyle='Flat';$b.BackColor=C 34 38 56;$b.ForeColor=$form.ForeColor;$b.FlatAppearance.BorderColor=C 50 55 74;$form.Controls.Add($b);$b}
$t=Label 'NOVA ENGINE / UPDATE CENTER' 23 18 595 40;$t.Font=[Drawing.Font]::new('Segoe UI',21,[Drawing.FontStyle]::Bold);$t.ForeColor=C 163 140 255
$installed=Label ('Development build: '+$current) 26 76 580 26
$latest=Label 'Stable: checking...' 26 107 580 26
$dev=Label 'DEV: checking...' 26 138 580 26
$status=Label 'Connecting to GitHub...' 24 177 592 73;$status.BackColor=C 34 38 56;$status.Padding=[Windows.Forms.Padding]::new(10)
$note=Label 'Download via GitHub sign-in; Verify ZIP checks its SHA-256. Unsigned DEV packages cannot be installed automatically.' 24 263 592 62
$check=Button 'Check again' 24 345 145
$open=Button 'Download ZIP' 176 345 145;$open.Enabled=$false
$verify=Button 'Verify ZIP' 330 345 130;$verify.Enabled=$false
$close=Button 'Close' 471 345 145
$script:devRun=$null;$script:package=$null
$validator=(Get-Command Validate-Manifest -CommandType Function).Definition
$selector=(Get-Command Select-Dev -CommandType Function).Definition
$script:j=$null;$script:pending=$null
$worker={
 param($root,$version,$validate,$select)
 $ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $out=[pscustomobject]@{stable=$null;dev=$null;stableError=$false;devError=$false}
 try{
  $response=Invoke-WebRequest -Uri ($root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks) -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 8
  if($response.Content.Length -gt 16384){throw 'Manifest too large.'}
  $out.stable=& ([scriptblock]::Create($validate)) ($response.Content|ConvertFrom-Json) ([version]$version)
 }catch{$out.stableError=$true}
 try{
  $api='https://api.github.com/repos/adamboukouri15-oss/NOVA-ENGINE/actions/'
  $runs=Invoke-RestMethod -Uri ($api+'runs?per_page=40') -UserAgent 'NOVA-ENGINE-UpdateCenter' -MaximumRedirection 0 -TimeoutSec 8
  $assets=Invoke-RestMethod -Uri ($api+'artifacts?per_page=100') -UserAgent 'NOVA-ENGINE-UpdateCenter' -MaximumRedirection 0 -TimeoutSec 8
  if($null -eq $runs.workflow_runs -or $null -eq $assets.artifacts){throw 'Missing GitHub data'}
  $out.dev=& ([scriptblock]::Create($select)) $runs.workflow_runs $assets.artifacts ([datetime]::UtcNow)
 }catch{$out.devError=$true}
 $out
}
function Check-Release{
 if($script:j){return}
 $latest.Text='Published stable version: checking...';$dev.Text='DEV: checking...';$status.Text='Connecting to GitHub...';$check.Enabled=$false;$open.Enabled=$false;$verify.Enabled=$false;$script:devRun=$null;$script:package=$null
 try{
  $script:j=[PowerShell]::Create()
  [void]$script:j.AddScript($worker.ToString()).AddArgument($root).AddArgument($current.ToString()).AddArgument($validator).AddArgument($selector)
  $script:pending=$script:j.BeginInvoke()
 }catch{
  if($script:j){$script:j.Dispose()};$script:j=$null;$script:pending=$null;$status.Text=$_.Exception.Message;$check.Enabled=$true
 }
}
$timer=[Windows.Forms.Timer]::new();$timer.Interval=150
$timer.Add_Tick({
 if(!$script:pending -or !$script:pending.IsCompleted){return}
 try{
  $r=$script:j.EndInvoke($script:pending)
  if($script:j.Streams.Error.Count){throw $script:j.Streams.Error[0].ToString()}
  if($r.Count -ne 1){throw 'Channel response missing.'}
  $result=$r[0]
  $latest.Text=if($result.stableError){'Published stable version: unavailable'}else{'Published stable version: '+$result.stable.stable}
  if($result.devError){
   $dev.Text='DEV: unavailable';$status.Text='DEV check failed. Check network or GitHub access, then retry.'
  }elseif(!$result.dev){
   $dev.Text='DEV: not found';$status.Text='No unexpired successful DEV build found in recent runs.'
  }else{
   $dev.Text='DEV: '+$result.dev.version
   $script:devRun=[string]$result.dev.run;$script:package=$result.dev;$verify.Enabled=$true
   $open.Enabled=$script:devRun -match '^[1-9]\d{0,19}$'
   $status.Text=if([version]$result.dev.version -gt $current){'New DEV version available. Download ZIP and verify its checksum.'}elseif([version]$result.dev.version -eq $current){'You have the latest tested DEV version found.'}else{'No newer tested DEV version found.'}
  }
 }catch{$dev.Text='DEV: unavailable';$status.Text='Check failed. Retry the connection.';$open.Enabled=$false;$verify.Enabled=$false;$script:devRun=$null;$script:package=$null}
 finally{$script:j.Dispose();$script:j=$null;$script:pending=$null;$check.Enabled=$true}
})
$check.Add_Click({Check-Release})
$open.Add_Click({
 if($script:devRun -match '^[1-9]\d{0,19}$'){
  try{Start-Process ('https://github.com/adamboukouri15-oss/NOVA-ENGINE/actions/runs/'+$script:devRun+'/artifacts/'+$script:package.artifact)}
  catch{$status.Text='Could not open the GitHub build page.'}
 }
})
$verify.Add_Click({
 if(!$script:package){return}
 $d=[Windows.Forms.OpenFileDialog]::new();$d.Filter='ZIP packages (*.zip)|*.zip';$d.CheckFileExists=$true
 try{if($d.ShowDialog() -ne 'OK'){return}
 if(Test-Package $d.FileName $script:package.bytes $script:package.digest){$status.Text='ZIP SHA-256 matches GitHub. Unsigned: not installed. Keep security protections enabled.'}
 else{$status.Text='ZIP does not match the selected build. Do not use this file.'}
 }catch{$status.Text='Unable to verify ZIP.'}finally{$d.Dispose()}
})
$close.Add_Click({$form.Close()})
$form.Add_Shown({$timer.Start();Check-Release})
try{[void]$form.ShowDialog()}finally{$timer.Stop();$timer.Dispose();if($script:j){$script:j.Stop();$script:j.Dispose()};$form.Dispose()}
