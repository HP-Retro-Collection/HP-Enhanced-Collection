/* echantillonner.c — DIAGNOSTIC (2026-11-26) : où tourne un programme 32 bits ? Prend le fil qui consomme le plus de
   processeur, échantillonne N fois son pointeur d'instruction (EIP) et sa pile (premières adresses de retour plausibles),
   et rattache chaque adresse au module qui la contient (+ décalage). Lecture seule.
   Usage : echantillonner <pid> [N]      Construction (x86) : cl /O2 echantillonner.c psapi.lib */
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>

static HMODULE mods[1024]; static MODULEINFO infos[1024]; static char noms[1024][64]; static int nmods;
static void nommer(DWORD a, char *out) {
    for (int i = 0; i < nmods; i++) { DWORD b = (DWORD)(ULONG_PTR)infos[i].lpBaseOfDll;
        if (a >= b && a < b + infos[i].SizeOfImage) { sprintf(out, "%s+0x%lX", noms[i], a - b); return; } }
    sprintf(out, "0x%08lX", a);
}
typedef struct { char cle[128]; int n; } Compte;
static Compte cpt[512]; static int ncpt;
static void compter(const char *c) { for (int i = 0; i < ncpt; i++) if (!strcmp(cpt[i].cle, c)) { cpt[i].n++; return; } if (ncpt < 512) { strcpy(cpt[ncpt].cle, c); cpt[ncpt++].n = 1; } }
static int cmp(const void *a, const void *b) { return ((Compte *)b)->n - ((Compte *)a)->n; }

int main(int argc, char **argv) {
    DWORD pid = strtoul(argv[1], 0, 10); int N = argc > 2 ? atoi(argv[2]) : 40;
    HANDLE p = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    DWORD besoin; EnumProcessModules(p, mods, sizeof mods, &besoin); nmods = besoin / sizeof(HMODULE);
    for (int i = 0; i < nmods; i++) { GetModuleInformation(p, mods[i], &infos[i], sizeof infos[i]); GetModuleBaseNameA(p, mods[i], noms[i], 64); }
    /* fil le plus actif : temps processeur sur 1 s */
    DWORD fils[256]; ULONGLONG t0[256]; int nf = 0;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 te = { sizeof te };
    for (BOOL ok = Thread32First(s, &te); ok; ok = Thread32Next(s, &te)) if (te.th32OwnerProcessID == pid && nf < 256) fils[nf++] = te.th32ThreadID;
    CloseHandle(s);
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < nf; i++) { HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, fils[i]); FILETIME a, b, c, d; ULONGLONG v = 0;
            if (h && GetThreadTimes(h, &a, &b, &c, &d)) v = ((ULONGLONG)c.dwHighDateTime << 32 | c.dwLowDateTime) + ((ULONGLONG)d.dwHighDateTime << 32 | d.dwLowDateTime);
            if (h) CloseHandle(h); if (k == 0) t0[i] = v; else t0[i] = v - t0[i]; }
        if (k == 0) Sleep(1000);
    }
    int m = 0; for (int i = 1; i < nf; i++) if (t0[i] > t0[m]) m = i;
    printf("fil le plus actif : %lu (%.0f ms de processeur en 1 s)\n", fils[m], t0[m] / 1e4);
    HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, fils[m]);
    for (int n = 0; n < N; n++) {
        CONTEXT c = { 0 }; c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        SuspendThread(h); GetThreadContext(h, &c);
        DWORD pile[64] = { 0 }; SIZE_T lu = 0; ReadProcessMemory(p, (void *)(ULONG_PTR)c.Esp, pile, sizeof pile, &lu);
        ResumeThread(h);
        char cle[128], a[64]; nommer(c.Eip, a); strcpy(cle, a);
        /* première adresse de la pile qui tombe dans CreatorHP.exe (l'appelant dans le jeu) */
        for (int i = 0; i < 64; i++) { char b[64]; nommer(pile[i], b); if (!_strnicmp(b, "CreatorHP", 9) && strcmp(a, b)) { strcat(cle, "  ← "); strcat(cle, b); break; } }
        compter(cle); Sleep(30);
    }
    qsort(cpt, ncpt, sizeof *cpt, cmp);
    for (int i = 0; i < ncpt && i < 15; i++) printf("%3d × %s\n", cpt[i].n, cpt[i].cle);
    return 0;
}
