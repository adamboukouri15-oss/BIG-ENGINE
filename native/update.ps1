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
 Write-Output ('Manifest and worker tests passed for development '+$current)
 return
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form=[Windows.Forms.Form]::new()
$form.Text='NOVA ENGINE | Update Center';$form.ClientSize=[Drawing.Size]::new(640,330);$form.StartPosition='CenterScreen';$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
function C($r,$g,$b){[Drawing.Color]::FromArgb($r,$g,$b)}
$form.BackColor=C 16 18 27;$form.ForeColor=C 237 240 250;$form.Font=[Drawing.Font]::new('Segoe UI',10)
function Label($t,$x,$y,$w,$h){$l=[Windows.Forms.Label]::new();$l.Text=$t;$l.SetBounds($x,$y,$w,$h);$form.Controls.Add($l);$l}
function Button($t,$x,$y,$w){$b=[Windows.Forms.Button]::new();$b.Text=$t;$b.SetBounds($x,$y,$w,40);$b.FlatStyle='Flat';$b.BackColor=C 34 38 56;$b.ForeColor=$form.ForeColor;$b.FlatAppearance.BorderColor=C 50 55 74;$form.Controls.Add($b);$b}
$t=Label 'NOVA ENGINE / UPDATE CENTER' 23 18 595 40;$t.Font=[Drawing.Font]::new('Segoe UI',21,[Drawing.FontStyle]::Bold);$t.ForeColor=C 163 140 255
$installed=Label ('Development build: '+$current) 26 76 580 26
$latest=Label 'Published stable version: checking...' 26 107 580 26
$status=Label 'Connecting to GitHub...' 24 146 592 62;$status.BackColor=C 34 38 56;$status.Padding=[Windows.Forms.Padding]::new(10)
$note=Label 'Unsigned development build. Stable channel is check-only until signed release approval. No files will be installed or replaced.' 24 217 592 50
$check=Button 'Check again' 24 280 145
$close=Button 'Close' 471 280 145
$validator=(Get-Command Validate-Manifest -CommandType Function).Definition
$script:j=$null;$script:pending=$null
$worker={
 param($root,$version,$validate)
 $ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $response=Invoke-WebRequest -Uri ($root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks) -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 12
 if($response.Content.Length -gt 16384){throw 'Manifest too large.'}
 & ([scriptblock]::Create($validate)) ($response.Content|ConvertFrom-Json) ([version]$version)
}
function Check-Release{
 if($script:j){return}
 $latest.Text='Published stable version: checking...';$status.Text='Connecting to GitHub...';$check.Enabled=$false
 try{
  $script:j=[PowerShell]::Create()
  [void]$script:j.AddScript($worker.ToString()).AddArgument($root).AddArgument($current.ToString()).AddArgument($validator)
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
  if($r.Count -ne 1){throw 'Stable channel response missing.'}
  $latest.Text='Published stable version: '+$r[0].stable
  $status.Text=if($r[0].newer){'Newer stable version exists. Development builds require release review.'}else{'No newer stable version. Development and stable channels are separate.'}
 }catch{$latest.Text='Published stable version: unavailable';$status.Text='Check failed: '+$_.Exception.Message}
 finally{$script:j.Dispose();$script:j=$null;$script:pending=$null;$check.Enabled=$true}
})
$check.Add_Click({Check-Release})
$close.Add_Click({$form.Close()})
$form.Add_Shown({$timer.Start();Check-Release})
try{[void]$form.ShowDialog()}finally{$timer.Stop();$timer.Dispose();if($script:j){$script:j.Stop();$script:j.Dispose()};$form.Dispose()}
