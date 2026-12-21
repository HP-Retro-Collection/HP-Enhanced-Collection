// HP Enhanced Collection — bt_manettes.exe (HPEC, 2026-12-02 ; Accio Manettes, couche des contrôleurs).
// NOTRE outil Bluetooth, en C++/WinRT (interface d'appairage de Windows 10 / 11), appelé par outils\manettes.py :
//
//   bt_manettes.exe chercher [secondes]   recherche EN DIRECT des appareils Bluetooth disponibles (pas encore associés),
//                                         classiques ET basse consommation : une ligne JSON par événement, aussitôt
//                                         (ajout / maj / retrait), puis {"evt":"fin"} ; la manette en mode association
//                                         apparaît en une ou deux secondes, sans attendre la fin de la recherche
//   bt_manettes.exe associer <id>         association de l'appareil choisi ; les confirmations que Windows demande
//                                         (« confirmer », code affiché, code à comparer) sont acceptées ici même, sans
//                                         fenêtre de Windows : une ligne JSON {"ok":…, "statut":…}
//   bt_manettes.exe connues                les manettes Bluetooth ASSOCIÉES à Windows (2026-12-02) : une ligne JSON par
//                                         manette {vid, pid, mac, le, nom, connecte} ; vid/pid lus dans les nœuds HID de
//                                         Windows (même ceux d'une manette éteinte), adresse dans leurs parents Bluetooth
//   bt_manettes.exe deconnecter <mac>      déconnexion PROPRE (l'association est gardée : la manette se reconnecte d'un
//                                         appui sur son bouton central) ; {"ok":…}
//   bt_manettes.exe reconnecter <mac> [s]  Windows rappelle la manette (service HID réactivé) et attend [s] secondes
//                                         qu'elle se connecte (le joueur appuie sur son bouton central) ; {"ok":…}
//   bt_manettes.exe reassocier <mac> [s]   l'association de Windows est effacée puis refaite dès que la manette, mise en
//                                         mode association, est vue (manette réassociée entre-temps à une console)
//
// WIIMOTE (2026-12-02, HPEC : « Associer une Wiimote » du parchemin des jeux Wii) — le protocole de Dolphin lui-même
// (Source/Core/Core/HW/WiimoteReal/IOWin.cpp, lu le 2026-12-02), reproduit à l'identique, jamais les paramètres de
// Windows (qui associent mal la Wiimote) :
//   bt_manettes.exe wiimotes [etat]         les Wiimote connues de la radio (nom « Nintendo RVL-CNT… ») : une ligne JSON
//                                         {mac, nom, connectee, authentifiee} ; avec « etat », pour chaque Wiimote
//                                         connectée, son rapport d'état (Nunchuk branché, piles, diodes) lu par son
//                                         canal HID, et la diode du joueur (rang parmi les connectées) remise au besoin
//   bt_manettes.exe wiimote_diode <mac> <n>  diode du joueur n sur cette Wiimote
//   bt_manettes.exe wiimote_associer [s]   association par le BOUTON ROUGE (à côté des piles) : associations inutilisables
//                                         retirées, puis recherches de 3 × 1,28 s répétées pendant [s] secondes ; chaque
//                                         Wiimote vue, non connectée et non authentifiée, est authentifiée avec l'adresse
//                                         de la radio comme code (ce qu'attend le bouton rouge), puis son service HID
//                                         est activé ; la Wiimote connectée allume sa diode 1 ; {"ok":…, "mac":…}
//   bt_manettes.exe wiimote_oublier <mac>  association retirée (BluetoothRemoveDevice)
//   bt_manettes.exe dolphinbar [etat]      la DolphinBar branchée (Mayflash) : {presente, vid, pid, mode4, nom} ; avec
//                                         « etat », en mode 4, les Wiimote reliées (emplacement, Nunchuk, piles)
//
// PLAYSTATION MOVE (2026-12-19, vraies Move de HPEC, Wonderbook) — la méthode de psmoveapi (Thomas Perl, Alexander Nitsch et
// contributeurs, licence BSD à 2 clauses : src/psmove.c, src/platform/psmove_port_windows.c), car Windows ne sait pas associer
// une Move : elle ne se laisse pas chercher, c'est ELLE qui appelle l'adresse inscrite en elle par le câble USB.
//   bt_manettes.exe moves                   les Move présentes : {connexion: « USB » | « Bluetooth », modele, mac, hote, piles}
//   bt_manettes.exe move_associer [s] [f]   EN ADMINISTRATEUR : adresse de la radio inscrite dans chaque Move branchée en USB, puis
//                                         attente de son appel (débranchée, bouton PS) pendant [s] secondes ; service HID activé,
//                                         « VirtuallyCabled » posé dans les réglages de HidBth (sans lui, Windows 8 et suivants
//                                         refusent ses retours) ; lignes JSON aussi écrites dans le fichier [f] (le launcher les suit)
//   bt_manettes.exe move_oublier <mac>      association retirée
//
// Construction : construire.bat (Visual Studio 2022, kit Windows 10.0.26100, C++/WinRT, 64 bits).
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <cstdio>
#include <string>
#include <mutex>
#include <map>
#include <vector>
#include <regex>
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <bluetoothapis.h>
#include <bthdef.h>
#include <bthioctl.h>
#include <hidsdi.h>
#include <initguid.h>
#include <devpkey.h>
#include <functional>
#pragma warning(disable : 4995 4996)   // BluetoothAuthenticateDevice : « déprécié », mais c'est celui de Dolphin

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace Windows::Devices::Enumeration;
using namespace Windows::Devices::Bluetooth;

static std::mutex G;

static std::string Json(const std::string& s)
{
	std::string r = "\"";
	for (unsigned char c : s)
	{
		if (c == '"' || c == '\\') { r += '\\'; r += (char)c; }
		else if (c < 0x20) { char b[8]; sprintf_s(b, "\\u%04x", c); r += b; }
		else r += (char)c;
	}
	return r + "\"";
}

static std::wstring Suivi;      // fichier où les lignes sont aussi ajoutées (programme lancé en administrateur : pas de tuyau)

static void Ecrire(const std::string& ligne)
{
	std::lock_guard<std::mutex> v(G);
	fputs(ligne.c_str(), stdout); fputc('\n', stdout); fflush(stdout);
	FILE* f = nullptr;
	if (!Suivi.empty() && !_wfopen_s(&f, Suivi.c_str(), L"ab") && f) { fputs(ligne.c_str(), f); fputc('\n', f); fclose(f); }
}

static int Entier(IMapView<hstring, IInspectable> const& p, wchar_t const* cle)
{
	if (!p.HasKey(cle)) return -1;
	auto v = p.Lookup(cle);
	if (!v) return -1;
	if (auto x = v.try_as<IReference<uint8_t>>()) return x.Value();
	if (auto x = v.try_as<IReference<uint16_t>>()) return x.Value();
	if (auto x = v.try_as<IReference<uint32_t>>()) return (int)x.Value();
	if (auto x = v.try_as<IReference<int32_t>>()) return x.Value();
	return -1;
}

