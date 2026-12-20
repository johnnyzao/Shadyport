param([int]$Port=19267)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$exe='E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/plate-'+[guid]::NewGuid().ToString('N')))).FullName
$dir
$mutex=[Threading.Mutex]::new($false,'Local\FUGA-Unreal-20261213')
$held=$false
$jobs=@{}
function Start-PlatePeer($role,$travel){
 $shots=(New-Item -ItemType Directory -Path "$dir/$role").FullName
 $argsList='"'+$root+'\Shadyport.uproject" '+$travel+' -game -ShadyportConsumeTest -ConsumeExit -ConsumeShots="'+$shots+'" -RenderOffscreen -windowed -ResX=720 -ResY=405 -ExecCmds="t.MaxFPS 35" -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+$dir+'/'+$role+'-user" -abslog="'+$dir+'/'+$role+'.log"'
 $jobs[$role]=& (Join-Path $PSScriptRoot '../Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList $argsList
}
try {
 try {$held=$mutex.WaitOne(900000)}catch [Threading.AbandonedMutexException] {$held=$true}
 if (!$held){throw 'Unreal queue timeout'}
 if(Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue){throw 'Busy port'}
 Start-PlatePeer solo '/Game/Shadyport/Maps/PortoGaia'
 if(!$jobs.solo.WaitForExit(170000)){throw 'Solo timeout'}
 Start-PlatePeer hostGame "/Game/Shadyport/Maps/PortoGaia?listen -port=$Port -MULTIHOME=127.0.0.1"
 $end=(Get-Date).AddSeconds(100)
 while(!(Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.hostGame.Id -ErrorAction SilentlyContinue)){
 if($jobs.hostGame.HasExited -or (Get-Date) -gt $end){throw 'Host unavailable'}
 Start-Sleep -Milliseconds 500
 }
 Start-PlatePeer remote "127.0.0.1:$Port"
 foreach($role in 'remote','hostGame'){if(!$jobs[$role].WaitForExit(160000)){throw "$role timeout"}}
 foreach($role in $jobs.Keys){if(!(Select-String -Path "$dir/$role.log" -SimpleMatch 'SHADYPORT_TEST PASS consume_pose')){throw "$role failed"}}
}finally{
 foreach($role in $jobs.Keys){
 $p=$jobs[$role]
 if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
 $folder=Join-Path $dir "$role-user"
 if((Test-Path -LiteralPath $folder) -and (Resolve-Path $folder).Path.StartsWith($dir+'\')){Remove-Item -LiteralPath $folder -Recurse -Force}
 }
 if($held){$mutex.ReleaseMutex()};$mutex.Dispose()
}
