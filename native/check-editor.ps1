# Exercise the real editor dialogs with the repository sample on a disposable runner.
param([System.Diagnostics.Process]$App)
$ErrorActionPreference='Stop'
$version=(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -Raw).Trim()
$logName='NOVA_ENGINE_V'+$version.Replace('.','_')+'.log'
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class WorkspaceTest {
  [DllImport("user32.dll")] public static extern IntPtr GetLastActivePopup(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h,int id);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr h,IntPtr prev,string cls,string text);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h,int msg,IntPtr w,string s);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h,int msg,IntPtr w,System.Text.StringBuilder s);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h,System.Text.StringBuilder s,int n);
  [DllImport("user32.dll")] public static extern int GetDlgCtrlID(IntPtr h);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h,ChildProc callback,IntPtr data);
  delegate bool ChildProc(IntPtr hwnd,IntPtr data);
  public static IntPtr EditBox(IntPtr popup) {
    IntPtr found=IntPtr.Zero;
    EnumChildWindows(popup,(h,x)=>{
      var cls=new System.Text.StringBuilder(256);
      GetClassName(h,cls,256);
      if(IsWindowVisible(h)&&IsWindowEnabled(h)&&cls.ToString()=="Edit"){
        found=h;
        if(GetDlgCtrlID(h)==1001 || GetDlgCtrlID(h)==1152) return false;
      }
      return true;
    },IntPtr.Zero);
    return found;
  }
  public static string Describe(IntPtr h) {
    var info=new System.Text.StringBuilder(512);
    SendMessage(h,13,(IntPtr)512,info);
    string result=info.ToString();
    IntPtr child=IntPtr.Zero;
    while ((child=FindWindowEx(h,child,"Static",null))!=IntPtr.Zero) {
      SendMessage(child,13,(IntPtr)512,info);result+=" "+info.ToString();
    }
    return result;
  }
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int mode);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int w,int height,bool repaint);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h,[Out] int[] rect);
}
'@
$window=$App.MainWindowHandle
function Invoke-EditorCommand([int]$id) {
  if (![EditorTest]::PostMessageW($window,273,[IntPtr]$id,[IntPtr]::Zero)) {throw "Command $id failed"}
  Start-Sleep -Milliseconds 450
}
function Invoke-SceneDialog([int]$id,[string]$path,[IntPtr]$owner=$window) {
  Write-Host "File command $id $path (owner $owner)"
  if(![EditorTest]::PostMessageW($owner,273,[IntPtr]$id,[IntPtr]::Zero)){throw "File command $id failed"}
  Start-Sleep -Milliseconds 450
  $field=[IntPtr]::Zero
  for ($i=0;$i -lt 40;$i++){
    $popup=[WorkspaceTest]::GetLastActivePopup($owner)
    if ($popup -ne $owner -and $popup -ne [IntPtr]::Zero) {
      $combo=[WorkspaceTest]::GetDlgItem($popup,1148)
      if ($combo -ne [IntPtr]::Zero) {
        $child=[WorkspaceTest]::FindWindowEx($combo,[IntPtr]::Zero,"ComboBox",$null)
        if ($child -ne [IntPtr]::Zero) { $combo=$child }
        $field=[WorkspaceTest]::FindWindowEx($combo,[IntPtr]::Zero,"Edit",$null)
        if ($field -eq [IntPtr]::Zero) { $field=$combo }
      } else { $field=[WorkspaceTest]::GetDlgItem($popup,1152) }
      if ($field -ne [IntPtr]::Zero) { break }
    }
    Start-Sleep -Milliseconds 200
  }
  if (!$field) { throw "No file field found for command $id" }
  Start-Sleep 1
  $edit=[WorkspaceTest]::EditBox($popup)
  if ($edit -ne [IntPtr]::Zero) { $field=$edit }
  $button=[WorkspaceTest]::GetDlgItem($popup,1)
  if($button -eq [IntPtr]::Zero){throw "No confirmation button for command $id"}
  Write-Host "Dialog $([WorkspaceTest]::Describe($popup)), edit $([WorkspaceTest]::GetDlgCtrlID($field)), button $([WorkspaceTest]::Describe($button))"
  [void][WorkspaceTest]::SendMessage($field,12,[IntPtr]::Zero,$path)
  Start-Sleep -Milliseconds 300
  Write-Host "Path $([WorkspaceTest]::Describe($field))"
  [void][EditorTest]::PostMessageW($button,245,[IntPtr]::Zero,[IntPtr]::Zero)
  for ($wait=0;$wait -lt 35;$wait++) {
    Start-Sleep -Milliseconds 200
    if (![WorkspaceTest]::IsWindowVisible($popup) -and [WorkspaceTest]::GetLastActivePopup($owner) -eq $owner) {return}
    if ($wait -eq 10 -and [WorkspaceTest]::IsWindowVisible($popup)) {
      [void][EditorTest]::PostMessageW($popup,273,[IntPtr]1,$button)
    }
  }
  Get-Content (Join-Path $env:TEMP $logName) | Select-Object -Last 10
  Write-Host ([WorkspaceTest]::Describe([WorkspaceTest]::GetLastActivePopup($owner)))
  throw "File operation $id failed"
}
function Save-EditorCapture([string]$name) {
  $r=New-Object 'int[]' 4
  [void][WorkspaceTest]::GetClientRect($window,$r)
  $bmp=[Drawing.Bitmap]::new($r[2],$r[3])
  $gfx=[Drawing.Graphics]::FromImage($bmp)
  $dc=$gfx.GetHdc()
  try {if (![WorkspaceTest]::PrintWindow($window,$dc,1)){throw 'Window capture failed'}}
  finally {$gfx.ReleaseHdc($dc);$gfx.Dispose()}
  $bmp.Save((Join-Path $pwd "$name.png"),[Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
}
[void][WorkspaceTest]::ShowWindow($window,9)
[void][WorkspaceTest]::MoveWindow($window,0,0,1360,850,$true)
Invoke-SceneDialog 161 (Join-Path $env:RUNNER_TEMP 'nova-gltf/weighted.glb')
Invoke-EditorCommand 162
Start-Sleep 1
Invoke-EditorCommand 165
Start-Sleep -Milliseconds 600
Save-EditorCapture 'imported-rig'
Invoke-EditorCommand 163
Invoke-EditorCommand 164
foreach($marker in 'glTF skeleton animation imported','glTF weighted mesh imported','Imported skinned mesh submitted during preview','Imported rig preview started','Imported rig animation tick passed','Imported animation clip switched','Imported rig preview stopped'){
 if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch $marker -Quiet)){throw "Missing rig trace: $marker"}
}
Invoke-SceneDialog 167 (Join-Path $env:RUNNER_TEMP 'nova-gltf/full-static.glb')
Start-Sleep -Milliseconds 900
foreach($marker in 'Full detail static glTF preview imported','Static preview UVs retained','Full detail static preview submitted'){
 if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch $marker -Quiet)){throw "Missing static preview trace: $marker"}
}
Invoke-EditorCommand 168
# Exercise the native script editor without executing external code.
Invoke-EditorCommand 173
$scriptWin=[WorkspaceTest]::GetLastActivePopup($window)
if($scriptWin -eq $window -or $scriptWin -eq [IntPtr]::Zero){throw 'Script editor did not open'}
$scriptBox=[WorkspaceTest]::GetDlgItem($scriptWin,1800)
if($scriptBox -eq [IntPtr]::Zero){throw 'No script text control'}
[void][WorkspaceTest]::SendMessage($scriptBox,12,[IntPtr]::Zero,"move 0 0 1`r`nrotate 15")
[void][EditorTest]::PostMessageW($scriptWin,273,[IntPtr]1804,[IntPtr]::Zero)
Start-Sleep -Milliseconds 300
[void][EditorTest]::PostMessageW($scriptWin,273,[IntPtr]1805,[IntPtr]::Zero)
Start-Sleep -Milliseconds 300
foreach($marker in 'NOVA script editor opened','NOVA script validated','NOVA script applied'){
 if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch $marker -Quiet)){throw "Missing script trace: $marker"}
}
# Use the same robust file-dialog driver as GLB and scene files, but target
# the script window itself. Unique path avoids overwrite prompts on retries.
$scriptPath=Join-Path $env:RUNNER_TEMP ("nova-script-"+[Guid]::NewGuid().ToString("N")+".nvs")
Invoke-SceneDialog 1803 $scriptPath $scriptWin
if(!(Test-Path -LiteralPath $scriptPath)){throw 'Script file not saved'}
if((Get-Content -LiteralPath $scriptPath -Raw) -notmatch 'rotate 15'){throw 'Wrong saved script contents'}
if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch 'NOVA script saved' -Quiet)){throw 'Missing script save trace'}
# Replace the editor buffer with a clean new document and reopen the saved file.
[void][EditorTest]::PostMessageW($scriptWin,273,[IntPtr]1801,[IntPtr]::Zero)
Start-Sleep -Milliseconds 350
Invoke-SceneDialog 1802 $scriptPath $scriptWin
if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch 'NOVA script opened' -Quiet)){throw 'Missing script open trace'}
if([WorkspaceTest]::Describe($scriptBox) -notmatch 'rotate 15'){throw 'Reopened script text mismatch'}
[void][EditorTest]::PostMessageW($scriptWin,273,[IntPtr]1806,[IntPtr]::Zero)
Start-Sleep -Milliseconds 300
Remove-Item -LiteralPath $scriptPath
Invoke-EditorCommand 67
Save-EditorCapture 'district'
# Exercise the actual custom toolbar hit regions, not just WM_COMMAND.
$r=New-Object 'int[]' 4
[void][WorkspaceTest]::GetClientRect($window,$r)
if($r[2] -lt 1000 -or $r[3] -lt 680){throw 'Expected wide layout'}
$center=[Math]::Max(350,[int][Math]::Floor($r[2]/2)-117)
function Click-Editor([int]$x,[int]$y){
  $xy=[IntPtr](($y -shl 16) -bor ($x -band 65535))
  if(![EditorTest]::PostMessageW($window,513,[IntPtr]1,$xy)){throw 'Editor click failed'}
  if(![EditorTest]::PostMessageW($window,514,[IntPtr]0,$xy)){throw 'Editor release failed'}
  Start-Sleep -Milliseconds 700
}
Click-Editor ($center+41) 60
$App.Refresh()
if($App.MainWindowTitle -notmatch ' PLAY '){throw 'Toolbar Play hit region failed'}
Click-Editor ($center+82+6+74+6+33) 60
$App.Refresh()
if($App.MainWindowTitle -notmatch ' EDIT '){throw 'Toolbar Stop hit region failed'}
# Verify the new workspace tabs using actual click targets.
$modeX=[Math]::Max(310,[int][Math]::Floor($r[2]/2)-185)
Click-Editor ($modeX+42) 18
Click-Editor ($modeX+89+46) 18
Click-Editor ($modeX+186+40) 18
Click-Editor ($modeX+271+36) 18
Save-EditorCapture 'ui-focus'
Click-Editor ($modeX+271+36) 18
Click-Editor ($modeX+42) 18
foreach($marker in 'Studio workspace switched','Studio focus enabled','Studio focus disabled'){
 if(!(Select-String -LiteralPath (Join-Path $env:TEMP $logName) -SimpleMatch $marker -Quiet)){throw "Missing workspace trace: $marker"}
}
[void][WorkspaceTest]::MoveWindow($window,0,0,850,620,$true)
Start-Sleep -Milliseconds 500
Save-EditorCapture 'ui-compact'
[void][WorkspaceTest]::MoveWindow($window,0,0,1360,850,$true)
Start-Sleep -Milliseconds 500
Save-EditorCapture 'ui-wide'
Invoke-SceneDialog 66 (Resolve-Path native/samples/Depot.obj).Path
$scenePath=Join-Path $env:RUNNER_TEMP "harbor-test.bign"
Invoke-SceneDialog 4 $scenePath
if ((Get-Item $scenePath).Length -ne (6668+8+24640*2)) {throw 'Two embedded meshes expected'}
Invoke-EditorCommand 8
Invoke-EditorCommand 19
Invoke-SceneDialog 4 (Join-Path $env:RUNNER_TEMP 'after-undo.bign')
if ((Get-FileHash $scenePath).Hash -ne (Get-FileHash (Join-Path $env:RUNNER_TEMP 'after-undo.bign')).Hash) {throw 'Undo changed mesh scene'}
Invoke-SceneDialog 5 $scenePath
Invoke-EditorCommand 68
Invoke-EditorCommand 75
Start-Sleep 2
Save-EditorCapture 'd3d11-warp'
$log=Join-Path $env:TEMP $logName
if (!(Select-String -LiteralPath $log -SimpleMatch 'D3D11 WARP rendered pixels' -Quiet)) {throw 'D3D11 WARP did not draw geometry'}
Invoke-EditorCommand 78
Start-Sleep 2
Save-EditorCapture 'pbr-metal'
if (!(Select-String -LiteralPath $log -SimpleMatch 'D3D11 PBR material rendered pixels' -Quiet)) {throw 'PBR material did not draw'}
Invoke-EditorCommand 79
Start-Sleep 2
Save-EditorCapture 'pbr-textured'
if (!(Select-String -LiteralPath $log -SimpleMatch 'D3D11 PBR texture rendered pixels' -Quiet)) {throw 'PBR texture did not draw'}
Invoke-SceneDialog 86 (Join-Path $env:RUNNER_TEMP 'nova-texture/sample.png')
Start-Sleep 1
Save-EditorCapture 'imported-texture'
foreach ($marker in 'Texture decoded to RGBA','Imported texture uploaded to D3D11','Imported texture preview frame rendered') {
  if (!(Select-String -LiteralPath $log -SimpleMatch $marker -Quiet)) {throw "Missing texture trace: $marker"}
}
Invoke-EditorCommand 87
Invoke-EditorCommand 76
Invoke-EditorCommand 3
Invoke-EditorCommand 83
$materialScene=Join-Path $env:RUNNER_TEMP 'object-material.bign'
Invoke-SceneDialog 4 $materialScene
$raw=[IO.File]::ReadAllBytes($materialScene)
if($raw.Length -ne 6696 -or [BitConverter]::ToUInt32($raw,6668) -ne 0x324d4742 -or [BitConverter]::ToUInt32($raw,6684) -ne 2){throw 'Object material did not save'}
Invoke-SceneDialog 5 $materialScene
Start-Sleep 2
Save-EditorCapture 'object-materials'
if (!(Select-String -LiteralPath $log -SimpleMatch 'D3D11 mixed object materials submitted and frame rendered' -Quiet)) {throw 'Mixed object materials not submitted'}
Invoke-SceneDialog 5 $scenePath
Invoke-SceneDialog 66 (Join-Path $env:RUNNER_TEMP 'nova-gltf/triangle.glb')
Invoke-SceneDialog 66 (Join-Path $env:RUNNER_TEMP 'nova-gltf/triangle.gltf')
Invoke-SceneDialog 66 (Join-Path $env:RUNNER_TEMP 'nova-gltf/external.gltf')
$gltfScene=Join-Path $env:RUNNER_TEMP 'gltf-import.bign'
Invoke-SceneDialog 4 $gltfScene
if((Get-Item $gltfScene).Length -ne (6668+8+24640*5)){throw 'Expected five embedded mesh assets'}
Invoke-SceneDialog 5 $gltfScene
Save-EditorCapture 'gltf-import'
if(@(Select-String -LiteralPath $log -SimpleMatch 'glTF geometry imported').Count -lt 3){throw 'glTF import markers missing'}
Invoke-EditorCommand 74
Start-Sleep 2
Save-EditorCapture 'd3d11-hardware-or-fallback'
Invoke-EditorCommand 73
Invoke-EditorCommand 2
Start-Sleep 4
Save-EditorCapture 'profile'
Invoke-EditorCommand 2
Invoke-EditorCommand 65
Start-Sleep 1
Save-EditorCapture 'quest'
Invoke-EditorCommand 2
Get-Content (Join-Path $env:TEMP $logName) | Select-Object -Last 22
