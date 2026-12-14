$ErrorActionPreference='Stop'
$current=[version]'8.6.1'
$root='https://raw.githubusercontent.com/adamboukouri15-oss/NOVA-ENGINE/main/'
function Validate-Manifest {param($m,[version]$v)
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
$ps=[PowerShell]::Create();try{[void]$ps.AddScript((Get-Command Validate-Manifest).Definition).AddArgument($m).AddArgument($current);$r=$ps.Invoke();if($ps.HadErrors -or $r[0].version -ne '99.0.0'){throw 'Worker validator failed'}}finally{$ps.Dispose()}
Write-Output 'Manifest and worker tests passed'
return
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
try{$engine=Get-Process -Id $enginePid;[void]$engine.Handle;$target=$engine.Path;if(-not $target -or [IO.Path]::GetExtension($target) -ne '.exe'){throw 'Cannot identify engine executable.'}}
catch{[void][Windows.Forms.MessageBox]::Show($_.Exception.Message,'NOVA ENGINE Update Center');return}
$form=[Windows.Forms.Form]::new()
$form.Text='NOVA ENGINE | Update Center';$form.ClientSize=[Drawing.Size]::new(640,434);$form.StartPosition='CenterScreen';$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
function C($r,$g,$b){[Drawing.Color]::FromArgb($r,$g,$b)}
$form.BackColor=C 18 27 39;$form.ForeColor=C 234 241 249;$form.Font=[Drawing.Font]::new('Segoe UI',10)
function Label($t,$x,$y,$w,$h){$l=[Windows.Forms.Label]::new();$l.Text=$t;$l.SetBounds($x,$y,$w,$h);$form.Controls.Add($l);$l}
function Button($t,$x,$y,$w){$b=[Windows.Forms.Button]::new();$b.Text=$t;$b.SetBounds($x,$y,$w,40);$b.FlatStyle='Flat';$b.BackColor=C 32 48 63;$b.ForeColor=$form.ForeColor;$b.FlatAppearance.BorderColor=C 61 100 119;$form.Controls.Add($b);$b}
$t=Label 'NOVA ENGINE' 23 18 205 38;$t.Font=[Drawing.Font]::new('Segoe UI',21,[Drawing.FontStyle]::Bold);$t.ForeColor=C 255 165 81
$t=Label '/ UPDATE CENTER' 230 18 386 38;$t.Font=[Drawing.Font]::new('Segoe UI',21,[Drawing.FontStyle]::Bold)
$installed=Label ('Installed version: '+$current) 26 75 580 26
$latest=Label 'Available version: checking...' 26 105 580 26
$status=Label 'Connecting to GitHub...' 24 148 592 66;$status.BackColor=C 25 49 63;$status.Padding=[Windows.Forms.Padding]::new(10)
$track=[Windows.Forms.Panel]::new();$track.SetBounds(24,230,592,13);$track.BackColor=C 43 60 77;$form.Controls.Add($track)
$fill=[Windows.Forms.Panel]::new();$fill.SetBounds(0,0,0,13);$fill.BackColor=C 25 191 202;$track.Controls.Add($fill)
$rate=Label 'Checking release metadata...' 24 252 592 25;$rate.ForeColor=C 109 208 219
$note=Label 'Unsigned releases. SHA-256 checked before installation. Saved scenes are preserved.' 24 290 592 52;$note.BackColor=C 29 42 55;$note.Padding=[Windows.Forms.Padding]::new(8)
$check=Button 'Check again' 24 370 145
$action=Button 'Download update' 180 370 280
$close=Button 'Close' 471 370 145
$action.BackColor=C 11 125 140;$action.FlatAppearance.BorderColor=C 50 209 220
$pr=[hashtable]::Synchronized(@{bytes=0;total=0;speed=0;stage=''})
function Progress-UI([int]$percent){$fill.Width=[int]($track.ClientSize.Width*[math]::Min(100,[math]::Max(0,$percent))/100)}
$script:ph='idle';$script:m=$null;$script:j=$null;$script:as=$null;$script:tmp=$null;$script:old=$null
$validator=(Get-Command Validate-Manifest -CommandType Function).Definition
$checkWork={
param($root,$version,$validate)
$ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$response=Invoke-WebRequest -Uri ($root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks) -UseBasicParsing -MaximumRedirection 0 -TimeoutSec 12
if($response.Content.Length -gt 16384){throw 'Manifest too large.'}
$m=$response.Content|ConvertFrom-Json
& ([scriptblock]::Create($validate)) $m ([version]$version)
}
$downloadWork={
param($root,$m,$target,$tmp,$pr)
$ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$before=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
$pr.total=$m.bytes;$request=[Net.HttpWebRequest]::Create($root+'native-releases/'+$m.file)
$request.AllowAutoRedirect=$false;$request.Timeout=15000;$request.ReadWriteTimeout=15000
$response=$null;$stream=$null;$file=$null
try{
$response=$request.GetResponse();if([int]$response.StatusCode -ne 200){throw 'Unexpected download status.'}
if($response.ContentLength -ge 0 -and $response.ContentLength -ne $m.bytes){throw 'Unexpected download size.'}
$stream=$response.GetResponseStream();$file=[IO.File]::Open($tmp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
$buf=New-Object byte[] 65536;$total=0;$clock=[Diagnostics.Stopwatch]::StartNew();$pr.stage='Downloading'
while(($n=$stream.Read($buf,0,$buf.Length)) -gt 0){$total+=$n;if($total -gt $m.bytes -or $clock.Elapsed.TotalSeconds -gt 90){throw 'Download limit exceeded.'};$file.Write($buf,0,$n);$pr.bytes=$total;$pr.speed=[long]($total/[math]::Max(.05,$clock.Elapsed.TotalSeconds))}
}finally{if($file){$file.Dispose()};if($stream){$stream.Dispose()};if($response){$response.Dispose()}}
$pr.stage='Verifying SHA-256'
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
try{Start-Process -FilePath $target;return 'Installed successfully. NOVA ENGINE restarted.'}catch{return 'Installed successfully. Open NOVA ENGINE manually. Backup saved.'}
}
function Clean-Temp{if($script:tmp -and (Test-Path -LiteralPath $script:tmp)){Remove-Item -LiteralPath $script:tmp -Force -ErrorAction SilentlyContinue};$script:tmp=$null}
function Idle-Controls{
$check.Enabled=$true;$close.Enabled=$true;Progress-UI 0
$action.Enabled=($script:ph -eq 'available' -or $script:ph -eq 'verified')
$action.Text=if($script:ph -eq 'verified'){'Install and restart'}else{'Download update'}
}
function Start-Work($phase,$message,[scriptblock]$code,[object[]]$arguments){
$script:ph=$phase;$status.Text=$message;$check.Enabled=$false;$action.Enabled=$false;$close.Enabled=$false;Progress-UI 0;$rate.Text=$message
try{
$script:j=[PowerShell]::Create();[void]$script:j.AddScript($code.ToString())
foreach($arg in $arguments){[void]$script:j.AddArgument($arg)}
$script:as=$script:j.BeginInvoke()
}catch{
if($script:j){$script:j.Dispose()};$script:j=$null;$script:as=$null;Clean-Temp;$script:ph='idle';$status.Text=$_.Exception.Message;Idle-Controls
}
}
function Check-Release{
Clean-Temp;$script:m=$null;$latest.Text='Available version: checking...'
Start-Work 'checking' 'Connecting to GitHub...' $checkWork @($root,$current.ToString(),$validator)
}
$timer=[Windows.Forms.Timer]::new();$timer.Interval=150
$timer.Add_Tick({
if($script:ph -eq 'downloading' -and $pr.total -gt 0){$percent=[int][math]::Floor(100*$pr.bytes/$pr.total);Progress-UI $percent;$rate.Text=('{0} | {1}% | {2:N0}/{3:N0} KiB | {4:N0} KiB/s' -f $pr.stage,$percent,($pr.bytes/1024),($pr.total/1024),($pr.speed/1024))}
if(-not $script:as -or -not $script:as.IsCompleted){return}
$phase=$script:ph
try{
$result=$script:j.EndInvoke($script:as)
if($script:j.Streams.Error.Count){throw $script:j.Streams.Error[0].ToString()}
if($phase -eq 'checking'){
if($result.Count){$script:m=$result[0];$latest.Text='Available version: '+$script:m.version+'  |  '+[math]::Round($script:m.bytes/1024)+' KiB';$status.Text='Update available. Download to verify.';$rate.Text='Ready to download';$script:ph='available'}
else{$latest.Text='Latest version: '+$current;$status.Text='You are up to date.';$rate.Text='No download needed';$script:ph='idle'}
}elseif($phase -eq 'downloading'){
$script:old=[string]$result[0];$script:ph='verified';$status.Text='Download verified: SHA-256, size and x64 header.';$rate.Text='100% | Ready to install'
}elseif($phase -eq 'installing'){
$script:tmp=$null;$script:ph='done';$status.Text=[string]$result[0];$rate.Text='Update complete | Backup saved'
}
}catch{Clean-Temp;$script:ph=if($phase -eq 'downloading' -and $script:m){'available'}else{'idle'};$status.Text='Update failed: '+$_.Exception.Message;$rate.Text='Retry the operation.'}
finally{$script:j.Dispose();$script:j=$null;$script:as=$null;Idle-Controls;if($script:ph -eq 'verified' -or $script:ph -eq 'done'){Progress-UI 100};if($script:ph -eq 'done'){$check.Enabled=$false}}
})
$check.Add_Click({Check-Release})
$action.Add_Click({
if($script:ph -eq 'available'){
$answer=[Windows.Forms.MessageBox]::Show($form,'Download the unsigned release from your NOVA ENGINE repository and verify it?','Confirm download','YesNo','Question')
if($answer -ne [Windows.Forms.DialogResult]::Yes){return}
$script:tmp=$target+'.'+[guid]::NewGuid().ToString('N')+'.download'
$pr.bytes=0;$pr.total=0;$pr.speed=0;$pr.stage='Connecting...'
Start-Work 'downloading' 'Downloading and checking SHA-256...' $downloadWork @($root,$script:m,$target,$script:tmp,$pr)
}elseif($script:ph -eq 'verified'){
$answer=[Windows.Forms.MessageBox]::Show($form,'Save your project, then close the NOVA ENGINE editor normally. Keep this window open. Install the verified update and restart?','Confirm installation','YesNo','Question')
if($answer -ne [Windows.Forms.DialogResult]::Yes){return}
Start-Work 'installing' 'Save your project and close the editor. The updater will wait up to 3 minutes.' $installWork @($engine,$target,$script:tmp,$script:old,$script:m)
}
})
$close.Add_Click({$form.Close()})
$form.Add_FormClosing({param($sender,$e)if($script:as){$e.Cancel=$true}})
$form.Add_Shown({$timer.Start();Check-Release})
try{[void]$form.ShowDialog()}finally{$timer.Stop();$timer.Dispose();Clean-Temp;$form.Dispose();$engine.Dispose()}
