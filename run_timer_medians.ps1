# Runs build\compare.exe 10 times and writes the median of each timing
# to Notes\timer-medians.md.
#
# Each compare run already reports the median of its own 10 timed encrypts.
# This script takes the median of those 10 reported medians, for the CPU,
# the GPU end-to-end time, and the GPU kernel time, on every image size.

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

$compare = Join-Path $root "build\compare.exe"
if (-not (Test-Path $compare)) {
    Write-Error "build\compare.exe was not found. Build the project first."
}

$runs = 10
$byImage = @{}
$gpuLine = ""
$cudaLine = ""
$buildLine = ""

for ($i = 1; $i -le $runs; $i++) {
    Write-Host "Run $i of $runs"
    $output = & $compare
    if ($LASTEXITCODE -ne 0) {
        Write-Error "compare failed on run $i"
    }

    $inSummary = $false
    foreach ($line in $output) {
        if ($gpuLine -eq "" -and $line -like "GPU:*") { $gpuLine = $line }
        if ($cudaLine -eq "" -and $line -like "CUDA:*") { $cudaLine = $line }
        if ($buildLine -eq "" -and $line -like "Build:*") { $buildLine = $line }

        if ($line -like "Summary*") {
            $inSummary = $true
            continue
        }
        if (-not $inSummary) { continue }
        if ($line -like "image*") { continue }
        if ($line.Trim() -eq "") { continue }

        # name can contain spaces, so read the numeric columns from the right.
        $parts = $line -split "\s+" | Where-Object { $_ -ne "" }
        if ($parts.Count -lt 7) { continue }
        $kernel = [double]$parts[-2]
        $gpu = [double]$parts[-3]
        $cpu = [double]$parts[-4]
        $bytes = $parts[-5]
        $size = $parts[-6]
        $name = ($parts[0..($parts.Count - 7)] -join " ")

        if (-not $byImage.ContainsKey($name)) {
            $byImage[$name] = @{
                size = $size
                bytes = $bytes
                cpu = New-Object System.Collections.Generic.List[double]
                gpu = New-Object System.Collections.Generic.List[double]
                kernel = New-Object System.Collections.Generic.List[double]
            }
        }
        $byImage[$name].cpu.Add($cpu)
        $byImage[$name].gpu.Add($gpu)
        $byImage[$name].kernel.Add($kernel)
    }
}

function Get-Median([System.Collections.Generic.List[double]] $values) {
    $sorted = $values | Sort-Object
    $n = $sorted.Count
    if ($n -eq 0) { return $null }
    if ($n % 2 -eq 1) { return $sorted[[int]($n / 2)] }
    return ($sorted[$n / 2 - 1] + $sorted[$n / 2]) / 2.0
}

$order = @("small (synthetic)", "medium (synthetic)", "large (synthetic)")
$extra = $byImage.Keys | Where-Object { $order -notcontains $_ } | Sort-Object
$order = $order + $extra

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("# Timer medians")
$lines.Add("")
$lines.Add("``build\compare.exe`` was run $runs times. Each run already reports the median of its own 10 timed encrypts, after one discarded warm-up. The numbers below are the median of those $runs reported medians.")
$lines.Add("")
if ($gpuLine -ne "") { $lines.Add($gpuLine) }
if ($cudaLine -ne "") { $lines.Add($cudaLine) }
if ($buildLine -ne "") { $lines.Add($buildLine) }
$lines.Add("")
$lines.Add("Times are milliseconds. Speedup is the CPU median divided by the GPU end-to-end median.")
$lines.Add("")
$lines.Add("| Image | Size | CPU ms | GPU end-to-end ms | GPU kernel ms | Speedup |")
$lines.Add("|---|---|---:|---:|---:|---:|")

foreach ($name in $order) {
    if (-not $byImage.ContainsKey($name)) { continue }
    $row = $byImage[$name]
    if ($row.cpu.Count -ne $runs) {
        Write-Error "Expected $runs results for $name, found $($row.cpu.Count)"
    }
    $cpu = Get-Median $row.cpu
    $gpu = Get-Median $row.gpu
    $kernel = Get-Median $row.kernel
    $speedup = if ($gpu -gt 0) { $cpu / $gpu } else { 0 }
    $lines.Add(("| {0} | {1} | {2:N3} | {3:N3} | {4:N3} | {5:N1}x |" -f $name, $row.size, $cpu, $gpu, $kernel, $speedup))
}

$out = Join-Path $root "Notes\timer-medians.md"
[System.IO.File]::WriteAllLines($out, $lines)
Write-Host "Wrote $out"
$lines | ForEach-Object { Write-Host $_ }
