# KINECT : liaison du pilote WinUSB (HPEC, 2026-12-15, assistant « Accio Kinect » du parchemin de HP pour Kinect).
# Lancé EN ADMINISTRATEUR et SANS FENÊTRE par outils\kinect.py (une seule demande de Windows). Notre Xenia (xenia-kinect2)
# parle à la Kinect par WinUSB (winusb.inf, fourni avec Windows) + libusb + libfreenect, jamais par le Kinect for Windows
# SDK : il suffit de lier WinUSB à la caméra (et au moteur de la Kinect 1), avec l'identifiant d'interface que libusb
# cherche. Méthode reprise de Setup-Kinect.ps1 de xenia-kinect2 (dsons, licence BSD à 3 clauses ; livré avec notre Xenia,
# Emulateurs\Xenia\kinect\) — ici sans aucune attente de touche : le résultat est écrit en JSON dans -Resultat.
# -Appareil eye (2026-12-19, outils\ps_eye.py) : même liaison pour l'IMAGE de la PlayStation Eye (interface 0 ; son micro garde
# le pilote audio de Windows), que notre RPCS3 lit lui-même (hpec_ps_eye.h).
# Codes : 0 fait, 1 échec, 2 aucun appareil branché.
param([Parameter(Mandatory = $true)][string]$Resultat, [string]$Journal, [ValidateSet('kinect', 'eye')][string]$Appareil = 'kinect')
$ErrorActionPreference = 'Stop'

function Noter([string]$t) {
  if ($Journal) { try { Add-Content -LiteralPath $Journal -Encoding UTF8 -Value "$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') $t" } catch {} }
}
function Finir([int]$code, [string[]]$details) {
  $o = @{ code = $code; details = @($details) } | ConvertTo-Json -Compress
  [IO.File]::WriteAllText($Resultat, $o, (New-Object Text.UTF8Encoding $false))
  Noter "fin, code $code"
  exit $code
}

