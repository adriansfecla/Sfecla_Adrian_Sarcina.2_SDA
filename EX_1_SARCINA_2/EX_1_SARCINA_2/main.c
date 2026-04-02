#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int *g_tablou = NULL;
static size_t g_dim = 0;

static void swap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

/* Sortari O(n^2) */

static void selection_sort(int *a, size_t n) {
    for (size_t i = 0; i < n; i++) {
        size_t min_i = i;
        for (size_t j = i + 1; j < n; j++)
            if (a[j] < a[min_i])
                min_i = j;
        if (min_i != i)
            swap(&a[i], &a[min_i]);
    }
}

static void insertion_sort(int *a, size_t n) {
    for (size_t i = 1; i < n; i++) {
        int cheie = a[i];
        size_t j = i;
        while (j > 0 && a[j - 1] > cheie) {
            a[j] = a[j - 1];
            j--;
        }
        a[j] = cheie;
    }
}

static void bubble_sort(int *a, size_t n) {
    for (size_t i = 0; i + 1 < n; i++) {
        int schimbat = 0;
        for (size_t j = 0; j + 1 < n - i; j++) {
            if (a[j] > a[j + 1]) {
                swap(&a[j], &a[j + 1]);
                schimbat = 1;
            }
        }
        if (!schimbat)
            break;
    }
}

/* Merge sort */

static void merge(int *a, int *tmp, size_t st, size_t mij, size_t dr) {
    size_t i = st, j = mij + 1, k = st;
    while (i <= mij && j <= dr) {
        if (a[i] <= a[j])
            tmp[k++] = a[i++];
        else
            tmp[k++] = a[j++];
    }
    while (i <= mij)
        tmp[k++] = a[i++];
    while (j <= dr)
        tmp[k++] = a[j++];
    for (i = st; i <= dr; i++)
        a[i] = tmp[i];
}

static void merge_sort_rec(int *a, int *tmp, size_t st, size_t dr) {
    if (st >= dr)
        return;
    size_t mij = st + (dr - st) / 2;
    merge_sort_rec(a, tmp, st, mij);
    merge_sort_rec(a, tmp, mij + 1, dr);
    merge(a, tmp, st, mij, dr);
}

static void merge_sort(int *a, size_t n) {
    if (n <= 1)
        return;
    int *tmp = (int *)malloc(n * sizeof(int));
    if (!tmp)
        return;
    merge_sort_rec(a, tmp, 0, n - 1);
    free(tmp);
}

/* Quick sort (Lomuto) */

static size_t partition(int *a, size_t st, size_t dr) {
    int pivot = a[dr];
    size_t i = st;
    for (size_t j = st; j < dr; j++) {
        if (a[j] <= pivot) {
            swap(&a[i], &a[j]);
            i++;
        }
    }
    swap(&a[i], &a[dr]);
    return i;
}

static void quick_sort_rec(int *a, size_t st, size_t dr) {
    if (st >= dr)
        return;
    size_t p = partition(a, st, dr);
    if (p > st)
        quick_sort_rec(a, st, p - 1);
    if (p < dr)
        quick_sort_rec(a, p + 1, dr);
}

static void quick_sort(int *a, size_t n) {
    if (n <= 1)
        return;
    quick_sort_rec(a, 0, n - 1);
}

/* Heap sort */

static void heapify(int *a, size_t n, size_t i) {
    size_t largest = i;
    size_t stg = 2 * i + 1;
    size_t dr = 2 * i + 2;
    if (stg < n && a[stg] > a[largest])
        largest = stg;
    if (dr < n && a[dr] > a[largest])
        largest = dr;
    if (largest != i) {
        swap(&a[i], &a[largest]);
        heapify(a, n, largest);
    }
}

static void heap_sort(int *a, size_t n) {
    if (n <= 1)
        return;
    size_t i = n / 2;
    while (i > 0) {
        i--;
        heapify(a, n, i);
    }
    for (size_t k = n; k > 1; k--) {
        swap(&a[0], &a[k - 1]);
        heapify(a, k - 1, 0);
    }
}

/* Copie tablou pentru sortare (nu distruge datele originale dinainte de masurare) */

static int *copie_tablou(void) {
    if (!g_tablou || g_dim == 0)
        return NULL;
    int *c = (int *)malloc(g_dim * sizeof(int));
    if (c)
        memcpy(c, g_tablou, g_dim * sizeof(int));
    return c;
}

static void afisare_tablou(void) {
    if (!g_tablou || g_dim == 0) {
        printf("Tabloul nu este alocat sau este gol.\n");
        return;
    }
    printf("Tablou (%zu elemente): ", g_dim);
    for (size_t i = 0; i < g_dim; i++)
        printf("%d ", g_tablou[i]);
    printf("\n");
}