// manette ? classe Bluetooth « périphérique » (majeure 5) sous-classe joystick / manette, apparence BLE « manette »
// (0x03C3 / 0x03C4), ou nom connu
static bool Manette(DeviceInformation const& d)
{
	auto p = d.Properties();
	int maj = Entier(p, L"System.Devices.Aep.Bluetooth.Cod.Major"), min = Entier(p, L"System.Devices.Aep.Bluetooth.Cod.Minor");
	int app = Entier(p, L"System.Devices.Aep.Bluetooth.Le.Appearance");
	if (maj == 5 && min >= 0 && ((min & 0x0F) == 1 || (min & 0x0F) == 2)) return true;
	if (app == 0x03C3 || app == 0x03C4) return true;
	std::wstring n = d.Name().c_str();
	for (auto& c : n) c = towlower(c);
	for (const wchar_t* m : { L"controller", L"manette", L"gamepad", L"dualsense", L"dualshock", L"xbox", L"joy-con", L"pro controller", L"wireless controller" })
		if (n.find(m) != std::wstring::npos) return true;
	return false;
}

static IVector<hstring> Proprietes()
{
	auto l = single_threaded_vector<hstring>();
	for (auto c : { L"System.Devices.Aep.Bluetooth.Cod.Major", L"System.Devices.Aep.Bluetooth.Cod.Minor",
	                L"System.Devices.Aep.Bluetooth.Le.Appearance", L"System.Devices.Aep.IsPaired", L"System.Devices.Aep.DeviceAddress" })
		l.Append(c);
	return l;
}

static int Chercher(int secondes)
{
	std::map<std::wstring, DeviceInformation> vus;
	auto annoncer = [&](const char* evt, DeviceInformation const& d)
	{
		if (d.Name().empty()) return;                                // pas encore de nom : attendre la mise à jour
		Ecrire(std::string("{\"evt\":\"") + evt + "\",\"id\":" + Json(to_string(d.Id())) + ",\"nom\":" + Json(to_string(d.Name()))
			+ ",\"manette\":" + (Manette(d) ? "true" : "false") + "}");
	};
	std::vector<DeviceWatcher> veilleurs;
	for (hstring sel : { BluetoothDevice::GetDeviceSelectorFromPairingState(false), BluetoothLEDevice::GetDeviceSelectorFromPairingState(false) })
	{
		DeviceWatcher w = DeviceInformation::CreateWatcher(sel, Proprietes(), DeviceInformationKind::AssociationEndpoint);
		w.Added([&](DeviceWatcher const&, DeviceInformation const& d)
		{
			{ std::lock_guard<std::mutex> v(G); vus.insert_or_assign(std::wstring(d.Id().c_str()), d); }
			annoncer("ajout", d);
		});
		w.Updated([&](DeviceWatcher const&, DeviceInformationUpdate const& u)
		{
			DeviceInformation d{ nullptr };
			{
				std::lock_guard<std::mutex> v(G);
				auto it = vus.find(std::wstring(u.Id().c_str()));
				if (it == vus.end()) return;
				it->second.Update(u); d = it->second;
			}
			annoncer("maj", d);
		});
		w.Removed([&](DeviceWatcher const&, DeviceInformationUpdate const& u)
		{
			{ std::lock_guard<std::mutex> v(G); vus.erase(std::wstring(u.Id().c_str())); }
			Ecrire("{\"evt\":\"retrait\",\"id\":" + Json(to_string(u.Id())) + "}");
		});
		w.Start();
		veilleurs.push_back(w);
	}
	Ecrire("{\"evt\":\"debut\"}");
	Sleep((DWORD)secondes * 1000);
	for (auto& w : veilleurs)
		if (w.Status() == DeviceWatcherStatus::Started || w.Status() == DeviceWatcherStatus::EnumerationCompleted) w.Stop();
	Ecrire("{\"evt\":\"fin\"}");
	return 0;
}

static int Associer(hstring const& id)
{
	DeviceInformation d = DeviceInformation::CreateFromIdAsync(id, Proprietes(), DeviceInformationKind::AssociationEndpoint).get();
	if (d.Pairing().IsPaired()) { Ecrire("{\"ok\":true,\"statut\":\"AlreadyPaired\",\"nom\":" + Json(to_string(d.Name())) + "}"); return 0; }
	auto perso = d.Pairing().Custom();
	perso.PairingRequested([](DeviceInformationCustomPairing const&, DevicePairingRequestedEventArgs const& a)
	{
		switch (a.PairingKind())
		{
		case DevicePairingKinds::ConfirmOnly:
		case DevicePairingKinds::DisplayPin:
		case DevicePairingKinds::ConfirmPinMatch:
			a.Accept(); break;
		case DevicePairingKinds::ProvidePin:
			a.Accept(L"0000"); break;                                  // anciens appareils à code fixe
		default: break;
		}
	});
	auto r = perso.PairAsync(DevicePairingKinds::ConfirmOnly | DevicePairingKinds::DisplayPin | DevicePairingKinds::ConfirmPinMatch
		| DevicePairingKinds::ProvidePin, DevicePairingProtectionLevel::None).get();
	const char* noms[] = { "Paired", "NotReadyToPair", "NotPaired", "AlreadyPaired", "ConnectionRejected", "TooManyConnections",
		"HardwareFailure", "AuthenticationTimeout", "AuthenticationNotAllowed", "AuthenticationFailure", "NoSupportedProfiles",
		"ProtectionLevelCouldNotBeMet", "AccessDenied", "InvalidCeremonyData", "PairingCanceled", "OperationAlreadyInProgress",
		"RequiredHandlerNotRegistered", "RejectedByHandler", "RemoteDeviceHasAssociation", "Failed" };
	int s = (int)r.Status();
	bool ok = r.Status() == DevicePairingResultStatus::Paired || r.Status() == DevicePairingResultStatus::AlreadyPaired;
	Ecrire(std::string("{\"ok\":") + (ok ? "true" : "false") + ",\"statut\":" + Json(s >= 0 && s < 20 ? noms[s] : std::to_string(s))
		+ ",\"nom\":" + Json(to_string(d.Name())) + "}");
	return ok ? 0 : 2;
}

// ------------------------------------------------------------------ manettes associées (2026-12-02, tableau du parchemin)
struct Connue { unsigned vid, pid; unsigned long long mac; bool le; };

static std::wstring Majuscules(std::wstring s) { for (auto& c : s) c = towupper(c); return s; }

static unsigned long long Mac(const std::wstring& h)
{
	unsigned long long m = 0;
	for (wchar_t c : h) m = (m << 4) | (unsigned long long)(c <= L'9' ? c - L'0' : c - L'A' + 10);
	return m;
}

static std::string MacTexte(unsigned long long m) { char b[16]; sprintf_s(b, "%012llX", m); return b; }

/* Nœuds HID de Windows (présents ET absents : une manette éteinte garde les siens) ; vid/pid dans leur identifiant
   (« VID&0002054C_PID&0CE6 » classique, « VID&02045E_PID&0B13 » basse consommation), adresse dans un parent Bluetooth
   (« BTHENUM\…&A0AB51C2D3E4_C00000000 », « BTHLE\DEV_A0AB51C2D3E4 ») ou dans l'identifiant lui-même. */