try {
  $nom = if ($Appareil -eq 'eye') { 'PlayStation Eye' } else { 'Kinect' }
  Noter "=== liaison WinUSB de la $nom"
  Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using Microsoft.Win32;
using Microsoft.Win32.SafeHandles;

public static class PiloteKinect {
    const int DI_ENUMSINGLEINF = 0x00010000;
    const int DI_FLAGSEX_ALLOWEXCLUDEDDRVS = 0x00000800;
    const int SPDIT_CLASSDRIVER = 1;
    const int SPDIT_COMPATDRIVER = 2;
    const int DICS_FLAG_GLOBAL = 1;
    const int DIREG_DEV = 1;
    const int DIIDFLAG_NOFINISHINSTALLUI = 2;
    const int SPDRP_CLASSGUID = 8;
    static readonly IntPtr Invalide = new IntPtr(-1);

    [StructLayout(LayoutKind.Sequential)]
    struct SP_DEVINFO_DATA { public int cbSize; public Guid ClassGuid; public int DevInst; public IntPtr Reserved; }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct SP_DEVINSTALL_PARAMS {
        public int cbSize; public int Flags; public int FlagsEx;
        public IntPtr hwndParent; public IntPtr InstallMsgHandler; public IntPtr InstallMsgHandlerContext;
        public IntPtr FileQueue; public UIntPtr ClassInstallReserved; public int Reserved;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)] public string DriverPath;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct SP_DRVINFO_DATA {
        public int cbSize; public int DriverType; public UIntPtr Reserved;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)] public string Description;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)] public string MfgName;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)] public string ProviderName;
        public uint DriverDateLow; public uint DriverDateHigh; public ulong DriverVersion;
    }

    [DllImport("setupapi.dll", SetLastError = true)]
    static extern IntPtr SetupDiCreateDeviceInfoList(IntPtr classGuid, IntPtr hwndParent);
    [DllImport("setupapi.dll", SetLastError = true)]
    static extern bool SetupDiDestroyDeviceInfoList(IntPtr set);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern bool SetupDiOpenDeviceInfoW(IntPtr set, string instanceId, IntPtr hwnd, int flags, ref SP_DEVINFO_DATA data);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern bool SetupDiGetDeviceInstallParamsW(IntPtr set, ref SP_DEVINFO_DATA data, ref SP_DEVINSTALL_PARAMS p);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern bool SetupDiSetDeviceInstallParamsW(IntPtr set, ref SP_DEVINFO_DATA data, ref SP_DEVINSTALL_PARAMS p);
    [DllImport("setupapi.dll", SetLastError = true)]
    static extern bool SetupDiBuildDriverInfoList(IntPtr set, ref SP_DEVINFO_DATA data, int type);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern bool SetupDiEnumDriverInfoW(IntPtr set, ref SP_DEVINFO_DATA data, int type, int index, ref SP_DRVINFO_DATA drv);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern bool SetupDiSetDeviceRegistryPropertyW(IntPtr set, ref SP_DEVINFO_DATA data, int prop, byte[] buf, int size);
    [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr SetupDiCreateDevRegKeyW(IntPtr set, ref SP_DEVINFO_DATA data, int scope, int hwProfile, int keyType, IntPtr infHandle, string infSection);
    [DllImport("newdev.dll", SetLastError = true)]
    static extern bool DiInstallDevice(IntPtr hwnd, IntPtr set, ref SP_DEVINFO_DATA data, ref SP_DRVINFO_DATA drv, int flags, out bool needReboot);

    static string Erreur() { return "erreur 0x" + Marshal.GetLastWin32Error().ToString("X8"); }

    static IntPtr Ouvrir(string instanceId, ref SP_DEVINFO_DATA dev) {
        IntPtr set = SetupDiCreateDeviceInfoList(IntPtr.Zero, IntPtr.Zero);
        if (set == Invalide) throw new Exception("SetupDiCreateDeviceInfoList : " + Erreur());
        dev = new SP_DEVINFO_DATA();
        dev.cbSize = Marshal.SizeOf(typeof(SP_DEVINFO_DATA));
        if (!SetupDiOpenDeviceInfoW(set, instanceId, IntPtr.Zero, 0, ref dev)) {
            string e = Erreur();
            SetupDiDestroyDeviceInfoList(set);
            throw new Exception("SetupDiOpenDeviceInfo : " + e);
        }
        return set;
    }

    // null si c'est fait, sinon la raison de l'échec
    public static string Lier(string instanceId, string inf, string guidInterface, string classeForcee) {
        SP_DEVINFO_DATA dev = new SP_DEVINFO_DATA();
        if (!String.IsNullOrEmpty(classeForcee)) {
            IntPtr s0 = Ouvrir(instanceId, ref dev);
            byte[] b = System.Text.Encoding.Unicode.GetBytes(classeForcee + "\0");
            SetupDiSetDeviceRegistryPropertyW(s0, ref dev, SPDRP_CLASSGUID, b, b.Length);
            SetupDiDestroyDeviceInfoList(s0);
        }
        IntPtr set = Ouvrir(instanceId, ref dev);
        try {
            IntPtr cle = SetupDiCreateDevRegKeyW(set, ref dev, DICS_FLAG_GLOBAL, 0, DIREG_DEV, IntPtr.Zero, null);
            if (cle == Invalide) return "SetupDiCreateDevRegKey : " + Erreur();
            using (RegistryKey k = RegistryKey.FromHandle(new SafeRegistryHandle(cle, true))) {
                k.SetValue("DeviceInterfaceGUIDs", new string[] { guidInterface }, RegistryValueKind.MultiString);
            }
            SP_DEVINSTALL_PARAMS p = new SP_DEVINSTALL_PARAMS();
            p.cbSize = Marshal.SizeOf(typeof(SP_DEVINSTALL_PARAMS));
            if (!SetupDiGetDeviceInstallParamsW(set, ref dev, ref p)) return "SetupDiGetDeviceInstallParams : " + Erreur();
            p.Flags |= DI_ENUMSINGLEINF;
            p.FlagsEx |= DI_FLAGSEX_ALLOWEXCLUDEDDRVS;
            p.DriverPath = inf;
            if (!SetupDiSetDeviceInstallParamsW(set, ref dev, ref p)) return "SetupDiSetDeviceInstallParams : " + Erreur();
            SP_DRVINFO_DATA choisi = new SP_DRVINFO_DATA();
            bool trouve = false;
            foreach (int type in new int[] { SPDIT_CLASSDRIVER, SPDIT_COMPATDRIVER }) {
                if (!SetupDiBuildDriverInfoList(set, ref dev, type)) continue;
                for (int i = 0; !trouve; i++) {
                    SP_DRVINFO_DATA d = new SP_DRVINFO_DATA();
                    d.cbSize = Marshal.SizeOf(typeof(SP_DRVINFO_DATA));
                    if (!SetupDiEnumDriverInfoW(set, ref dev, type, i, ref d)) break;
                    if (d.Description.IndexOf("WinUsb", StringComparison.OrdinalIgnoreCase) >= 0) { choisi = d; trouve = true; }
                }
                if (trouve) break;
            }
            if (!trouve) return "PAS_DE_WINUSB";
            bool redemarrer;
            if (!DiInstallDevice(IntPtr.Zero, set, ref dev, ref choisi, DIIDFLAG_NOFINISHINSTALLUI, out redemarrer)) return "DiInstallDevice : " + Erreur();
            return null;
        } finally {
            SetupDiDestroyDeviceInfoList(set);
        }
    }
}
'@

  # Kinect 1 : caméra 02AE (Xbox 360) ou 02BF (Kinect for Windows), moteur 02B0 ; Kinect 2 : fonction capteur de 02C4
  $motif = '^USB\\VID_045E&PID_(02AE|02B0|02BF|02C4&MI_00)\\'
  if ($Appareil -eq 'eye') { $motif = '^USB\\VID_1415&PID_2000&MI_00\\' }
  $capteurs = @(Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match $motif })
  if ($capteurs.Count -eq 0) { Finir 2 @("aucune $nom branchée") }
  $inf = Join-Path $env:SystemRoot 'INF\winusb.inf'
  $classeUsb = '{88BAE032-5A81-49F0-BC3D-A4FF138216D6}'
  $details = @(); $echec = $false
  foreach ($c in $capteurs) {
    # libusb trouve un périphérique WinUSB par un identifiant d'interface (même valeur que xenia-kinect2)
    $produit = [regex]::Match($c.InstanceId, 'PID_([0-9A-F]{4})').Groups[1].Value
    $guid = if ($Appareil -eq 'eye') { "{50534579-6553-4F4E-5900-00000000$produit}" } else { "{4B696E65-6374-4E55-4900-00000000$produit}" }
    $service = (Get-PnpDeviceProperty -InstanceId $c.InstanceId -KeyName DEVPKEY_Device_Service).Data
    if ($service -eq 'WINUSB' -and $c.Status -eq 'OK') { $details += "$($c.InstanceId) : WinUSB deja lie"; continue }
    Noter "liaison de WinUSB a $($c.InstanceId) (avant : $service)"
    $r = [PiloteKinect]::Lier($c.InstanceId, $inf, $guid, $null)
    if ($r -eq 'PAS_DE_WINUSB') { $r = [PiloteKinect]::Lier($c.InstanceId, $inf, $guid, $classeUsb) }
    if ($r) { $echec = $true; $details += "$($c.InstanceId) : $r"; Noter "  echec : $r" }
    else { $details += "$($c.InstanceId) : WinUSB lie (avant : $service)"; Noter '  fait' }
  }
  Start-Sleep -Seconds 2
  if ($echec) { Finir 1 $details } else { Finir 0 $details }
} catch {
  Finir 1 @("$_")
}
