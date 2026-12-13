$ErrorActionPreference='Stop'
$current=[version]'8.4.0'
$root='https://raw.githubusercontent.com/adamboukouri15-oss/BIG-ENGINE/main/'
function Validate-Manifest($m,[version]$v) {
 if($m.product -cne 'BIG ENGINE Native' -or [string]$m.version -notmatch '^\d{1,5}\.\d{1,5}\.\d{1,5}$'){throw 'Invalid release manifest.'}
 $next=[version]$m.version
 if($next -le $v){return $null}
 if($m.file -cne ('BIG_ENGINE_'+$m.version+'.exe') -or [string]$m.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or [long]$m.bytes -lt 1024 -or [long]$m.bytes -gt 20971520){throw 'Invalid release metadata.'}
 return [pscustomobject]@{version=$m.version;file=$m.file;bytes=[long]$m.bytes;sha256=$m.sha256}
}
if($args -contains '-SelfTest'){
 $m=[pscustomobject]@{product='BIG ENGINE Native';version='99.0.0';file='BIG_ENGINE_99.0.0.exe';bytes=200000;sha256=('a'*64)}
 if((Validate-Manifest $m $current).version -ne '99.0.0'){throw 'Valid manifest failed'}
 if($null -ne (Validate-Manifest $m ([version]'100.0.0'))){throw 'Downgrade test failed'}
 foreach($field in @('product','version','file','bytes','sha256')){
  $old=$m.$field;$m.$field='invalid';$rejected=$false
  try{[void](Validate-Manifest $m $current)}catch{$rejected=$true}
  $m.$field=$old;if(-not $rejected){throw ('Failed rejection: '+$field)}
 }
 Write-Output 'Update manifest tests passed (7 checks)'
 return
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
try{$engine=Get-Process -Id $enginePid;[void]$engine.Handle;$target=$engine.Path;if(-not $target -or [IO.Path]::GetExtension($target) -ne '.exe'){throw 'Cannot identify engine executable.'}}
catch{[void][Windows.Forms.MessageBox]::Show($_.Exception.Message,'BIG ENGINE Update Center');return}
$form=[Windows.Forms.Form]::new()
$form.Text='BIG ENGINE | Update Center';$form.ClientSize=[Drawing.Size]::new(540,350);$form.StartPosition='CenterScreen';$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
$form.BackColor=[Drawing.Color]::FromArgb(23,30,40);$form.ForeColor=[Drawing.Color]::FromArgb(234,241,249);$form.Font=[Drawing.Font]::new('Segoe UI',10)
function Label($text,$x,$y,$width,$height){
 $l=[Windows.Forms.Label]::new();$l.Text=$text;$l.Location=[Drawing.Point]::new($x,$y);$l.Size=[Drawing.Size]::new($width,$height);$form.Controls.Add($l);return $l
}
function Button($text,$x,$y,$width){
 $b=[Windows.Forms.Button]::new();$b.Text=$text;$b.Location=[Drawing.Point]::new($x,$y);$b.Size=[Drawing.Size]::new($width,36);$b.FlatStyle='Flat';$b.BackColor=[Drawing.Color]::FromArgb(46,62,80);$b.ForeColor=$form.ForeColor;$form.Controls.Add($b);return $b
}
$title=Label 'BIG ENGINE / UPDATE CENTER' 22 18 500 30
$title.Font=[Drawing.Font]::new('Segoe UI',16,[Drawing.FontStyle]::Bold);$title.ForeColor=[Drawing.Color]::FromArgb(255,177,95)
$installed=Label ('Installed version: '+$current) 24 66 485 26
$latest=Label 'Available version: checking...' 24 97 485 26
$status=Label 'Connecting to GitHub...' 24 140 490 62
$bar=[Windows.Forms.ProgressBar]::new();$bar.Location=[Drawing.Point]::new(24,207);$bar.Size=[Drawing.Size]::new(492,15);$bar.Style='Continuous';$form.Controls.Add($bar)
$note=Label 'Unsigned builds from your BIG ENGINE repository. Your saved scene files are not changed by updates.' 24 235 492 48
$note.ForeColor=[Drawing.Color]::FromArgb(165,180,198)
$check=Button 'Check again' 24 298 120
$action=Button 'Download update' 154 298 230
$close=Button 'Close' 394 298 122
$action.BackColor=[Drawing.Color]::FromArgb(27,105,91)
$script:phase='idle';$script:meta=$null;$script:job=$null;$script:async=$null;$script:temp=$null;$script:before=$null
$validator=(Get-Command Validate-Manifest -CommandType Function).Definition
$checkWork={
 param($root,$version,$validate)
 $ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $response=Invoke-WebRequest -Uri ($root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks) -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 20
 if($response.Content.Length -gt 16384){throw 'Manifest too large.'}
 $m=$response.Content|ConvertFrom-Json
 & ([scriptblock]::Create($validate)) $m ([version]$version)
}
$downloadWork={
 param($root,$m,$target,$tmp)
 $ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $before=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
 $request=[Net.HttpWebRequest]::Create($root+'native-releases/'+$m.file+'?check='+[DateTime]::UtcNow.Ticks)
 $request.AllowAutoRedirect=$false;$request.Timeout=20000;$request.ReadWriteTimeout=20000
 $response=$null;$stream=$null;$file=$null
 try{
  $response=$request.GetResponse();if([int]$response.StatusCode -ne 200){throw 'Unexpected download status.'}
  if($response.ContentLength -ge 0 -and $response.ContentLength -ne $m.bytes){throw 'Unexpected download size.'}
  $stream=$response.GetResponseStream();$file=[IO.File]::Open($tmp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
  $buf=New-Object byte[] 32768;$total=0
  while(($n=$stream.Read($buf,0,$buf.Length)) -gt 0){$total+=$n;if($total -gt $m.bytes){throw 'Download exceeds expected size.'};$file.Write($buf,0,$n)}
 }finally{if($file){$file.Dispose()};if($stream){$stream.Dispose()};if($response){$response.Dispose()}}
 if((Get-Item -LiteralPath $tmp).Length -ne $m.bytes -or (Get-FileHash -LiteralPath $tmp -Algorithm SHA256).Hash -ne $m.sha256){throw 'SHA-256 or size verification failed.'}
 $b=[IO.File]::ReadAllBytes($tmp);if($b[0] -ne 77 -or $b[1] -ne 90){throw 'Not a Windows executable.'}
 $off=[BitConverter]::ToInt32($b,60)
 if($off -lt 64 -or $off -gt ($b.Length-26) -or [BitConverter]::ToUInt32($b,$off) -ne 17744 -or [BitConverter]::ToUInt16($b,$off+4) -ne 34404 -or [BitConverter]::ToUInt16($b,$off+24) -ne 523){throw 'Not a Windows x64 executable.'}
 $before
}
$installWork={
 param($engine,$target,$tmp,$before,$m)
 $ErrorActionPreference='Stop'
 if(-not $engine.WaitForExit(180000)){throw 'Editor still running. No changes made.'}
 if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $before){throw 'Installed engine changed. No changes made.'}
 if((Get-Item -LiteralPath $tmp).Length -ne $m.bytes -or (Get-FileHash -LiteralPath $tmp -Algorithm SHA256).Hash -ne $m.sha256){throw 'Downloaded file changed. No changes made.'}
 $backup=$target+'.'+[guid]::NewGuid().ToString('N')+'.previous.exe'
 [IO.File]::Replace($tmp,$target,$backup)
 try{Start-Process -FilePath $target;return 'Installed successfully. BIG ENGINE restarted.'}catch{return 'Installed successfully. Open BIG ENGINE manually. Backup saved.'}
}
function Clean-Temp{if($script:temp -and (Test-Path -LiteralPath $script:temp)){Remove-Item -LiteralPath $script:temp -Force -ErrorAction SilentlyContinue};$script:temp=$null}
function Idle-Controls{
 $check.Enabled=$true;$close.Enabled=$true;$bar.Style='Continuous';$bar.Value=0
 $action.Enabled=($script:phase -eq 'available' -or $script:phase -eq 'verified')
 $action.Text=if($script:phase -eq 'verified'){'Install and restart'}else{'Download update'}
}
function Start-Work($phase,$message,[scriptblock]$code,[object[]]$arguments){
 $script:phase=$phase;$status.Text=$message;$check.Enabled=$false;$action.Enabled=$false;$close.Enabled=$false;$bar.Style='Marquee'
 try{
  $script:job=[PowerShell]::Create();[void]$script:job.AddScript($code.ToString())
  foreach($arg in $arguments){[void]$script:job.AddArgument($arg)}
  $script:async=$script:job.BeginInvoke()
 }catch{
  if($script:job){$script:job.Dispose()};$script:job=$null;$script:async=$null;Clean-Temp;$script:phase='idle';$status.Text=$_.Exception.Message;Idle-Controls
 }
}
function Check-Release{
 Clean-Temp;$script:meta=$null;$latest.Text='Available version: checking...'
 Start-Work 'checking' 'Connecting to GitHub...' $checkWork @($root,$current.ToString(),$validator)
}
$timer=[Windows.Forms.Timer]::new();$timer.Interval=150
$timer.Add_Tick({
 if(-not $script:async -or -not $script:async.IsCompleted){return}
 $phase=$script:phase
 try{
  $result=$script:job.EndInvoke($script:async)
  if($script:job.Streams.Error.Count){throw $script:job.Streams.Error[0].ToString()}
  if($phase -eq 'checking'){
   if($result.Count){$script:meta=$result[0];$latest.Text='Available version: '+$script:meta.version+'  |  '+[math]::Round($script:meta.bytes/1024)+' KiB';$status.Text='Update available. Choose Download update to verify the new build.';$script:phase='available'}
   else{$latest.Text='Latest version: '+$current;$status.Text='You are up to date.';$script:phase='idle'}
  }elseif($phase -eq 'downloading'){
   $script:before=[string]$result[0];$script:phase='verified';$status.Text='Download complete. SHA-256, size and Windows x64 header verified.'
  }elseif($phase -eq 'installing'){
   $script:temp=$null;$script:phase='done';$status.Text=[string]$result[0]
  }
 }catch{Clean-Temp;$script:phase='idle';$status.Text='Update failed: '+$_.Exception.Message}
 finally{$script:job.Dispose();$script:job=$null;$script:async=$null;Idle-Controls;if($script:phase -eq 'verified' -or $script:phase -eq 'done'){$bar.Value=100};if($script:phase -eq 'done'){$check.Enabled=$false}}
})
$check.Add_Click({Check-Release})
$action.Add_Click({
 if($script:phase -eq 'available'){
  $answer=[Windows.Forms.MessageBox]::Show($form,'Download the unsigned release from your BIG ENGINE repository and verify it?','Confirm download','YesNo','Question')
  if($answer -ne [Windows.Forms.DialogResult]::Yes){return}
  $script:temp=$target+'.'+[guid]::NewGuid().ToString('N')+'.download'
  Start-Work 'downloading' 'Downloading and checking SHA-256...' $downloadWork @($root,$script:meta,$target,$script:temp)
 }elseif($script:phase -eq 'verified'){
  $answer=[Windows.Forms.MessageBox]::Show($form,'Save your project, then close the BIG ENGINE editor normally. Keep this window open. Install the verified update and restart?','Confirm installation','YesNo','Question')
  if($answer -ne [Windows.Forms.DialogResult]::Yes){return}
  Start-Work 'installing' 'Save your project and close the editor. The updater will wait up to 3 minutes.' $installWork @($engine,$target,$script:temp,$script:before,$script:meta)
 }
})
$close.Add_Click({$form.Close()})
$form.Add_FormClosing({param($sender,$e)if($script:async){$e.Cancel=$true}})
$form.Add_Shown({$timer.Start();Check-Release})
try{[void]$form.ShowDialog()}finally{$timer.Stop();$timer.Dispose();Clean-Temp;$form.Dispose();$engine.Dispose()}
