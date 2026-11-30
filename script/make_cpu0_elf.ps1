# ---------------------------------------------------------------------------
# make_cpu0_elf.ps1  -  e2 studio post-build step (FSP 1.3.0+RSIP, CM33 and RSIPCore)
#
# fsp_rsip.ld links CPU0 and the RSIP core into ONE ELF whose entry point is
# Reset_Handler_RSIP (CPU1). The FSP UM (RSIP-M30A support, "Linker and Entry
# Point Configuration for Multi-Core Execution") loads a second copy for CPU0
# whose entry point is the CPU0 Reset_Handler. This script makes that copy:
#     <Project>.elf  ->  <Project>_CPU0.elf  (entry = Reset_Handler)
#
# Post-build steps (C/C++ Build > Settings > Build Steps > Post-build steps):
#   powershell -NoProfile -ExecutionPolicy Bypass -File "${ProjDirPath}/script/make_cpu0_elf.ps1" "${ProjName}"
# (runs in the build folder, e.g. Debug/, where arm-none-eabi-* are on PATH)
# ---------------------------------------------------------------------------
param([Parameter(Mandatory = $true)][string]$ProjName)

$ErrorActionPreference = "Stop"
$elf  = "$ProjName.elf"
$cpu0 = "${ProjName}_CPU0.elf"

if (-not (Test-Path $elf)) { Write-Error "make_cpu0_elf: $elf not found in $(Get-Location)"; exit 1 }

$line = & arm-none-eabi-nm $elf | Select-String -Pattern '\sT\sReset_Handler$' | Select-Object -First 1
if (-not $line) { Write-Error "make_cpu0_elf: symbol Reset_Handler not found"; exit 1 }

$addr = ($line.ToString().Trim() -split '\s+')[0]
# Thumb entry: set bit 0 like the linker does for <Project>.elf (Reset_Handler_RSIP = 0x...E1)
$addr = "{0:x8}" -f ([Convert]::ToUInt32($addr, 16) -bor 1)
# Option bytes: the E2 GDB server refuses to download them ("write-prohibited
# memory area" -> Load failed, both CSA 0x4012_13xx and RSIP_OPBT 0x4012_2700).
# So they are exported to <Project>_OPBT.mot (write with RFP) and removed from
# both ELFs that the debugger loads.
# (objcopy may warn "empty loadable segment" on stderr: harmless)
$ErrorActionPreference = "Continue"
$opbt = "${ProjName}_OPBT.mot"
& arm-none-eabi-objcopy -O srec --srec-forceS3 -j .OPBT0_top -j .rsip_opbt $elf $opbt
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& arm-none-eabi-objcopy "--set-start=0x$addr" --remove-section=.OPBT0_top --remove-section=.rsip_opbt $elf $cpu0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& arm-none-eabi-objcopy --remove-section=.OPBT0_top --remove-section=.rsip_opbt $elf
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "make_cpu0_elf: option bytes -> $opbt (RFP), removed from $elf / $cpu0"

$rsip = & arm-none-eabi-nm $elf | Select-String -Pattern '\sT\sReset_Handler_RSIP$' | Select-Object -First 1
Write-Host "make_cpu0_elf: $cpu0 entry = 0x$addr (Reset_Handler, CPU0)"
if ($rsip) { Write-Host ("make_cpu0_elf: $elf  entry = 0x" + (($rsip.ToString().Trim() -split '\s+')[0]) + " (Reset_Handler_RSIP, CPU1)") }
exit 0
