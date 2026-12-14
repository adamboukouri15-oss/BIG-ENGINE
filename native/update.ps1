$ErrorActionPreference='Stop'
$versionText='@NOVA_VERSION@'
if($versionText.StartsWith('@')){
if($args -notcontains '-SelfTest'){throw 'Use the embedded Update Center.'}
$versionText=(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -Raw).Trim()
}
$current=[version]$versionText
$root='https://raw.githubusercontent.com/adamboukouri15-oss/NOVA-ENGINE/main/'
$repo='adamboukouri15-oss/NOVA-ENGINE'
function Stable($m){
if($m.product -cne 'BIG ENGINE Native' -or [string]$m.version -notmatch '^\d{1,5}\.\d{1,5}\.\d{1,5}$' -or $m.file -cne ('BIG_ENGINE_'+$m.version+'.exe') -or [string]$m.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or [long]$m.bytes -lt 1024 -or [long]$m.bytes -gt 20971520){throw 'Invalid stable metadata'}
[string]$m.version
}
function Select-Package($releases,$runs){
$best=$null
foreach($r in $releases){
if($r.draft -ne $false -or $r.prerelease -ne $true -or [string]$r.tag_name -cnotmatch '^dev-v(\d{1,5}\.\d{1,5}\.\d{1,5})-([a-f0-9]{40})$'){continue}
$v=[version]$Matches[1];$sha=$Matches[2]
if($r.target_commitish -cne $sha){continue}
$run=$runs|Where-Object {$_.head_sha -ceq $sha -and $_.head_branch -ceq 'dev/release-channel' -and $_.path -ceq '.github/workflows/native-dev.yml' -and $_.status -ceq 'completed' -and $_.conclusion -ceq 'success'}|Select-Object -First 1
if(!$run){continue}
$name='NOVA-ENGINE-V'+$v+'-DEV-'+$sha+'.zip'
$url='https://github.com/adamboukouri15-oss/NOVA-ENGINE/releases/download/'+$r.tag_name+'/'+$name
foreach($a in $r.assets){
if($a.name -cne $name -or $a.browser_download_url -cne $url -or $a.state -cne 'uploaded' -or [string]$a.digest -notmatch '^sha256:[a-fA-F0-9]{64}$' -or [long]$a.size -lt 1 -or [long]$a.size -gt 20971520){continue}
if(!$best -or $v -gt [version]$best.version){$best=[pscustomobject]@{version=$v.ToString();name=$name;url=$url;bytes=[long]$a.size;digest=([string]$a.digest).Substring(7)}}
}
}
$best
}
function Test-Package($path,$bytes,$digest){
if([string]$digest -notmatch '^[a-fA-F0-9]{64}$' -or $bytes -lt 1 -or $bytes -gt 20971520){return $false}
$f=[IO.File]::Open($path,'Open','Read','Read')
try{if($f.Length -ne $bytes){return $false};$h=[Security.Cryptography.SHA256]::Create()
try{return ([BitConverter]::ToString($h.ComputeHash($f)).Replace('-','') -ieq $digest)}finally{$h.Dispose()}}finally{$f.Dispose()}
}
function Allowed-Url([uri]$u){
$u.IsAbsoluteUri -and $u.Scheme -ceq 'https' -and $u.IsDefaultPort -and !$u.UserInfo -and $u.Host -cin @('github.com','release-assets.githubusercontent.com','objects.githubusercontent.com')
}
function Download-Package($pkg,$dest,$progress,$test,$allow){
$ErrorActionPreference='Stop';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
if($pkg.bytes -lt 1 -or $pkg.bytes -gt 20971520 -or [IO.Path]::GetExtension($dest) -ine '.zip' -or [IO.File]::Exists($dest)){throw 'Choose a new ZIP file.'}
$temp=$dest+'.'+[guid]::NewGuid().ToString('N')+'.partial'
$response=$null;$stream=$null;$file=$null
try{
$u=[uri]$pkg.url
for($hop=0;$hop -lt 5;$hop++){
if(!(& $allow $u)){throw 'Unexpected download host.'}
$q=[Net.HttpWebRequest]::Create($u);$q.AllowAutoRedirect=$false;$q.UserAgent='NOVA-ENGINE';$q.Timeout=12000;$q.ReadWriteTimeout=12000
$response=$q.GetResponse()
if([int]$response.StatusCode -in @(301,302,303,307,308)){
$next=$response.Headers['Location'];$response.Dispose();$response=$null
if(!$next){throw 'Missing redirect.'};$u=[uri]::new($u,$next);continue
}
break
}
if(!$response -or [int]$response.StatusCode -ne 200 -or ($response.ContentLength -ge 0 -and $response.ContentLength -ne $pkg.bytes)){throw 'Unexpected download response.'}
$stream=$response.GetResponseStream();$file=[IO.File]::Open($temp,'CreateNew','Write','None');$buf=New-Object byte[] 32768
$total=0L
while(($n=$stream.Read($buf,0,$buf.Length)) -gt 0){
if($progress.cancel){throw 'Cancelled.'}
$total+=$n;if($total -gt $pkg.bytes){throw 'Package too large.'}
$file.Write($buf,0,$n);$progress.bytes=$total
}
$file.Dispose();$file=$null
if(!(& $test $temp $pkg.bytes $pkg.digest)){throw 'Checksum or size mismatch.'}
Set-Content -LiteralPath $temp -Stream Zone.Identifier -Value '[ZoneTransfer]','ZoneId=3' -Encoding Ascii
if((Get-Content -LiteralPath $temp -Stream Zone.Identifier -Raw) -notmatch 'ZoneId=3'){throw 'Internet zone marking failed.'}
[IO.File]::Move($temp,$dest)
try{if((Get-Content -LiteralPath $dest -Stream Zone.Identifier -Raw) -notmatch 'ZoneId=3'){throw 'Zone missing'}}catch{[IO.File]::Delete($dest);throw}
$dest
}finally{
if($file){$file.Dispose()};if($stream){$stream.Dispose()};if($response){$response.Dispose()}
if([IO.File]::Exists($temp)){[IO.File]::Delete($temp)}
}
}
if($args -contains '-SelfTest'){
$sha='a'*40;$tag='dev-v9.2.3-'+$sha;$name='NOVA-ENGINE-V9.2.3-DEV-'+$sha+'.zip'
$run=[pscustomobject]@{head_sha=$sha;head_branch='dev/release-channel';path='.github/workflows/native-dev.yml';status='completed';conclusion='success'}
$a=[pscustomobject]@{name=$name;browser_download_url=('https://github.com/'+$repo+'/releases/download/'+$tag+'/'+$name);state='uploaded';digest=('sha256:'+('a'*64));size=3}
$r=[pscustomobject]@{draft=$false;prerelease=$true;tag_name=$tag;target_commitish=$sha;assets=@($a)}
if((Select-Package @($r) @($run)).version -ne '9.2.3'){throw 'Selection failed'}
$run.conclusion='failure';if(Select-Package @($r) @($run)){throw 'Failed run accepted'};$run.conclusion='success'
$r.draft=$true;if(Select-Package @($r) @($run)){throw 'Draft accepted'};$r.draft=$false
$old=$a.browser_download_url;$a.browser_download_url='https://example.invalid/x.zip';if(Select-Package @($r) @($run)){throw 'Wrong URL accepted'};$a.browser_download_url=$old
if(!(Allowed-Url ([uri]'https://release-assets.githubusercontent.com/x')) -or (Allowed-Url ([uri]'http://github.com/x')) -or (Allowed-Url ([uri]'https://github.com.example.invalid/x'))){throw 'URL validation failed'}
$tmp=[IO.Path]::GetTempFileName()
try{[IO.File]::WriteAllBytes($tmp,[byte[]](97,98,99));$hash='ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad'
if(!(Test-Package $tmp 3 $hash) -or (Test-Package $tmp 2 $hash) -or (Test-Package $tmp 3 ('0'*64))){throw 'Hash validation failed'}}finally{Remove-Item -LiteralPath $tmp -Force}
if((Stable ([pscustomobject]@{product='BIG ENGINE Native';version='8.6.1';file='BIG_ENGINE_8.6.1.exe';sha256=('a'*64);bytes=312832})) -ne '8.6.1'){throw 'Stable check failed'}
'Release and package tests passed';return
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form=New-Object Windows.Forms.Form
$form.Text='NOVA ENGINE | Update Center';$form.ClientSize=[Drawing.Size]::new(640,405);$form.StartPosition='CenterScreen';$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
$form.BackColor=[Drawing.Color]::FromArgb(16,18,27);$form.ForeColor=[Drawing.Color]::White;$form.Font=[Drawing.Font]::new('Segoe UI',10)
function Label($t,$x,$y,$w,$h){$l=New-Object Windows.Forms.Label;$l.Text=$t;$l.SetBounds($x,$y,$w,$h);$form.Controls.Add($l);$l}
function Button($t,$x,$w){$b=New-Object Windows.Forms.Button;$b.Text=$t;$b.SetBounds($x,347,$w,40);$b.FlatStyle='Flat';$form.Controls.Add($b);$b}
$t=Label 'NOVA ENGINE / UPDATE CENTER' 24 18 592 40;$t.Font=[Drawing.Font]::new('Segoe UI',21,[Drawing.FontStyle]::Bold);$t.ForeColor=[Drawing.Color]::FromArgb(163,140,255)
$installed=Label ('Installed DEV: '+$current) 24 76 592 26
$latest=Label 'Stable: checking...' 24 108 592 26
$dev=Label 'Public DEV: checking...' 24 140 592 26
$status=Label 'Connecting...' 24 178 592 64
$bar=New-Object Windows.Forms.ProgressBar;$bar.SetBounds(24,249,592,20);$form.Controls.Add($bar)
$note=Label 'Unsigned ZIP. No automatic installation or execution. Keep security protections enabled.' 24 280 592 60
$check=Button 'Check again' 24 145;$download=Button 'Download ZIP' 185 270;$download.Enabled=$false;$close=Button 'Close' 471 145
$script:job=$null;$script:pending=$null;$script:pkg=$null;$script:mode='';$script:progress=[hashtable]::Synchronized(@{bytes=0L;cancel=$false})
function Start-Task($code,$parameters,$mode){
$script:mode=$mode;$check.Enabled=$false;$download.Enabled=$false
$script:job=[PowerShell]::Create();[void]$script:job.AddScript($code)
foreach($p in $parameters){[void]$script:job.AddArgument($p)}
$script:pending=$script:job.BeginInvoke()
}
$checkCode={
param($root,$repo,$stable,$select)
$ErrorActionPreference='Stop';[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$out=[pscustomobject]@{stable='unavailable';pkg=$null;error=$false}
try{$s=Invoke-RestMethod -Uri ($root+'native-latest.json?check='+[DateTime]::UtcNow.Ticks) -MaximumRedirection 0 -TimeoutSec 8;$out.stable=& ([scriptblock]::Create($stable)) $s}catch{}
try{$api='https://api.github.com/repos/'+$repo
$releases=Invoke-RestMethod -Uri ($api+'/releases?per_page=20') -UserAgent 'NOVA-ENGINE' -MaximumRedirection 0 -TimeoutSec 8
$runs=Invoke-RestMethod -Uri ($api+'/actions/runs?per_page=50') -UserAgent 'NOVA-ENGINE' -MaximumRedirection 0 -TimeoutSec 8
$out.pkg=& ([scriptblock]::Create($select)) $releases $runs.workflow_runs}catch{$out.error=$true}
$out
}
function Check-Release{
if($script:job){return};$script:pkg=$null;$bar.Value=0;$status.Text='Checking release channel...'
Start-Task $checkCode.ToString() @($root,$repo,(Get-Command Stable).Definition,(Get-Command Select-Package).Definition) 'check'
}
$download.Add_Click({
if(!$script:pkg -or $script:job){return}
$d=New-Object Windows.Forms.SaveFileDialog;$d.Filter='ZIP package (*.zip)|*.zip';$d.FileName=$script:pkg.name;$d.OverwritePrompt=$true
try{if($d.ShowDialog() -ne 'OK'){return};$dest=$d.FileName}finally{$d.Dispose()}
if([IO.File]::Exists($dest)){$status.Text='Choose a new filename.';return}
$script:progress.bytes=0;$script:progress.cancel=$false;$bar.Value=0;$status.Text='Downloading ZIP...'
$code={param($pkg,$dest,$progress,$download,$test,$allow) & ([scriptblock]::Create($download)) $pkg $dest $progress ([scriptblock]::Create($test)) ([scriptblock]::Create($allow))}
Start-Task $code.ToString() @($script:pkg,$dest,$script:progress,(Get-Command Download-Package).Definition,(Get-Command Test-Package).Definition,(Get-Command Allowed-Url).Definition) 'download'
})
$timer=New-Object Windows.Forms.Timer;$timer.Interval=150
$timer.Add_Tick({
if(!$script:pending){return}
if($script:mode -eq 'download' -and $script:pkg){$bar.Value=[int][Math]::Min(100,100*$script:progress.bytes/$script:pkg.bytes);$status.Text='Downloading: '+$bar.Value+'%'}
if(!$script:pending.IsCompleted){return}
try{$r=$script:job.EndInvoke($script:pending);if($script:job.Streams.Error.Count -or $r.Count -ne 1){throw 'Operation failed'}
if($script:mode -eq 'check'){
$latest.Text='Stable: '+$r[0].stable;$script:pkg=$r[0].pkg
if($r[0].error){$dev.Text='Public DEV: unavailable';$status.Text='Release check failed. Retry.'}
elseif(!$script:pkg){$dev.Text='Public DEV: none';$status.Text='No tested public package found.'}
else{$dev.Text='Public DEV: '+$script:pkg.version;$status.Text=if([version]$script:pkg.version -gt $current){'New version available.'}else{'No newer public DEV found.'}}
}else{$bar.Value=100;$status.Text='ZIP saved; SHA-256 verified. Unsigned, not installed.'}
}catch{$status.Text='Operation failed. No install.'}
finally{$script:job.Dispose();$script:job=$null;$script:pending=$null;$check.Enabled=$true;$download.Enabled=($null -ne $script:pkg -and [version]$script:pkg.version -gt $current)}
})
$check.Add_Click({Check-Release});$close.Add_Click({$form.Close()})
$form.Add_Shown({$timer.Start();Check-Release})
try{[void]$form.ShowDialog()}finally{$timer.Stop();$timer.Dispose();if($script:job){$script:progress.cancel=$true;$script:job.Stop();$script:job.Dispose()};$form.Dispose()}
