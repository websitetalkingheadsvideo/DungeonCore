$path = 'D:\DungeonCore\Cleric.Fbx'
$fi = Get-Item $path
Write-Output ("file=" + $fi.Name + " bytes=" + $fi.Length + " mtime=" + $fi.LastWriteTime)
$bytes = [System.IO.File]::ReadAllBytes($path)
$txt = [System.Text.Encoding]::ASCII.GetString($bytes)
foreach ($k in @('AnimStack','AnimLayer','Sword_And_Shield','Idle','Calibration','Open A','TempMotion')) {
  $c = ([regex]::Matches($txt, [regex]::Escape($k))).Count
  Write-Output ("count " + $k + " = " + $c)
}
Write-Output "--- AnimStack context ---"
$ms = [regex]::Matches($txt, '.{0,20}AnimStack.{0,60}')
$n = 0
foreach ($m in $ms) {
  Write-Output ($m.Value -replace '[^\x20-\x7E]','.')
  $n = $n + 1
  if ($n -ge 12) { break }
}
