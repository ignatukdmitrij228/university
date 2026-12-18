#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>

// представление графа - списки смежности

typedef struct Edge {
    int v;              // смежная вершина 
    int w;              // вес ребра; для невзвешенного = 1 
    struct Edge* next;  // следующий сосед в списке
} Edge;

typedef struct {
    int   n;            // число вершин 
    int   m;            // число рёбер 
    int   weighted;     // 0 — невзвешенный, 1 — взвешенный
    Edge** adj;         // adj[i] — голова списка соседей вершины i, i = 1..n 
} Graph;

// добавление неориентированного ребра

static void add_edge(Graph* g, int u, int v, int w)
{
    Edge* p = (Edge*)malloc(sizeof(Edge));
    p->v = v; p->w = w; p->next = g->adj[u]; g->adj[u] = p;

    p = (Edge*)malloc(sizeof(Edge));
    p->v = u; p->w = w; p->next = g->adj[v]; g->adj[v] = p;

    g->m++;
}

// чтение графа из файла

static int read_graph(const char* fname, Graph* g)
{
    FILE* f = fopen(fname, "r");
    if (!f) { fprintf(stderr, "ne otkryt %s\n", fname); return 0; }

    char line[256];

// шапка: первая непустая строка 

    int n = 0, weighted = 0;
    int header_ok = 0;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d %d", &n, &weighted) >= 1) { header_ok = 1; break; }
    }
    if (!header_ok || n < 0) {
        fprintf(stderr, "%s: plokhoye n\n", fname);
        fclose(f); return 0;
    }

    g->n = n;
    g->m = 0;
    g->weighted = weighted ? 1 : 0;
    g->adj = (Edge**)calloc(n + 1, sizeof(Edge*));
    if (!g->adj) { fclose(f); return 0; }

 // рёбра: по одной строке 

    while (fgets(line, sizeof(line), f)) {
        int u = 0, v = 0, w = 1;
        int got = sscanf(line, "%d %d %d", &u, &v, &w);
        if (got < 2) continue;              // пустая строка или мусор 

        if (u < 1 || u > g->n || v < 1 || v > g->n) {
            fprintf(stderr, "%s: rebro (%d,%d) vne [1..%d], propusk\n",
                fname, u, v, g->n);
            continue;
        }
        if (u == v) {
            fprintf(stderr, "%s: petlya (%d,%d), propusk\n", fname, u, v);
            continue;
        }
        add_edge(g, u, v, w);
    }

    fclose(f);
    return 1;
}

// освобождение памяти 

static void free_graph(Graph* g)
{
    for (int i = 1; i <= g->n; i++) {
        Edge* e = g->adj[i];
        while (e) { Edge* nx = e->next; free(e); e = nx; }
    }
    free(g->adj);
    g->adj = NULL;
    g->n = g->m = 0;
}

// поиск в глубину (DFS) — итеративный, без рекурсии

static void dfs_iter(const Graph* g, int s, int* visited, int* stack)
{
    int top = 0;
    stack[top++] = s;
    visited[s] = 1;

    while (top > 0) {
        int u = stack[--top];
        for (const Edge* e = g->adj[u]; e; e = e->next) {
            if (!visited[e->v]) {
                visited[e->v] = 1;
                stack[top++] = e->v;
            }
        }
    }
}

// поиск в ширину (BFS) — итеративный, с очередью

static void bfs_iter(const Graph* g, int s, int* visited, int* queue)
{
    int head = 0, tail = 0;
    queue[tail++] = s;
    visited[s] = 1;

    while (head < tail) {
        int u = queue[head++];
        for (const Edge* e = g->adj[u]; e; e = e->next) {
            if (!visited[e->v]) {
                visited[e->v] = 1;
                queue[tail++] = e->v;
            }
        }
    }
}
// число компонент связности 

static int components_dfs(const Graph* g, int* visited, int* buf)
{
    int k = 0;
    for (int i = 1; i <= g->n; i++) visited[i] = 0;
    for (int i = 1; i <= g->n; i++) {
        if (!visited[i]) { k++; dfs_iter(g, i, visited, buf); }
    }
    return k;
}

