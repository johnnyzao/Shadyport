[CmdletBinding()]
param([Parameter(Mandatory)][string]$Run,[int]$FleetOffset=0,[switch]$HeadlessObserver)
$ErrorActionPreference="Stop"
$names="Auroch Sturm","Wind RS","Spark 600","Auroch Koloss","Tartan Mulligan","Stern Kanzler","Nightline Kaiju","Kouki Touge","Sopra Kaido","Rennard Blitz","Proxity Hauler","Ironhorn Goliath"
$zones="Front","Rear","Left","Right"
$roles=if ($HeadlessObserver) {"first"} else {"first","second"}
$report=foreach($role in $roles){
    $samples=@{}
    foreach($line in (Get-Content -LiteralPath "$Run/$role.log")){
        if ($line -match "FLEET_(IDLE|FRAME) step=(\d+) ms=([\d.]+)"){
            $step=[int]$Matches[2]
            if(!$samples.ContainsKey($step)){$samples[$step]=[Collections.Generic.List[double]]::new()}
            $samples[$step].Add([double]$Matches[3])
        }
    }
    foreach($i in 0..(4*$names.Count-1)){
        $step=16*$names.Count+4+2*$i
        $idle=$samples[($step-1)]
        $frames=@($samples[$step] | Sort-Object)
        if($idle.Count -lt 60 -or $frames.Count -lt 60){throw "Incomplete $role step $step"}
        $stats=$frames | Measure-Object -Average -Maximum
        $model=([int][math]::Floor($i/4)+$FleetOffset)%$names.Count
        [pscustomobject]@{
            Client=$role
            Vehicle=$names[$model]
            Target=$names[(($model+1)%$names.Count)]
            Zone=$zones[($i%4)]
            IdleFPS=[math]::Round(1000/($idle|Measure-Object -Average).Average,2)
            ImpactFPS=[math]::Round(1000/$stats.Average,2)
            Frames=$frames.Count
            OverBudget=@($frames|Where-Object {$_ -gt 1000/60}).Count
            P95ms=$frames[([int][math]::Ceiling(.95*$frames.Count)-1)]
            WorstMs=$stats.Maximum
        }
    }
}
$report | Export-Csv "$Run/frames.csv"
Write-Output "Frame windows within 16.67 ms throughout: $(@($report|Where-Object OverBudget -eq 0).Count)/$($report.Count)"
