Get-ChildItem -Path 'D:\Mixamo Full Motion Pack for UE5 (FBX)' -Recurse -Filter '*sword_and_shield_idle*.fbx' -ErrorAction SilentlyContinue |
  ForEach-Object { Write-Output $_.FullName }
