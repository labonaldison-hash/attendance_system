$path = Join-Path (Split-Path $PSCommandPath -Parent) "Makefile.Release"
$content = Get-Content $path -Raw
$content = $content -replace "(?<=`t)/C/Users/.+?/moc\.exe(?=\s)", '"$&"'
Set-Content $path $content -Force