static void initializare_aleator(void) {
    size_t n;
    printf("Introduceti numarul de elemente: ");
    if (scanf("%zu", &n) != 1 || n == 0) {
        printf("Dimensiune invalida.\n");
        return;
    }
    int *nou = (int *)realloc(g_tablou, n * sizeof(int));
    if (!nou) {
        printf("Eroare la alocarea memoriei.\n");
        return;
    }
    g_tablou = nou;
    g_dim = n;
    for (size_t i = 0; i < g_dim; i++)
        g_tablou[i] = rand();
    printf("Tabloul a fost initializat cu %zu numere aleatorii.\n", g_dim);
}

static void eliberare(void) {
    free(g_tablou);
    g_tablou = NULL;
    g_dim = 0;
    printf("Memoria a fost eliberata.\n");
}

static void meniu_sort_on2(void) {
    if (!g_tablou || g_dim == 0) {
        printf("Alocati si initializati tabloul mai intai (optiunea 1).\n");
        return;
    }
    printf("1 - Selection sort\n");
    printf("2 - Insertion sort\n");
    printf("3 - Bubble sort\n");
    printf("Alegeti metoda: ");
    int c;
    if (scanf("%d", &c) != 1) {
        printf("Intrare invalida.\n");
        return;
    }
    int *w = copie_tablou();
    if (!w) {
        printf("Eroare la alocarea memoriei pentru sortare.\n");
        return;
    }
    clock_t t0 = clock();
    switch (c) {
    case 1:
        selection_sort(w, g_dim);
        printf("Metoda: selection sort\n");
        break;
    case 2:
        insertion_sort(w, g_dim);
        printf("Metoda: insertion sort\n");
        break;
    case 3:
        bubble_sort(w, g_dim);
        printf("Metoda: bubble sort\n");
        break;
    default:
        printf("Optiune invalida.\n");
        free(w);
        return;
    }
    clock_t t1 = clock();
    double sec = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
    printf("Timp de executie: %.6f secunde (%.3f ms)\n", sec, sec * 1000.0);
    free(g_tablou);
    g_tablou = w;
}

static void meniu_sort_nlogn(void) {
    if (!g_tablou || g_dim == 0) {
        printf("Alocati si initializati tabloul mai intai (optiunea 1).\n");
        return;
    }
    printf("1 - Merge sort\n");
    printf("2 - Quick sort\n");
    printf("3 - Heap sort\n");
    printf("Alegeti metoda: ");
    int c;
    if (scanf("%d", &c) != 1) {
        printf("Intrare invalida.\n");
        return;
    }
    int *w = copie_tablou();
    if (!w) {
        printf("Eroare la alocarea memoriei pentru sortare.\n");
        return;
    }
    clock_t t0 = clock();
    switch (c) {
    case 1:
        merge_sort(w, g_dim);
        printf("Metoda: merge sort\n");
        break;
    case 2:
        quick_sort(w, g_dim);
        printf("Metoda: quick sort\n");
        break;
    case 3:
        heap_sort(w, g_dim);
        printf("Metoda: heap sort\n");
        break;
    default:
        printf("Optiune invalida.\n");
        free(w);
        return;
    }
    clock_t t1 = clock();
    double sec = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;
    printf("Timp de executie: %.6f secunde (%.3f ms)\n", sec, sec * 1000.0);
    free(g_tablou);
    g_tablou = w;
}

static void meniu_principal(void) {
    printf("\n    Meniu\n");
    printf("1. Initializare tablou cu numere aleatorii\n");
    printf("2. Afisare tablou\n");
    printf("3. Eliberare memorie\n");
    printf("4. Sortare (selection / insertion / bubble) + timp\n");
    printf("5. Sortare (merge / quick / heap) + timp\n");
    printf("0. Iesire\n");
    printf("Optiune: ");
}

int main(void) {
    srand((unsigned)time(NULL));
    int opt;
    for (;;) {
        meniu_principal();
        if (scanf("%d", &opt) != 1) {
            printf("Sfarsit intrare.\n");
            break;
        }
        switch (opt) {
        case 0:
            eliberare();
            return 0;
        case 1:
            initializare_aleator();
            break;
        case 2:
            afisare_tablou();
            break;
        case 3:
            eliberare();
            break;
        case 4:
            meniu_sort_on2();
            break;
        case 5:
            meniu_sort_nlogn();
            break;
        default:
            printf("Optiune necunoscuta.\n");
            break;
        }
    }
    return 0;
}
