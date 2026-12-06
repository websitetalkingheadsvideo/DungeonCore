$src = 'D:\Mixamo Full Motion Pack for UE5 (FBX)'
$out = 'E:\Dungeon Core\tmp\idles.txt'
Get-ChildItem -Path $src -Recurse -Filter '*idle*.fbx' -ErrorAction SilentlyContinue |
  Select-Object -ExpandProperty Name -Unique |
  Sort-Object |
  Set-Content -Path $out -Encoding UTF8
(Get-Content $out).Count
