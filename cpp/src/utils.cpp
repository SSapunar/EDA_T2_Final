#include "utils.hpp"
#include <iostream>
#include <fstream>

#include "sorters.hpp"

#include <vector>
#include <algorithm>
#include <stdexcept>
#include <cctype>

// Funciones que solo hacen de puente pa' llamar a los verdaderos ordenadores
void quick_sort(Poscode *A, size_t n){
    Sorters::quick_sort(A, n);
}
void merge_sort(Poscode *A, size_t n){
    Sorters::merge_sort(A, n);
}
void radix_sort(Poscode *A, size_t n){
    Sorters::radix_sort(A, n);
}

// Leer los códigos desde un archivo y guardarlos en un arreglo
Poscode *readCodes(const std::string &strfile, size_t n){
    std::ifstream inputFile(strfile);
    if (!inputFile.is_open()) {
        // Si no se pudo abrir el portón (archivo), reclamo altiro
        std::cerr << "Error: Unable to open the file!" << std::endl;
        return nullptr;
    }

    std::vector<std::string> lines;
    lines.reserve(n); // reservar espacio pa' no agrandarlo a cada rato
    std::string line;
    for(size_t i = 0; i < n; i++){
        // Si faltan líneas en el archivo, se corta la faena
        if(!std::getline(inputFile, line)){
            throw std::runtime_error("El archivo tiene menos líneas que n.");
        }
        lines.push_back(line);
    }
    inputFile.close();

    // Aquí se arma el corral de Poscodes
    Poscode *codes = new Poscode[n];
    for(size_t i = 0; i < n; ++i){
        codes[i] = Poscode(lines[i]);
    }
    return codes;
}

// Liberar los animales (memoria) cuando ya no se usan
void deleteCodes(Poscode *codes){
    if (codes != nullptr) {
        delete[] codes;
    }
}

// ================== SORTERS ==================
namespace {
struct Node {
    size_t idx;
    Node*  next;
    explicit Node(size_t i): idx(i), next(nullptr) {}
};
} // anon

// Función pa' decidir en qué balde (bucket) va cada código
int Sorters::bucket_value(Poscode& pc, int p){
    if(p < 1 || p > 6) throw std::runtime_error("p debe estar en [1..6]");
    int i = p - 1;
    char c = pc.getValue((size_t)i); // sacar el caracter de la posición

    if(i <= 3){ // si es de las primeras 4 posiciones → tiene que ser número
        if(c < '0' || c > '9') throw std::runtime_error("Se esperaba dígito 0..9 en columnas 1..4");
        return c - '0';
    }else{      // si es de las últimas → tiene que ser letra
        if(c >= 'a' && c <= 'z') c = char(c - 'a' + 'A'); // convertir a mayúscula
        if(c < 'A' || c > 'Z') throw std::runtime_error("Se esperaba letra A..Z en columnas 5..6");
        return c - 'A';
    }
}

// CountingSort estable usando listas enlazadas pa' cada balde
void Sorters::counting_sort(Poscode *A, size_t n, int p, int M){
    if(!A || n==0) return;
    // Validar que el balde corresponda a números o letras según la posición
    if(!(((p>=1 && p<=4) && M==10) || ((p==5 || p==6) && M==26)))
        throw std::runtime_error("Par (p,M) inválido para counting_sort");

    std::vector<Node*> heads((size_t)M, nullptr);
    std::vector<Node*> tails((size_t)M, nullptr);

    // Aquí se meten los indices a cada balde (inserción O(1))
    for(size_t i = 0; i < n; ++i){
        int b = bucket_value(A[i], p);
        if(b < 0 || b >= M) throw std::runtime_error("Bucket fuera de rango");
        Node* nd = new Node(i);
        if(!heads[(size_t)b]){
            heads[(size_t)b] = tails[(size_t)b] = nd;
        }else{
            tails[(size_t)b]->next = nd;
            tails[(size_t)b] = nd;
        }
    }

    // Aquí se recoge todo en orden estable
    std::vector<Poscode> tmp;
    tmp.reserve(n);
    for(int b = 0; b < M; ++b){
        Node* cur = heads[(size_t)b];
        while(cur){
            tmp.push_back(A[cur->idx]);
            Node* nxt = cur->next;
            delete cur; // liberar la vaquita (nodo) cuando ya no se usa
            cur = nxt;
        }
        heads[(size_t)b] = tails[(size_t)b] = nullptr;
    }

    // Copiar el resultado de vuelta al corral principal
    for(size_t i = 0; i < n; ++i) A[i] = tmp[i];
}

// Comparador de Poscodes (como ver cuál caballo es menor)
bool Sorters::leq(Poscode& a, Poscode& b){
    return a.getData() <= b.getData();
}

// QuickSort → típico dividir y conquistar
int Sorters::q_partition(Poscode *A, int l, int r){
    Poscode pivot = A[r]; // el último se usa como pivote
    int i = l;
    for(int j = l; j < r; ++j){
        if(leq(A[j], pivot)){
            std::swap(A[i], A[j]); // si es menor, lo ponemos al ladito
            ++i;
        }
    }
    std::swap(A[i], A[r]); // poner el pivote en su lugar
    return i;
}
void Sorters::qsort_rec(Poscode *A, int l, int r){
    if(l >= r) return; // si ya no queda nada que ordenar, cortar
    int p = q_partition(A, l, r);
    qsort_rec(A, l, p - 1);
    qsort_rec(A, p + 1, r);
}

// MergeSort → divide la tropa en dos, y luego junta ordenado
void Sorters::merge(Poscode *A, int l, int m, int r, std::vector<Poscode>& tmp){
    int i = l, j = m + 1, k = l;
    while(i <= m && j <= r){
        if(leq(A[i], A[j])) tmp[k++] = A[i++];
        else                tmp[k++] = A[j++];
    }
    while(i <= m) tmp[k++] = A[i++];
    while(j <= r) tmp[k++] = A[j++];
    for(int t = l; t <= r; ++t) A[t] = std::move(tmp[t]);
}
void Sorters::msort_rec(Poscode *A, int l, int r, std::vector<Poscode>& tmp){
    if(l >= r) return;
    int m = l + (r - l)/2;
    msort_rec(A, l, m, tmp);
    msort_rec(A, m + 1, r, tmp);
    merge(A, l, m, r, tmp);
}

// Funciones públicas pa' que desde afuera se use cada algoritmo
void Sorters::quick_sort(Poscode *A, size_t n){
    if(!A || n == 0) return;
    qsort_rec(A, 0, (int)n - 1);
}
void Sorters::merge_sort(Poscode *A, size_t n){
    if(!A || n == 0) return;
    std::vector<Poscode> tmp(n);
    msort_rec(A, 0, (int)n - 1, tmp);
}
void Sorters::radix_sort(Poscode *A, size_t n){
    if(!A || n == 0) return;
    // Ordenar primero por letras
    counting_sort(A, n, /*p=*/6, /*M=*/26);
    counting_sort(A, n, /*p=*/5, /*M=*/26);
    // Después por números
    counting_sort(A, n, /*p=*/4, /*M=*/10);
    counting_sort(A, n, /*p=*/3, /*M=*/10);
    counting_sort(A, n, /*p=*/2, /*M=*/10);
    counting_sort(A, n, /*p=*/1, /*M=*/10);
}

