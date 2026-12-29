# The plugin should not import functions which are missing in Windows 7, otherwise it can't be loaded there
# usage: check_win7.ps1 <dumpbin.exe> <plugin.dll> <name>
param($dumpbin, $dll, $name)
$imports = & $dumpbin /nologo /imports $dll |
  Select-String '^\s+([0-9A-F]+\s+)?[0-9A-F]+\s+([A-Za-z_]\w+)$' | ForEach-Object { $_.Matches[0].Groups[2].Value }
"$($imports.Count) imports"
"::notice title=$name imports::$(($imports | Sort-Object -Unique) -join ' ')"
if ($imports -notcontains 'GetProcAddress') { throw 'Unable to parse imports' }
$missing = 'GetSystemTimePreciseAsFileTime', 'WaitOnAddress', 'WakeByAddressSingle', 'WakeByAddressAll', 'CreateFile2',
  'GetOverlappedResultEx', 'GetCurrentThreadStackLimits', 'SetThreadDescription', 'GetThreadDescription', 'GetTempPath2W',
  'InitializeSynchronizationBarrier', 'EnterSynchronizationBarrier', 'PrefetchVirtualMemory', 'IsWow64Process2',
  'VirtualAlloc2', 'MapViewOfFile3', 'GetDpiForWindow', 'GetDpiForSystem', 'GetSystemMetricsForDpi', 'ProcessPrng',
  'QueryInterruptTime', 'QueryUnbiasedInterruptTimePrecise', 'LoadPackagedLibrary', 'GetPackageFamilyName'
$bad = $imports | Where-Object { $missing -contains $_ }
if ($bad) { throw "Not available in Windows 7: $bad" }