static int components_bfs(const Graph* g, int* visited, int* buf)
{
    int k = 0;
    for (int i = 1; i <= g->n; i++) visited[i] = 0;
    for (int i = 1; i <= g->n; i++) {
        if (!visited[i]) { k++; bfs_iter(g, i, visited, buf); }
    }
    return k;
}

// выводы матриц

// матрица смежности: A[i][j] = w(i,j) если ребро есть, иначе 0

static void print_matrix_adj(const Graph* g)
{
    int N = g->n;
    int** A = (int**)malloc((N + 1) * sizeof(int*));
    for (int i = 0; i <= N; i++) A[i] = (int*)calloc(N + 1, sizeof(int));

    for (int u = 1; u <= N; u++)
        for (const Edge* e = g->adj[u]; e; e = e->next)
            A[u][e->v] = e->w;

    printf("Matritsa smezhnosti:\n     ");
    for (int j = 1; j <= N; j++) printf("%4d", j);
    printf("\n");
    for (int i = 1; i <= N; i++) {
        printf("%4d:", i);
        for (int j = 1; j <= N; j++) printf("%4d", A[i][j]);
        printf("\n");
    }

    for (int i = 0; i <= N; i++) free(A[i]);
    free(A);
}

// матрица инцидентности: B[i][e] = w(e) если вершина i инцидентна ребру e, иначе 0. Каждое ребро берём один раз (u < v)

static void print_matrix_inc(const Graph* g)
{
    int N = g->n, M = g->m;

    int* eu = (int*)malloc((M + 1) * sizeof(int));
    int* ev = (int*)malloc((M + 1) * sizeof(int));
    int* ew = (int*)malloc((M + 1) * sizeof(int));
    int idx = 0;
    for (int u = 1; u <= N; u++)
        for (const Edge* e = g->adj[u]; e; e = e->next)
            if (u < e->v) { idx++; eu[idx] = u; ev[idx] = e->v; ew[idx] = e->w; }

    int** B = (int**)malloc((N + 1) * sizeof(int*));
    for (int i = 0; i <= N; i++) B[i] = (int*)calloc(M + 1, sizeof(int));
    for (int e = 1; e <= M; e++) { B[eu[e]][e] = ew[e]; B[ev[e]][e] = ew[e]; }

    printf("Matritsa intsidentnosti (stolbtsy — ryobra):\n     ");
    for (int e = 1; e <= M; e++) printf("%4d", e);
    printf("\n");
    for (int i = 1; i <= N; i++) {
        printf("%4d:", i);
        for (int e = 1; e <= M; e++) printf("%4d", B[i][e]);
        printf("\n");
    }

    for (int i = 0; i <= N; i++) free(B[i]);
    free(B);
    free(eu); free(ev); free(ew);
}

// вывод списков смежности 
static void print_adj(const Graph* g)
{
    printf("Spiski smezhnosti:\n");
    for (int i = 1; i <= g->n; i++) {
        printf("  %d:", i);
        for (const Edge* e = g->adj[i]; e; e = e->next)
            printf(" %d(w=%d)", e->v, e->w);
        printf("\n");
    }
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <graph-file>\n", argv[0]);
        return 1;
    }

    Graph g;
    if (!read_graph(argv[1], &g)) return 1;

    int* visited = (int*)malloc((g.n + 1) * sizeof(int));
    int* buf = (int*)malloc((g.n + 1) * sizeof(int));  /* стек и очередь */
    if (!visited || !buf) {
        free(visited); free(buf); free_graph(&g); return 1;
    }

    printf("Fayl: %s\n", argv[1]);
    printf("Vershin: %d, ryober: %d, vzveshennyy: %s\n\n",
        g.n, g.m, g.weighted ? "da" : "net");

    print_adj(&g);
    printf("\n");
    print_matrix_adj(&g);
    printf("\n");
    print_matrix_inc(&g);
    printf("\n");

    int k_dfs = components_dfs(&g, visited, buf);
    int k_bfs = components_bfs(&g, visited, buf);

    printf("Komponent svyaznosti (DFS): %d\n", k_dfs);
    printf("Komponent svyaznosti (BFS): %d\n", k_bfs);
    if (k_dfs != k_bfs)
        printf("VNIMANIYE: rezultaty DFS i BFS ne sovpali!\n");

    free(visited);
    free(buf);
    free_graph(&g);
    return 0;
}