#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <windows.h>

static int* g_tablou = NULL;
static size_t g_dim = 0;

static long long timp_ns(LARGE_INTEGER a, LARGE_INTEGER b) {
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    // (b-a) * 1e9 / freq
    return (long long)((b.QuadPart - a.QuadPart) * 1000000000LL / freq.QuadPart);
}

static int cmp_int(const void* x, const void* y) {
    const int a = *(const int*)x;
    const int b = *(const int*)y;
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

static void seteaza_consola_utf8(void) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

static void init_random(void) {
    size_t n = 0;
    printf("Introduceți numărul de elemente: ");
    if (scanf("%zu", &n) != 1 || n == 0) {
        printf("Dimensiune invalidă.\n");
        return;
    }

    if (g_tablou != NULL) {
        free(g_tablou);
        g_tablou = NULL;
        g_dim = 0;
    }

    g_tablou = (int*)malloc(n * sizeof(int));
    if (g_tablou == NULL) {
        printf("Eroare: nu s-a putut aloca memoria.\n");
        return;
    }

    g_dim = n;
    srand((unsigned)time(NULL));
    for (size_t i = 0; i < g_dim; ++i) {
        g_tablou[i] = rand();
    }
    printf("Tabloul a fost inițializat cu %zu numere aleatorii.\n", g_dim);
}

static void afiseaza(void) {
    if (g_tablou == NULL || g_dim == 0) {
        printf("Tabloul nu este alocat sau este gol.\n");
        return;
    }

    printf("Conținut tablou (%zu elemente):\n", g_dim);
    for (size_t i = 0; i < g_dim; ++i) {
        printf("%d", g_tablou[i]);
        if (i + 1 < g_dim) {
            printf(" ");
        }
    }
    printf("\n");
}

static void elibereaza(void) {
    if (g_tablou != NULL) {
        free(g_tablou);
        g_tablou = NULL;
        g_dim = 0;
        printf("Memoria tabloului a fost eliberată.\n");
    } else {
        printf("Nu există memorie de eliberat.\n");
    }
}

// Returnează indexul sau -1 dacă nu există.
static int cautare_liniara(const int* a, size_t n, int cheie) {
    for (size_t i = 0; i < n; ++i) {
        if (a[i] == cheie) {
            return (int)i;
        }
    }
    return -1;
}

// Tabloul trebuie sortat crescător. Returnează indexul sau -1.
static int cautare_binara(const int* a, size_t n, int cheie) {
    size_t st = 0;
    size_t dr = n;

    while (st < dr) {
        size_t mid = st + (dr - st) / 2;
        if (a[mid] == cheie) {
            return (int)mid;
        }
        if (a[mid] < cheie) {
            st = mid + 1;
        } else {
            dr = mid;
        }
    }
    return -1;
}

static void meniu_cautare_liniara(void) {
    if (g_tablou == NULL || g_dim == 0) {
        printf("Inițializați mai întâi tabloul (opțiunea 1).\n");
        return;
    }

    int val = 0;
    printf("Introduceți valoarea căutată: ");
    if (scanf("%d", &val) != 1) {
        printf("Valoare invalidă.\n");
        return;
    }

    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    int idx = cautare_liniara(g_tablou, g_dim, val);
    QueryPerformanceCounter(&t1);

    long long ns = timp_ns(t0, t1);
    if (idx >= 0) {
        printf("Valoarea a fost găsită la indexul %d.\n", idx);
    } else {
        printf("Valoarea nu a fost găsită.\n");
    }
    printf("Timp căutare liniară: %lld ns\n", ns);
}

static void meniu_cautare_binara(void) {
    if (g_tablou == NULL || g_dim == 0) {
        printf("Inițializați mai întâi tabloul (opțiunea 1).\n");
        return;
    }

    int val = 0;
    printf("Introduceți valoarea căutată: ");
    if (scanf("%d", &val) != 1) {
        printf("Valoare invalidă.\n");
        return;
    }

    // Pentru binary search avem nevoie de tablou sortat.
    int* sortat = (int*)malloc(g_dim * sizeof(int));
    if (sortat == NULL) {
        printf("Eroare: nu s-a putut aloca memoria pentru copie.\n");
        return;
    }

    memcpy(sortat, g_tablou, g_dim * sizeof(int));
    qsort(sortat, g_dim, sizeof(int), cmp_int);

    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    int idx = cautare_binara(sortat, g_dim, val);
    QueryPerformanceCounter(&t1);

    long long ns = timp_ns(t0, t1);
    if (idx >= 0) {
        printf("Valoarea a fost găsită în tabloul sortat (copie) la indexul %d.\n", idx);
    } else {
        printf("Valoarea nu a fost găsită.\n");
    }
    printf("Timp căutare binară (doar căutarea): %lld ns\n", ns);

    free(sortat);
}

static void afiseaza_meniu(void) {
    printf("\n    Meniu \n");
    printf("1. Inițializarea tabloului cu numere aleatorii\n");
    printf("2. Afișarea tabloului\n");
    printf("3. Eliberarea memoriei tabloului\n");
    printf("4. Căutare liniară (linear search) + timp\n");
    printf("5. Căutare binară (binary search) + timp\n");
    printf("0. Ieșire\n");
    printf("Alegeți opțiunea: ");
}

int main(void) {
    seteaza_consola_utf8();

    int opt = -1;
    while (opt != 0) {
        afiseaza_meniu();
        if (scanf("%d", &opt) != 1) {
            printf("Input invalid.\n");
            return 0;
        }

        switch (opt) {
            case 1:
                init_random();
                break;
            case 2:
                afiseaza();
                break;
            case 3:
                elibereaza();
                break;
            case 4:
                meniu_cautare_liniara();
                break;
            case 5:
                meniu_cautare_binara();
                break;
            case 0:
                elibereaza();
                printf("La revedere.\n");
                break;
            default:
                printf("Opțiune invalidă.\n");
                break;
        }
    }

    return 0;
}

