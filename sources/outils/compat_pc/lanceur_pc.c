/* lanceur_pc.c — (2026-11-26) lance un vieux jeu PC 32 bits SUSPENDU, y charge compat_pc.dll
   (LoadLibraryA par un fil distant), puis le laisse démarrer.
   Usage : lanceur_pc <programme.exe> [dossier de travail] [arguments du jeu…]
   (2026-11-25 : arguments transmis au jeu — LEGO Creator CdS se lance avec le chemin de son lego.conf)
   Construction : batir_outils_pc.bat (MSVC x86). */
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* ajoute a à la ligne de commande c, entre guillemets si besoin (règles de CommandLineToArgv) */
static void ajouter(char *c, size_t max, const char *a) {
    size_t n = strlen(c);
    if (n && n + 1 < max) c[n++] = ' ';
    int guill = !*a || strpbrk(a, " \t\"") != NULL;
    if (guill && n + 1 < max) c[n++] = '"';
    for (const char *p = a; *p && n + 3 < max; p++) {
        if (*p == '"') c[n++] = '\\';
        c[n++] = *p;
    }
    if (guill && n + 1 < max) c[n++] = '"';
    c[n] = 0;
}

int main(int argc, char **argv) {
    if (argc < 2) { puts("usage : lanceur_pc <programme.exe> [dossier] [arguments du jeu...]"); return 2; }
    char dll[MAX_PATH]; GetModuleFileNameA(NULL, dll, MAX_PATH); strcpy(strrchr(dll, '\\') + 1, "compat_pc.dll");
    static char ligne[32768]; ligne[0] = 0;
    ajouter(ligne, sizeof ligne, argv[1]);
    for (int i = 3; i < argc; i++) ajouter(ligne, sizeof ligne, argv[i]);
    STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi;
    if (!CreateProcessA(argv[1], ligne, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, argc > 2 && argv[2][0] ? argv[2] : NULL, &si, &pi)) {
        printf("lancement impossible (%lu)\n", GetLastError()); return 1;
    }
    void *m = VirtualAllocEx(pi.hProcess, NULL, sizeof dll, MEM_COMMIT, PAGE_READWRITE);
    WriteProcessMemory(pi.hProcess, m, dll, sizeof dll, NULL);
    HANDLE t = CreateRemoteThread(pi.hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"), m, 0, NULL);
    WaitForSingleObject(t, 10000); DWORD code = 0; GetExitCodeThread(t, &code); CloseHandle(t);
    printf("compat_pc.dll chargée : %s\n", code ? "oui" : "NON");
    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE); GetExitCodeProcess(pi.hProcess, &code); printf("fin du programme, code %lu\n", code);
    return 0;
}
