# Lanza el juego en el Vita3K de ESTE proyecto (work\vita3k), espera a que llegue al frame pedido y lo cierra. Solo cierra el proceso que abre.
# Uso: pwsh tools\vita3k.ps1 [-Frames 600] [-Foto 100] [-Pulsa guion] [-Partida carpeta] [-Segundos 100] [-Huellas] [-Verboso] [-Dejar]
param([int]$Frames = 600, [int]$Foto = 0, [string]$Pulsa = '', [string]$Partida = '', [int]$Segundos = 100, [switch]$Huellas, [switch]$Verboso, [switch]$Dejar)
$ErrorActionPreference = 'Stop'; $r = Split-Path $PSScriptRoot; $v = "$r\work\vita3k"; $d = "$v\fs\ux0\data\flynn"; New-Item -ItemType Directory -Force "$d\guardar" | Out-Null
foreach ($n in 'registro.txt', 'huella.txt', 'pulsa.txt', 'huellas', 'verboso', 'tope.txt') { if (Test-Path "$d\$n") { Remove-Item "$d\$n" } }
foreach ($n in 'fotos', 'guardar', 'guardar_pruebas') { if (Test-Path "$d\$n") { Get-ChildItem "$d\$n" | Remove-Item -Recurse } }
if ($Partida) { $g = "$d\$(if ($Pulsa) { 'guardar_pruebas' } else { 'guardar' })"; New-Item -ItemType Directory -Force $g | Out-Null; Copy-Item "$Partida\*" $g -Recurse }
if ($Pulsa) { [IO.File]::WriteAllText("$d\pulsa.txt", $Pulsa) }; if ($Huellas) { New-Item "$d\huellas" | Out-Null }; if ($Verboso) { [IO.File]::WriteAllText("$d\verboso", $(if ($env:TRAZA) { '2' } else { '' })) }
if ($Frames) { [IO.File]::WriteAllText("$d\tope.txt", "$Frames $Foto") }
$p = Start-Process "$v\emu\Vita3K.exe" -ArgumentList '--frontend', 'sdl', '-c', "`"$v\config.yml`"", '-r', 'FLYN00001' -WorkingDirectory "$v\emu" -PassThru -RedirectStandardOutput "$v\salida.log" -RedirectStandardError "$v\error.log"
$t = Get-Date; $fin = $false; $visto = -1; $quieto = Get-Date
while (((Get-Date) - $t).TotalSeconds -lt $Segundos -and -not $p.HasExited -and -not $fin) { Start-Sleep -Milliseconds 500; if (Test-Path "$d\registro.txt") { $s = [IO.File]::Open("$d\registro.txt", 'Open', 'Read', 'ReadWrite'); $x = (New-Object IO.StreamReader $s).ReadToEnd(); $s.Close(); if ($x -match '(?m)^FIN codigo') { $fin = $true } } }
"tiempo {0:n1} s, {1}" -f ((Get-Date) - $t).TotalSeconds, $(if ($p.HasExited) { $(if ($fin -or $p.ExitCode -eq 0 -and (Select-String -Quiet 'FIN' "$d\registro.txt")) { 'terminado' } else { "SE CERRO SOLO ($($p.ExitCode))" }) } elseif ($fin) { 'terminado' } else { 'sin terminar' })
if ($Dejar -and -not $p.HasExited) { "sigue abierto, PID $($p.Id)" } elseif (-not $p.HasExited) { Start-Sleep -Milliseconds 500; if (-not $p.HasExited) { Stop-Process -Id $p.Id -ErrorAction SilentlyContinue } }
if (Test-Path "$d\registro.txt") { Get-Content "$d\registro.txt" -Tail 40 } else { 'SIN REGISTRO' }