static std::vector<Connue> Connues()
{
	static const std::wregex rVid(L"VID[&_](?:000[12]|0[12])?([0-9A-F]{4})[&_]PID[&_]([0-9A-F]{4})");   // aussi « &DEV&VID_045E&PID_0B13 » (Xbox)
	static const std::wregex rClassique(L"^BTHENUM\\\\.*&([0-9A-F]{12})_C[0-9A-F]+$");
	static const std::wregex rLE(L"(?:^BTHLE\\\\DEV_|_REV&[0-9A-F]{4}_)([0-9A-F]{12})");
	std::vector<Connue> r;
	HDEVINFO h = SetupDiGetClassDevsW(NULL, L"HID", NULL, DIGCF_ALLCLASSES);
	if (h == INVALID_HANDLE_VALUE) return r;
	SP_DEVINFO_DATA d; d.cbSize = sizeof(d);
	for (DWORD i = 0; SetupDiEnumDeviceInfo(h, i, &d); i++)
	{
		wchar_t id[MAX_DEVICE_ID_LEN + 1];
		if (CM_Get_Device_IDW(d.DevInst, id, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) continue;
		std::wstring s = Majuscules(id);
		std::wsmatch m;
		if (!std::regex_search(s, m, rVid)) continue;
		Connue c{ (unsigned)wcstoul(m[1].str().c_str(), NULL, 16), (unsigned)wcstoul(m[2].str().c_str(), NULL, 16), 0, false };
		DEVINST n = d.DevInst;
		for (int k = 0; k < 5 && !c.mac; k++)
		{
			wchar_t p[MAX_DEVICE_ID_LEN + 1];
			if (CM_Get_Device_IDW(n, p, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) break;
			std::wstring t = Majuscules(p);
			std::wsmatch a;
			if (std::regex_search(t, a, rClassique)) c.mac = Mac(a[1].str());
			else if (std::regex_search(t, a, rLE)) { c.mac = Mac(a[1].str()); c.le = true; }
			DEVINST parent;
			if (CM_Get_Parent(&parent, n, 0) != CR_SUCCESS) break;
			n = parent;
		}
		if (!c.mac) continue;                                       // pas une manette Bluetooth
		bool deja = false;
		for (auto& x : r) if (x.mac == c.mac) deja = true;
		if (!deja) r.push_back(c);
	}
	SetupDiDestroyDeviceInfoList(h);
	return r;
}

/* état de connexion et nom, par l'interface Bluetooth de Windows (classique ou basse consommation) */
static bool Etat(const Connue& c, std::string* nom)
{
	try
	{
		if (c.le)
		{
			auto d = BluetoothLEDevice::FromBluetoothAddressAsync(c.mac).get();
			if (!d) return false;
			if (nom) *nom = to_string(d.Name());
			bool r = d.ConnectionStatus() == BluetoothConnectionStatus::Connected;
			d.Close();
			return r;
		}
		auto d = BluetoothDevice::FromBluetoothAddressAsync(c.mac).get();
		if (!d) return false;
		if (nom) *nom = to_string(d.Name());
		bool r = d.ConnectionStatus() == BluetoothConnectionStatus::Connected;
		d.Close();
		return r;
	}
	catch (hresult_error const&) { return false; }
}

static int ListerConnues()
{
	for (auto& c : Connues())
	{
		std::string nom;
		bool co = Etat(c, &nom);
		char b[64]; sprintf_s(b, "{\"vid\":\"%04x\",\"pid\":\"%04x\",", c.vid, c.pid);
		Ecrire(std::string(b) + "\"mac\":\"" + MacTexte(c.mac) + "\",\"le\":" + (c.le ? "true" : "false")
			+ ",\"nom\":" + Json(nom) + ",\"connecte\":" + (co ? "true" : "false") + "}");
	}
	Ecrire("{\"evt\":\"fin\"}");
	return 0;
}

static bool Trouver(unsigned long long mac, Connue& c)
{
	for (auto& x : Connues()) if (x.mac == mac) { c = x; return true; }
	return false;
}

static bool AttendreEtat(const Connue& c, bool voulu, int secondes)
{
	for (int t = 0; t < secondes * 4; t++)
	{
		if (Etat(c, NULL) == voulu) return true;
		Sleep(250);
	}
	return Etat(c, NULL) == voulu;
}

/* Déconnexion : IOCTL_BTH_DISCONNECT_DEVICE sur la radio (même voie que les outils de manettes connus) ; l'association
   reste : un appui sur le bouton central reconnecte. */
static int Deconnecter(unsigned long long mac)
{
	Connue c{ 0, 0, mac, false };
	Trouver(mac, c);
	BLUETOOTH_FIND_RADIO_PARAMS p = { sizeof(p) };
	HANDLE radio = NULL;
	HBLUETOOTH_RADIO_FIND f = BluetoothFindFirstRadio(&p, &radio);
	if (!f) { Ecrire("{\"ok\":false,\"texte\":\"aucune radio Bluetooth\"}"); return 2; }
	BluetoothFindRadioClose(f);
	BTH_ADDR a = mac;
	DWORD n = 0;
	BOOL r = DeviceIoControl(radio, IOCTL_BTH_DISCONNECT_DEVICE, &a, sizeof(a), NULL, 0, &n, NULL);
	DWORD e = r ? 0 : GetLastError();
	CloseHandle(radio);
	bool ok = AttendreEtat(c, false, 4);
	char b[96]; sprintf_s(b, "{\"ok\":%s,\"ioctl\":%u}", ok ? "true" : "false", (unsigned)e);
	Ecrire(b);
	return ok ? 0 : 2;
}

/* Reconnexion : service HID réactivé (Windows rappelle la manette associée), puis attente de la connexion pendant que
   le joueur appuie sur le bouton central. */
static int Reconnecter(unsigned long long mac, int secondes)
{
	Connue c{ 0, 0, mac, false };
	Trouver(mac, c);
	if (Etat(c, NULL)) { Ecrire("{\"ok\":true,\"deja\":true}"); return 0; }
	DWORD e = 0;
	if (!c.le)
	{
		BLUETOOTH_FIND_RADIO_PARAMS p = { sizeof(p) };
		HANDLE radio = NULL;
		HBLUETOOTH_RADIO_FIND f = BluetoothFindFirstRadio(&p, &radio);
		if (f) BluetoothFindRadioClose(f);
		BLUETOOTH_DEVICE_INFO i = { sizeof(i) };
		i.Address.ullLong = mac;
		e = radio ? BluetoothGetDeviceInfo(radio, &i) : ERROR_NOT_FOUND;
		if (!e)
		{
			GUID hid = { 0x00001124, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };   // service HID
			e = BluetoothSetServiceState(radio, &i, &hid, BLUETOOTH_SERVICE_ENABLE);
			if (e) e += 100000;                                    // (distingue l'échec du service de celui de la lecture)
		}
		if (radio) CloseHandle(radio);
	}
	bool ok = AttendreEtat(c, true, secondes);
	char b[96]; sprintf_s(b, "{\"ok\":%s,\"service\":%u}", ok ? "true" : "false", (unsigned)e);
	Ecrire(b);
	return ok ? 0 : 2;
}

/* Réassociation : l'association de Windows est effacée, puis la manette (en mode association) est recherchée par son
   adresse et associée dès qu'elle apparaît. */
static int Reassocier(unsigned long long mac, int secondes)
{
	Connue c{ 0, 0, mac, false };
	Trouver(mac, c);
	try
	{
		DeviceInformation info{ nullptr };
		if (c.le) { auto d = BluetoothLEDevice::FromBluetoothAddressAsync(mac).get(); if (d) info = d.DeviceInformation(); }
		else { auto d = BluetoothDevice::FromBluetoothAddressAsync(mac).get(); if (d) info = d.DeviceInformation(); }
		if (info && info.Pairing().IsPaired()) info.Pairing().UnpairAsync().get();
	}
	catch (hresult_error const&) {}
	std::string cible = MacTexte(mac);
	for (auto& ch : cible) ch = (char)tolower(ch);
	std::mutex v; hstring trouve;
	HANDLE signal = CreateEventW(NULL, TRUE, FALSE, NULL);
	std::vector<DeviceWatcher> veilleurs;
	for (hstring sel : { BluetoothDevice::GetDeviceSelectorFromPairingState(false), BluetoothLEDevice::GetDeviceSelectorFromPairingState(false) })
	{
		DeviceWatcher w = DeviceInformation::CreateWatcher(sel, Proprietes(), DeviceInformationKind::AssociationEndpoint);
		w.Added([&](DeviceWatcher const&, DeviceInformation const& d)
		{
			std::string id = to_string(d.Id()), sans;
			for (char ch : id) if (ch != ':' && ch != '-') sans += (char)tolower(ch);
			if (sans.size() >= 12 && sans.compare(sans.size() - 12, 12, cible) == 0)
			{
				std::lock_guard<std::mutex> g(v);
				if (trouve.empty()) { trouve = d.Id(); SetEvent(signal); }
			}
		});
		w.Start();
		veilleurs.push_back(w);
	}
	Ecrire("{\"evt\":\"debut\"}");
	DWORD r = WaitForSingleObject(signal, (DWORD)secondes * 1000);
	for (auto& w : veilleurs)
		if (w.Status() == DeviceWatcherStatus::Started || w.Status() == DeviceWatcherStatus::EnumerationCompleted) w.Stop();
	CloseHandle(signal);
	if (r != WAIT_OBJECT_0) { Ecrire("{\"ok\":false,\"statut\":\"PasVue\"}"); return 2; }
	return Associer(trouve);
}

// ------------------------------------------------------------------ Wiimote : protocole de Dolphin (IOWin.cpp)
static bool NomWiimote(const wchar_t* n) { return !wcsncmp(n, L"Nintendo RVL-CNT", 16); }   // comme Dolphin (préfixe)

struct RadioBT { HANDLE h; BLUETOOTH_RADIO_INFO info; };

static std::vector<RadioBT> Radios()
{
	std::vector<RadioBT> r;
	BLUETOOTH_FIND_RADIO_PARAMS p = { sizeof(p) };
	HANDLE h = NULL;
	HBLUETOOTH_RADIO_FIND f = BluetoothFindFirstRadio(&p, &h);
	if (!f) return r;
	do
	{
		RadioBT x{ h, { sizeof(BLUETOOTH_RADIO_INFO) } };
		if (BluetoothGetRadioInfo(h, &x.info) == ERROR_SUCCESS) r.push_back(x); else CloseHandle(h);
	} while (BluetoothFindNextRadio(f, &h));
	BluetoothFindRadioClose(f);
	return r;
}

/* chaque Wiimote vue par chaque radio ; recherche active de inquiry × 1,28 s (0 : appareils connus seulement) */
static void PourChaqueWiimote(std::vector<RadioBT>& radios, int inquiry, const std::function<void(RadioBT&, BLUETOOTH_DEVICE_INFO&)>& f)
{
	for (auto& r : radios)
	{
		BLUETOOTH_DEVICE_SEARCH_PARAMS sp = { sizeof(sp) };
		sp.fReturnAuthenticated = sp.fReturnRemembered = sp.fReturnUnknown = sp.fReturnConnected = TRUE;
		sp.fIssueInquiry = inquiry > 0; sp.cTimeoutMultiplier = (UCHAR)inquiry; sp.hRadio = r.h;
		BLUETOOTH_DEVICE_INFO d = { sizeof(d) };
		HBLUETOOTH_DEVICE_FIND df = BluetoothFindFirstDevice(&sp, &d);
		if (!df) continue;
		do { if (NomWiimote(d.szName)) f(r, d); d.dwSize = sizeof(d); } while (BluetoothFindNextDevice(df, &d));
		BluetoothFindDeviceClose(df);
	}
}

static void FermerRadios(std::vector<RadioBT>& radios) { for (auto& r : radios) CloseHandle(r.h); radios.clear(); }

/* Dolphin, RemoveUnusableWiimoteBluetoothDevices : « une Wiimote retenue mais NON authentifiée ne peut plus se
   reconnecter » → retirée (une Wiimote authentifiée se reconnecte d'un appui sur n'importe quel bouton) */
static void RetirerInutilisables(std::vector<RadioBT>& radios)
{
	PourChaqueWiimote(radios, 0, [](RadioBT&, BLUETOOTH_DEVICE_INFO& d)
	{
		if (d.fRemembered && !d.fConnected && !d.fAuthenticated) BluetoothRemoveDevice(&d.Address);
	});
}

/* Dolphin, DiscoverAndPairWiimotes (méthode « bouton rouge ») : code = adresse de la RADIO, 6 octets dans l'ordre de
   rgBytes, un par WCHAR ; puis BluetoothEnumerateInstalledServices (« apparemment nécessaire pour que la Wiimote
   retienne l'association ») et le service HID activé */
static int DecouvrirEtAssocier(std::vector<RadioBT>& radios, int inquiry)
{
	int n = 0;
	PourChaqueWiimote(radios, inquiry, [&](RadioBT& r, BLUETOOTH_DEVICE_INFO& d)
	{
		if (d.fConnected) return;
		DWORD auth = 0, serv = 0;
		if (!d.fAuthenticated)
		{
			WCHAR cle[6];
			for (int i = 0; i < 6; i++) cle[i] = r.info.address.rgBytes[i];
			auth = BluetoothAuthenticateDevice(NULL, r.h, &d, cle, 6);
			DWORD nb = 0;
			BluetoothEnumerateInstalledServices(r.h, &d, &nb, NULL);
		}
		GUID hid = { 0x00001124, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };
		serv = BluetoothSetServiceState(r.h, &d, &hid, BLUETOOTH_SERVICE_ENABLE);
		char b[160]; sprintf_s(b, "{\"evt\":\"vue\",\"mac\":\"%s\",\"auth\":%u,\"service\":%u}", MacTexte(d.Address.ullLong).c_str(),
			(unsigned)auth, (unsigned)serv);
		Ecrire(b);
		if (!serv) n++;
	});
	return n;
}

/* canaux HID des Wiimote présents (057e:0306 ou 057e:0330), avec l'adresse lue dans leur parent BTHENUM */
struct WiimoteHid { std::wstring chemin; unsigned long long mac; };

static std::vector<WiimoteHid> WiimotesHid()
{
	static const std::wregex rClassique(L"^BTHENUM\\\\.*&([0-9A-F]{12})_C[0-9A-F]+$");
	std::vector<WiimoteHid> r;
	GUID g; HidD_GetHidGuid(&g);
	HDEVINFO h = SetupDiGetClassDevsW(&g, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
	if (h == INVALID_HANDLE_VALUE) return r;
	SP_DEVICE_INTERFACE_DATA ifd = { sizeof(ifd) };
	for (DWORD i = 0; SetupDiEnumDeviceInterfaces(h, NULL, &g, i, &ifd); i++)
	{
		DWORD t = 0;
		SetupDiGetDeviceInterfaceDetailW(h, &ifd, NULL, 0, &t, NULL);
		if (!t) continue;
		std::vector<BYTE> mem(t);
		auto det = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)mem.data(); det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
		SP_DEVINFO_DATA dd = { sizeof(dd) };
		if (!SetupDiGetDeviceInterfaceDetailW(h, &ifd, det, t, NULL, &dd)) continue;
		HANDLE f = CreateFileW(det->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
		if (f == INVALID_HANDLE_VALUE) continue;
		HIDD_ATTRIBUTES a = { sizeof(a) };
		BOOL ok = HidD_GetAttributes(f, &a);
		CloseHandle(f);
		if (!ok || a.VendorID != 0x057E || (a.ProductID != 0x0306 && a.ProductID != 0x0330)) continue;
		WiimoteHid w{ det->DevicePath, 0 };
		DEVINST n = dd.DevInst;
		for (int k = 0; k < 5 && !w.mac; k++)
		{
			wchar_t p[MAX_DEVICE_ID_LEN + 1];
			if (CM_Get_Device_IDW(n, p, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) break;
			std::wstring s = Majuscules(p);
			std::wsmatch m;
			if (std::regex_search(s, m, rClassique)) w.mac = Mac(m[1].str());
			DEVINST parent;
			if (CM_Get_Parent(&parent, n, 0) != CR_SUCCESS) break;
			n = parent;
		}
		r.push_back(w);
	}
	SetupDiDestroyDeviceInfoList(h);
	return r;
}

/* écriture / lecture d'un rapport sur le canal HID (comme Dolphin : WriteFile / ReadFile superposés, sans l'octet
   d'en-tête 0xA2 / 0xA1 ; Windows garde le canal d'une Wiimote déconnectée, mais la PREMIÈRE écriture échoue) */
static bool EcrireRapport(HANDLE f, const BYTE* d, DWORD n)
{
	OVERLAPPED o = {}; o.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
	DWORD e = 0;
	BOOL ok = WriteFile(f, d, n, &e, &o);
	if (!ok && GetLastError() == ERROR_IO_PENDING)
	{
		if (WaitForSingleObject(o.hEvent, 1000) != WAIT_OBJECT_0) CancelIo(f);
		ok = GetOverlappedResult(f, &o, &e, TRUE);
	}
	CloseHandle(o.hEvent);
	return ok && e > 0;
}

static int LireRapport(HANDLE f, BYTE* d, DWORD n, DWORD ms)
{
	OVERLAPPED o = {}; o.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
	DWORD e = 0;
	BOOL ok = ReadFile(f, d, n, &e, &o);
	if (!ok && GetLastError() == ERROR_IO_PENDING)
	{
		if (WaitForSingleObject(o.hEvent, ms) != WAIT_OBJECT_0) CancelIo(f);
		ok = GetOverlappedResult(f, &o, &e, TRUE);
	}
	CloseHandle(o.hEvent);
	return ok ? (int)e : -1;
}

/* rapport d'état (demande 0x15 → réponse 0x20 : octet 3 = drapeaux, 0x02 = extension branchée ; octet 6 = piles, 0xC8
   = pleines) ; diode : rapport 0x11 (bits 4 à 7 = diodes 1 à 4) */
struct EtatWiimote { bool connectee = false, extension = false; int piles = -1, diodes = -1; };

static EtatWiimote LireEtat(const std::wstring& chemin, int diode)
{
	EtatWiimote r;
	HANDLE f = CreateFileW(chemin.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
		FILE_FLAG_OVERLAPPED, NULL);
	if (f == INVALID_HANDLE_VALUE) return r;
	if (diode >= 1 && diode <= 4) { BYTE l[2] = { 0x11, (BYTE)(0x10 << (diode - 1)) }; EcrireRapport(f, l, 2); }
	BYTE dem[2] = { 0x15, 0x00 };
	if (EcrireRapport(f, dem, 2))
	{
		r.connectee = true;
		DWORD fin = GetTickCount() + 1500;
		BYTE b[64];
		while (GetTickCount() < fin)
		{
			int n = LireRapport(f, b, sizeof(b), 500);
			if (n >= 7 && b[0] == 0x20)
			{
				r.extension = (b[3] & 0x02) != 0;
				r.diodes = b[3] >> 4;                                   // diodes allumées (bit 0 = diode 1)
				r.piles = (int)(b[6] * 100 / 0xC8); if (r.piles > 100) r.piles = 100;
				break;
			}
		}
	}
	CloseHandle(f);
	return r;
}

static int ListerWiimotes(bool etat)
{
	auto radios = Radios();
	if (radios.empty()) { Ecrire("{\"ok\":false,\"texte\":\"aucune radio Bluetooth\"}"); return 2; }
	std::vector<WiimoteHid> hid = etat ? WiimotesHid() : std::vector<WiimoteHid>();
	int rang = 0;
	PourChaqueWiimote(radios, 0, [&](RadioBT&, BLUETOOTH_DEVICE_INFO& d)
	{
		std::string l = "{\"mac\":\"" + MacTexte(d.Address.ullLong) + "\",\"nom\":" + Json(to_string(hstring(d.szName)))
			+ ",\"connectee\":" + (d.fConnected ? "true" : "false") + ",\"authentifiee\":" + (d.fAuthenticated ? "true" : "false");
		if (etat && d.fConnected)
			for (auto& w : hid)
				if (w.mac == d.Address.ullLong)
				{
					// diode du joueur = rang parmi les Wiimote connectées (1 à 4), remise si autre chose est allumé
					int joueur = ++rang;
					EtatWiimote e = LireEtat(w.chemin, 0);
					if (e.connectee && joueur <= 4 && e.diodes != (1 << (joueur - 1))) e = LireEtat(w.chemin, joueur);
					l += std::string(",\"repond\":") + (e.connectee ? "true" : "false") + ",\"nunchuk\":" + (e.extension ? "true" : "false")
						+ ",\"piles\":" + std::to_string(e.piles) + ",\"diodes\":" + std::to_string(e.diodes);
				}
		Ecrire(l + "}");
	});
	FermerRadios(radios);
	Ecrire("{\"evt\":\"fin\"}");
	return 0;
}

static int AssocierWiimote(int secondes)
{
	auto radios = Radios();
	if (radios.empty()) { Ecrire("{\"ok\":false,\"statut\":\"PasDeRadio\"}"); return 2; }
	std::vector<unsigned long long> avant;
	PourChaqueWiimote(radios, 0, [&](RadioBT&, BLUETOOTH_DEVICE_INFO& d) { if (d.fConnected) avant.push_back(d.Address.ullLong); });
	RetirerInutilisables(radios);
	Ecrire("{\"evt\":\"debut\"}");
	DWORD fin = GetTickCount() + (DWORD)secondes * 1000;
	while (GetTickCount() < fin)
	{
		DecouvrirEtAssocier(radios, 3);                               // 3 × 1,28 s, comme Dolphin
		unsigned long long nouvelle = 0; std::string nom;
		PourChaqueWiimote(radios, 0, [&](RadioBT&, BLUETOOTH_DEVICE_INFO& d)
		{
			bool deja = false;
			for (auto m : avant) if (m == d.Address.ullLong) deja = true;
			if (d.fConnected && !deja && !nouvelle) { nouvelle = d.Address.ullLong; nom = to_string(hstring(d.szName)); }
		});
		if (!nouvelle) continue;
		// canal HID : il apparaît une à deux secondes après la connexion ; diode du joueur (rang parmi les connectées)
		EtatWiimote e;
		for (int k = 0; k < 20 && !e.connectee; k++)
		{
			for (auto& w : WiimotesHid()) if (w.mac == nouvelle) e = LireEtat(w.chemin, (int)avant.size() + 1);
			if (!e.connectee) Sleep(250);
		}
		FermerRadios(radios);
		Ecrire("{\"ok\":true,\"mac\":\"" + MacTexte(nouvelle) + "\",\"nom\":" + Json(nom) + ",\"nunchuk\":" + (e.extension ? "true" : "false")
			+ ",\"piles\":" + std::to_string(e.piles) + "}");
		return 0;
	}
	FermerRadios(radios);
	Ecrire("{\"ok\":false,\"statut\":\"PasVue\"}");
	return 2;
}

/* diode du joueur n (1 à 4) sur la Wiimote connectée d'adresse mac, puis rapport d'état relu */
static int DiodeWiimote(unsigned long long mac, int n)
{
	for (auto& w : WiimotesHid())
		if (w.mac == mac)
		{
			EtatWiimote e = LireEtat(w.chemin, n);
			char b[96]; sprintf_s(b, "{\"ok\":%s,\"diodes\":%d}", e.connectee ? "true" : "false", e.diodes);
			Ecrire(b);
			return e.connectee ? 0 : 2;
		}
	Ecrire("{\"ok\":false,\"texte\":\"pas connectee\"}");
	return 2;
}

// ------------------------------------------------------------------ DolphinBar (Mayflash), 2026-12-02
/* La DolphinBar branchée : périphérique USB dont la description donnée par le bus contient « Mayflash » ou
   « DolphinBar ». En MODE 4 (le seul que Dolphin lit directement), MESURÉ le 2026-12-02 : USB\VID_057E&PID_0306
   composite, « Mayflash Wiimote PC Adapter », 4 interfaces HID (MI_00 à MI_03 = emplacements 1 à 4). Une Wiimote est
   reliée à un emplacement si une écriture y réussit (Dolphin, IOWin.cpp : sans Wiimote, l'écriture échoue aussitôt). */
static std::wstring ProprieteTexte(HDEVINFO h, SP_DEVINFO_DATA& d, const DEVPROPKEY& k)
{
	DEVPROPTYPE t = 0; wchar_t b[512] = { 0 };
	if (SetupDiGetDevicePropertyW(h, &d, &k, &t, (PBYTE)b, sizeof(b) - sizeof(wchar_t), NULL, 0) && t == DEVPROP_TYPE_STRING) return b;
	return L"";
}

static int EtatDolphinBar(bool etat)
{
	HDEVINFO h = SetupDiGetClassDevsW(NULL, L"USB", NULL, DIGCF_ALLCLASSES | DIGCF_PRESENT);
	if (h == INVALID_HANDLE_VALUE) { Ecrire("{\"presente\":false}"); return 0; }
	SP_DEVINFO_DATA d = { sizeof(d) };
	std::wstring idBarre, nom; unsigned vid = 0, pid = 0;
	static const std::wregex rUsb(L"^USB\\\\VID_([0-9A-F]{4})&PID_([0-9A-F]{4})\\\\");      // le périphérique, pas ses interfaces
	for (DWORD i = 0; SetupDiEnumDeviceInfo(h, i, &d); i++)
	{
		wchar_t id[MAX_DEVICE_ID_LEN + 1];
		if (CM_Get_Device_IDW(d.DevInst, id, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) continue;
		std::wstring s = Majuscules(id), desc = ProprieteTexte(h, d, DEVPKEY_Device_BusReportedDeviceDesc), m = Majuscules(desc);
		std::wsmatch r;
		if (!std::regex_search(s, r, rUsb)) continue;
		if (m.find(L"MAYFLASH") == std::wstring::npos && m.find(L"DOLPHINBAR") == std::wstring::npos) continue;
		idBarre = s; nom = desc;
		vid = wcstoul(r[1].str().c_str(), NULL, 16); pid = wcstoul(r[2].str().c_str(), NULL, 16);
		break;
	}
	SetupDiDestroyDeviceInfoList(h);
	if (idBarre.empty()) { Ecrire("{\"presente\":false}"); return 0; }
	bool mode4 = vid == 0x057E && pid == 0x0306;
	char b[96]; sprintf_s(b, "{\"presente\":true,\"vid\":\"%04x\",\"pid\":\"%04x\",\"mode4\":%s", vid, pid, mode4 ? "true" : "false");
	std::string l = std::string(b) + ",\"nom\":" + Json(to_string(hstring(nom)));
	if (mode4 && etat)
	{
		// emplacements : interfaces HID 057e:0306 dont un parent est la DolphinBar ; MI_0n → emplacement n + 1
		int reliees = 0; std::string empl = "[";
		GUID g; HidD_GetHidGuid(&g);
		HDEVINFO hh = SetupDiGetClassDevsW(&g, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
		SP_DEVICE_INTERFACE_DATA ifd = { sizeof(ifd) };
		static const std::wregex rMi(L"&MI_0([0-3])");
		for (DWORD i = 0; hh != INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(hh, NULL, &g, i, &ifd); i++)
		{
			DWORD t = 0;
			SetupDiGetDeviceInterfaceDetailW(hh, &ifd, NULL, 0, &t, NULL);
			if (!t) continue;
			std::vector<BYTE> mem(t);
			auto det = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)mem.data(); det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
			SP_DEVINFO_DATA dd = { sizeof(dd) };
			if (!SetupDiGetDeviceInterfaceDetailW(hh, &ifd, det, t, NULL, &dd)) continue;
			bool sous = false; int emplacement = 0;
			DEVINST n = dd.DevInst;
			for (int k = 0; k < 4 && !sous; k++)
			{
				wchar_t p[MAX_DEVICE_ID_LEN + 1];
				if (CM_Get_Device_IDW(n, p, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) break;
				std::wstring s = Majuscules(p);
				std::wsmatch mm;
				if (!emplacement && std::regex_search(s, mm, rMi)) emplacement = mm[1].str()[0] - L'0' + 1;
				if (s == idBarre) sous = true;
				DEVINST parent;
				if (CM_Get_Parent(&parent, n, 0) != CR_SUCCESS) break;
				n = parent;
			}
			if (!sous) continue;
			EtatWiimote e = LireEtat(det->DevicePath, 0);
			if (!e.connectee) continue;
			reliees++;
			char x[128]; sprintf_s(x, "%s{\"emplacement\":%d,\"nunchuk\":%s,\"piles\":%d}", empl.size() > 1 ? "," : "", emplacement,
				e.extension ? "true" : "false", e.piles);
			empl += x;
		}
		if (hh != INVALID_HANDLE_VALUE) SetupDiDestroyDeviceInfoList(hh);
		l += ",\"wiimotes\":" + std::to_string(reliees) + ",\"emplacements\":" + empl + "]";
	}
	Ecrire(l + "}");
	return 0;
}

static int OublierWiimote(unsigned long long mac)
{
	BLUETOOTH_ADDRESS a; a.ullLong = mac;
	DWORD e = BluetoothRemoveDevice(&a);
	char b[64]; sprintf_s(b, "{\"ok\":%s,\"erreur\":%u}", e == ERROR_SUCCESS ? "true" : "false", (unsigned)e);
	Ecrire(b);
	return e == ERROR_SUCCESS ? 0 : 2;
}

// ------------------------------------------------------------------ PlayStation Move, 2026-12-19
struct MoveHid { std::wstring chemin; bool bluetooth, zcm2; int collection; };

static std::vector<MoveHid> MovesHid()
{
	std::vector<MoveHid> r;
	GUID g; HidD_GetHidGuid(&g);
	ULONG n = 0;
	if (CM_Get_Device_Interface_List_SizeW(&n, &g, NULL, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS || n < 2) return r;
	std::vector<wchar_t> l(n);
	if (CM_Get_Device_Interface_ListW(&g, NULL, l.data(), n, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) return r;
	for (const wchar_t* p = l.data(); *p; p += wcslen(p) + 1)
	{
		std::wstring s = Majuscules(p);
		bool a = s.find(L"PID&03D5") != s.npos || s.find(L"PID_03D5") != s.npos, b = s.find(L"PID&0C5E") != s.npos || s.find(L"PID_0C5E") != s.npos;
		if ((!a && !b) || s.find(L"054C") == s.npos) continue;
		int c = s.find(L"COL01") != s.npos ? 1 : s.find(L"COL02") != s.npos ? 2 : s.find(L"COL03") != s.npos ? 3 : 0;
		r.push_back({ p, s.find(L"{00001124-") != s.npos, b, c });
	}
	return r;
}

/* rapport de configuration : lu ou écrit par la collection donnée (tampon à la taille que Windows exige) */
static bool ConfigMove(const std::wstring& chemin, BYTE* d, size_t n, bool ecrire)
{
	HANDLE f = CreateFileW(chemin.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if (f == INVALID_HANDLE_VALUE) return false;
	PHIDP_PREPARSED_DATA pd = NULL; HIDP_CAPS c = {};
	if (HidD_GetPreparsedData(f, &pd)) { HidP_GetCaps(pd, &c); HidD_FreePreparsedData(pd); }
	std::vector<BYTE> b(c.FeatureReportByteLength > n ? c.FeatureReportByteLength : n);
	memcpy(b.data(), d, n);
	BOOL ok = ecrire ? HidD_SetFeature(f, b.data(), (ULONG)b.size()) : HidD_GetFeature(f, b.data(), (ULONG)b.size());
	DWORD e = GetLastError();
	if (ok && !ecrire) memcpy(d, b.data(), n);
	CloseHandle(f); SetLastError(e);
	return ok != FALSE;
}

static unsigned long long Adresse6(const BYTE* b) { unsigned long long m = 0; for (int i = 5; i >= 0; i--) m = m << 8 | b[i]; return m; }

/* rapport 0x04 : adresse de la Move (octets 1 à 6) et de la machine qu'elle appelle (10 à 15), du poids faible au poids fort ;
   sous Windows, c'est la collection n° 2 qui le porte (psmoveapi) */
static bool AdressesMove(const std::wstring& chemin, unsigned long long& move, unsigned long long& hote)
{
	BYTE b[16] = { 0x04 };
	if (!ConfigMove(chemin, b, sizeof(b), false)) return false;
	move = Adresse6(b + 1); hote = Adresse6(b + 10);
	return true;
}

/* en Bluetooth, l'adresse se lit dans le numéro de série que Windows donne au canal (immédiat) : redemander le rapport 0x04 à la
   Move par les ondes prend de 5 à 30 secondes (MESURÉ) */
static unsigned long long AdresseBluetooth(const std::wstring& chemin)
{
	HANDLE f = CreateFileW(chemin.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if (f == INVALID_HANDLE_VALUE) return 0;
	wchar_t t[64] = { 0 };
	BOOL ok = HidD_GetSerialNumberString(f, t, sizeof(t) - sizeof(wchar_t));
	CloseHandle(f);
	return ok ? Mac(Majuscules(t)) : 0;
}

static int ListerMoves()
{
	for (auto& m : MovesHid())
	{
		if (m.collection != 2 && m.collection != 0) continue;
		unsigned long long a = 0, h = 0;
		bool lu = m.bluetooth ? (a = AdresseBluetooth(m.chemin)) != 0 : AdressesMove(m.chemin, a, h);
		Ecrire(std::string("{\"connexion\":\"") + (m.bluetooth ? "Bluetooth" : "USB") + "\",\"modele\":\"" + (m.zcm2 ? "ZCM2" : "ZCM1") + "\",\"mac\":\"" + (lu ? MacTexte(a) : "")
			+ "\",\"hote\":\"" + (h ? MacTexte(h) : "") + "\"}");
	}
	Ecrire("{\"evt\":\"fin\"}");
	return 0;
}

static bool PoserCableVirtuel(const BLUETOOTH_ADDRESS& radio, unsigned long long move)
{
	std::wstring cle = L"SYSTEM\\CurrentControlSet\\Services\\HidBth\\Parameters\\Devices\\";
	std::string t = MacTexte(radio.ullLong) + MacTexte(move);
	for (char c : t) cle += (wchar_t)tolower(c);
	HKEY k; DWORD un = 1;
	if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, cle.c_str(), 0, NULL, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &k, NULL) != ERROR_SUCCESS) return false;
	bool ok = RegSetValueExW(k, L"VirtuallyCabled", 0, REG_DWORD, (const BYTE*)&un, sizeof(un)) == ERROR_SUCCESS;
	RegCloseKey(k);
	return ok;
}

static BOOL CALLBACK AccepterMove(LPVOID p, PBLUETOOTH_AUTHENTICATION_CALLBACK_PARAMS a)
{
	BLUETOOTH_AUTHENTICATE_RESPONSE rep = {};
	rep.authMethod = a->authenticationMethod; rep.bthAddressRemote = a->deviceInfo.Address; rep.negativeResponse = 0;
	BluetoothSendAuthenticationResponseEx((HANDLE)p, &rep);
	return TRUE;
}

static bool ServiceHidActif(HANDLE radio, BLUETOOTH_DEVICE_INFO& d)
{
	DWORD n = 32; GUID l[32];
	GUID hid = { 0x00001124, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };
	if (BluetoothEnumerateInstalledServices(radio, &d, &n, l) != ERROR_SUCCESS) return false;
	for (DWORD i = 0; i < n && i < 32; i++) if (IsEqualGUID(l[i], hid)) return true;
	return false;
}

static int AssocierMove(int secondes)
{
	auto radios = Radios();
	if (radios.empty()) { Ecrire("{\"ok\":false,\"statut\":\"PasDeRadio\"}"); return 2; }
	RadioBT& radio = radios[0];
	// 1. par le câble : l'adresse de ce PC inscrite dans chaque Move branchée (rapport 0x05, 23 octets)
	struct Voulue { unsigned long long mac; bool zcm2; };
	std::vector<Voulue> voulues;
	for (auto& m : MovesHid())
	{
		if (m.bluetooth || (m.collection != 2 && m.collection != 0)) continue;
		unsigned long long a = 0, h = 0;
		if (!AdressesMove(m.chemin, a, h)) { Ecrire("{\"evt\":\"illisible\",\"erreur\":" + std::to_string(GetLastError()) + "}"); continue; }
		bool deja = h == radio.info.address.ullLong, ok = deja;
		if (!deja)
		{
			BYTE b[23] = { 0x05 };
			for (int i = 0; i < 6; i++) b[1 + i] = radio.info.address.rgBytes[i];
			ok = ConfigMove(m.chemin, b, sizeof(b), true);
			DWORD e = GetLastError();
			unsigned long long a2 = 0, h2 = 0;
			if (ok && AdressesMove(m.chemin, a2, h2)) ok = h2 == radio.info.address.ullLong;      // relue : c'est elle qui fait foi
			if (!ok) { Ecrire("{\"evt\":\"refus\",\"mac\":\"" + MacTexte(a) + "\",\"erreur\":" + std::to_string(e) + "}"); continue; }
		}
		voulues.push_back({ a, m.zcm2 });
		bool cable = PoserCableVirtuel(radio.info.address, a);
		Ecrire("{\"evt\":\"inscrite\",\"mac\":\"" + MacTexte(a) + "\",\"modele\":\"" + (m.zcm2 ? "ZCM2" : "ZCM1") + "\",\"deja\":" + (deja ? "true" : "false") + ",\"cable_virtuel\":" + (cable ? "true" : "false") + "}");
	}
	if (voulues.empty()) { FermerRadios(radios); Ecrire("{\"ok\":false,\"statut\":\"PasDeMoveUSB\"}"); return 2; }
	// 2. la radio doit accepter les appels
	const BOOL appels = BluetoothIsConnectable(radio.h), visible = BluetoothIsDiscoverable(radio.h);
	if (!appels) BluetoothEnableIncomingConnections(radio.h, TRUE);
	if (!visible) BluetoothEnableDiscovery(radio.h, TRUE);
	Ecrire("{\"evt\":\"attente\"}");         // au joueur : débrancher la Move, puis appuyer sur son bouton PS
	GUID hid = { 0x00001124, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };
	DWORD fin = GetTickCount() + (DWORD)secondes * 1000;
	size_t faites = 0; std::map<unsigned long long, int> stables; std::map<unsigned long long, bool> vues;
	int tour = 0;
	while (GetTickCount() < fin && faites < voulues.size())
	{
		for (auto& v : voulues)
		{
			if (!v.mac) continue;
			BLUETOOTH_DEVICE_INFO d = { sizeof(d) }; d.Address.ullLong = v.mac;
			bool connue = BluetoothGetDeviceInfo(radio.h, &d) == ERROR_SUCCESS;
			if (!connue && tour % 12 == 0)        // pas encore connue de Windows : recherche (1,28 s)
			{
				BLUETOOTH_DEVICE_SEARCH_PARAMS sp = { sizeof(sp) };
				sp.fReturnAuthenticated = sp.fReturnRemembered = sp.fReturnUnknown = sp.fReturnConnected = TRUE;
				sp.fIssueInquiry = TRUE; sp.cTimeoutMultiplier = 1; sp.hRadio = radio.h;
				BLUETOOTH_DEVICE_INFO x = { sizeof(x) };
				HBLUETOOTH_DEVICE_FIND df = BluetoothFindFirstDevice(&sp, &x);
				if (df) { do { if (x.Address.ullLong == v.mac) { d = x; connue = true; } x.dwSize = sizeof(x); } while (BluetoothFindNextDevice(df, &x)); BluetoothFindDeviceClose(df); }
			}
			if (!connue || !d.fConnected) { stables[v.mac] = 0; continue; }
			if (!vues[v.mac]) { vues[v.mac] = true; Ecrire("{\"evt\":\"appel\",\"mac\":\"" + MacTexte(v.mac) + "\"}"); }
			if (v.zcm2 && !d.fAuthenticated)
			{
				HBLUETOOTH_AUTHENTICATION_REGISTRATION reg = 0;
				if (BluetoothRegisterForAuthenticationEx(&d, &reg, AccepterMove, radio.h) == ERROR_SUCCESS)
				{
					BluetoothAuthenticateDeviceEx(NULL, radio.h, &d, NULL, MITMProtectionNotRequiredBonding);
					Sleep(1500); BluetoothUnregisterAuthentication(reg);
				}
			}
			PoserCableVirtuel(radio.info.address, v.mac);
			if (!ServiceHidActif(radio.h, d))
			{
				DWORD e = BluetoothSetServiceState(radio.h, &d, &hid, BLUETOOTH_SERVICE_ENABLE);
				PoserCableVirtuel(radio.info.address, v.mac);
				if (e) Ecrire("{\"evt\":\"service\",\"erreur\":" + std::to_string(e) + "}");
				stables[v.mac] = 0; continue;
			}
			// la connexion paraît parfois établie avant de l'être : cinq constats de suite, et le canal HID présent
			bool canal = false;
			for (auto& m : MovesHid()) if (m.bluetooth && AdresseBluetooth(m.chemin) == v.mac) canal = true;
			if (++stables[v.mac] >= 5 && (canal || stables[v.mac] >= 20))
			{
				Ecrire("{\"evt\":\"associee\",\"mac\":\"" + MacTexte(v.mac) + "\",\"canal\":" + (canal ? "true" : "false") + "}");
				v.mac = 0; faites++;
			}
		}
		Sleep(300); tour++;
	}
	if (!visible) BluetoothEnableDiscovery(radio.h, FALSE);
	FermerRadios(radios);
	Ecrire(std::string("{\"ok\":") + (faites ? "true" : "false") + ",\"associees\":" + std::to_string(faites) + (faites ? "}" : ",\"statut\":\"PasVue\"}"));
	return faites ? 0 : 2;
}

int wmain(int argc, wchar_t** argv)
{
	init_apartment();
	try
	{
		if (argc >= 2 && !wcscmp(argv[1], L"chercher")) return Chercher(argc >= 3 ? _wtoi(argv[2]) : 60);
		if (argc >= 3 && !wcscmp(argv[1], L"associer")) return Associer(hstring(argv[2]));
		if (argc >= 2 && !wcscmp(argv[1], L"connues")) return ListerConnues();
		if (argc >= 3 && !wcscmp(argv[1], L"deconnecter")) return Deconnecter(Mac(Majuscules(argv[2])));
		if (argc >= 3 && !wcscmp(argv[1], L"reconnecter")) return Reconnecter(Mac(Majuscules(argv[2])), argc >= 4 ? _wtoi(argv[3]) : 30);
		if (argc >= 3 && !wcscmp(argv[1], L"reassocier")) return Reassocier(Mac(Majuscules(argv[2])), argc >= 4 ? _wtoi(argv[3]) : 90);
		if (argc >= 2 && !wcscmp(argv[1], L"wiimotes")) return ListerWiimotes(argc >= 3 && !wcscmp(argv[2], L"etat"));
		if (argc >= 2 && !wcscmp(argv[1], L"wiimote_associer")) return AssocierWiimote(argc >= 3 ? _wtoi(argv[2]) : 60);
		if (argc >= 2 && !wcscmp(argv[1], L"dolphinbar")) return EtatDolphinBar(argc >= 3 && !wcscmp(argv[2], L"etat"));
		if (argc >= 4 && !wcscmp(argv[1], L"wiimote_diode")) return DiodeWiimote(Mac(Majuscules(argv[2])), _wtoi(argv[3]));
		if (argc >= 3 && !wcscmp(argv[1], L"wiimote_oublier")) return OublierWiimote(Mac(Majuscules(argv[2])));
		if (argc >= 2 && !wcscmp(argv[1], L"moves")) return ListerMoves();
		if (argc >= 2 && !wcscmp(argv[1], L"move_associer")) { if (argc >= 4) Suivi = argv[3]; return AssocierMove(argc >= 3 ? _wtoi(argv[2]) : 120); }
		if (argc >= 3 && !wcscmp(argv[1], L"move_oublier")) return OublierWiimote(Mac(Majuscules(argv[2])));
		Ecrire("{\"ok\":false,\"texte\":\"usage : bt_manettes chercher [s] | associer <id> | connues | deconnecter <mac> | reconnecter <mac> [s] | reassocier <mac> [s] | wiimotes [etat] | wiimote_associer [s] | wiimote_oublier <mac>\"}");
		return 1;
	}
	catch (hresult_error const& e)
	{
		Ecrire("{\"ok\":false,\"evt\":\"erreur\",\"texte\":" + Json(to_string(e.message())) + "}");
		return 3;
	}
}
