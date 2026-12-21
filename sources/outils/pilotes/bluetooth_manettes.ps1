# HP Enhanced Collection — Bluetooth pour « Accio Manettes » (HPEC, 2026-12-02 ; outils\manettes.py).
# Interface d'appairage de Windows 10 / 11 (Windows.Devices.*), sans passer par les Paramètres de Windows.
#   -Action etat      : la carte Bluetooth (présente, allumée) et les manettes déjà associées
#   -Action allumer   : allume la carte (seulement sur un clic du joueur dans Accio Manettes)
#   -Action chercher  : appareils Bluetooth DISPONIBLES (pas encore associés), classiques et basse consommation
#   -Action associer -Id <identifiant> : associe l'appareil choisi (Windows installe ensuite son pilote)
# Sortie : un objet JSON sur la sortie standard.
param([string]$Action = "etat", [string]$Id = "")
$ErrorActionPreference = "Stop"
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$asTask = ([System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
  $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' })[0]
function Attendre($op, [Type]$t) { $task = $asTask.MakeGenericMethod($t).Invoke($null, @($op)); $task.Wait(-1) | Out-Null; $task.Result }
[Windows.Devices.Enumeration.DeviceInformation, Windows.Devices.Enumeration, ContentType = WindowsRuntime] | Out-Null
[Windows.Devices.Bluetooth.BluetoothDevice, Windows.Devices.Bluetooth, ContentType = WindowsRuntime] | Out-Null
[Windows.Devices.Bluetooth.BluetoothLEDevice, Windows.Devices.Bluetooth, ContentType = WindowsRuntime] | Out-Null
[Windows.Devices.Radios.Radio, Windows.Devices.Radios, ContentType = WindowsRuntime] | Out-Null

function Sortir($o) { $o | ConvertTo-Json -Depth 4 -Compress; exit 0 }
function Radio() {
  $l = Attendre ([Windows.Devices.Radios.Radio]::GetRadiosAsync()) ([System.Collections.Generic.IReadOnlyList[Windows.Devices.Radios.Radio]])
  $l | Where-Object { $_.Kind -eq [Windows.Devices.Radios.RadioKind]::Bluetooth } | Select-Object -First 1
}
# manette ? classe d'appareil Bluetooth « Périphérique » (majeure 5) avec sous-classe manette / joystick, apparence
# BLE « HID manette » (0x03C4 / 0x03C3), ou nom connu
$PROPS = [string[]]@("System.Devices.Aep.Bluetooth.Cod.Major", "System.Devices.Aep.Bluetooth.Cod.Minor",
  "System.Devices.Aep.Bluetooth.Le.Appearance", "System.Devices.Aep.DeviceAddress", "System.Devices.Aep.IsConnected")
function Manette($d) {
  $maj = $d.Properties["System.Devices.Aep.Bluetooth.Cod.Major"]; $min = $d.Properties["System.Devices.Aep.Bluetooth.Cod.Minor"]
  $app = $d.Properties["System.Devices.Aep.Bluetooth.Le.Appearance"]
  if ($maj -eq 5 -and $min -ne $null -and (($min -band 0x0F) -in 1, 2)) { return $true }
  if ($app -eq 0x03C4 -or $app -eq 0x03C3) { return $true }
  return [bool]($d.Name -match "controller|manette|gamepad|dualsense|dualshock|xbox|joy-con|pro controller|wireless")
}
function Liste($sel) {
  $l = Attendre ([Windows.Devices.Enumeration.DeviceInformation]::FindAllAsync($sel, $PROPS)) ([Windows.Devices.Enumeration.DeviceInformationCollection])
  foreach ($d in $l) { if ($d.Name) { [pscustomobject]@{ id = $d.Id; nom = $d.Name; manette = (Manette $d)
    connectee = [bool]$d.Properties["System.Devices.Aep.IsConnected"] } } }
}
try {
  $r = Radio
  if ($Action -eq "etat") {
    if (-not $r) { Sortir @{ ok = $true; carte = $false } }
    $assoc = @()
    if ($r.State -eq [Windows.Devices.Radios.RadioState]::On) {
      $assoc = @(Liste ([Windows.Devices.Bluetooth.BluetoothDevice]::GetDeviceSelectorFromPairingState($true))) +
               @(Liste ([Windows.Devices.Bluetooth.BluetoothLEDevice]::GetDeviceSelectorFromPairingState($true)))
    }
    Sortir @{ ok = $true; carte = $true; allumee = ($r.State -eq [Windows.Devices.Radios.RadioState]::On); associees = @($assoc | Where-Object { $_.manette }) }
  }
  if (-not $r) { Sortir @{ ok = $false; texte = "Aucune carte Bluetooth sur ce PC." } }
  if ($Action -eq "allumer") {
    $acces = Attendre ([Windows.Devices.Radios.Radio]::RequestAccessAsync()) ([Windows.Devices.Radios.RadioAccessStatus])
    $s = Attendre ($r.SetStateAsync([Windows.Devices.Radios.RadioState]::On)) ([Windows.Devices.Radios.RadioAccessStatus])
    Sortir @{ ok = ($s -eq [Windows.Devices.Radios.RadioAccessStatus]::Allowed); acces = "$acces"; resultat = "$s" }
  }
  if ($r.State -ne [Windows.Devices.Radios.RadioState]::On) { Sortir @{ ok = $false; eteinte = $true; texte = "Le Bluetooth de ce PC est éteint." } }
  if ($Action -eq "chercher") {
    $l = @(Liste ([Windows.Devices.Bluetooth.BluetoothDevice]::GetDeviceSelectorFromPairingState($false))) +
         @(Liste ([Windows.Devices.Bluetooth.BluetoothLEDevice]::GetDeviceSelectorFromPairingState($false)))
    Sortir @{ ok = $true; disponibles = @($l | Sort-Object { -[int]$_.manette }, nom) }
  }
  if ($Action -eq "associer") {
    $d = Attendre ([Windows.Devices.Enumeration.DeviceInformation]::CreateFromIdAsync($Id, $PROPS)) ([Windows.Devices.Enumeration.DeviceInformation])
    if ($d.Pairing.IsPaired) { Sortir @{ ok = $true; statut = "AlreadyPaired"; nom = $d.Name } }
    $res = Attendre ($d.Pairing.PairAsync()) ([Windows.Devices.Enumeration.DevicePairingResult])
    $ok = $res.Status -in @([Windows.Devices.Enumeration.DevicePairingResultStatus]::Paired, [Windows.Devices.Enumeration.DevicePairingResultStatus]::AlreadyPaired)
    Sortir @{ ok = $ok; statut = "$($res.Status)"; nom = $d.Name }
  }
  Sortir @{ ok = $false; texte = "Action inconnue : $Action" }
} catch { Sortir @{ ok = $false; texte = $_.Exception.Message } }
