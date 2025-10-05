#include "poscode.hpp"   // incluye la definición de Poscode y funciones relacionadas
#include "utils.hpp"     // incluye funciones de lectura/escritura de códigos y borrado de memoria

#include <iostream>
#include <string>
#include <vector>
#include <chrono>        // para medir tiempo de ejecución
#include <cmath>         // para sqrt (desviación estándar)
#include <cstdlib>       // para std::exit

// función helper para abortar el programa si algo sale mal
static inline void must(bool cond, const std::string& msg){
    if(!cond){ 
        std::cerr << msg << "\n"; // mensaje de error
        std::exit(1);             // corta todo
    }
}

// función que corre un sorteo 5 veces y mide tiempo promedio ± desviación
static void bench_5x(const std::string& name,
                     const std::string& filepath,
                     size_t n,
                     void(*sorter)(Poscode*, size_t))
{
    std::vector<double> ts; ts.reserve(5); // guardamos los 5 tiempos
    for(int rep=0; rep<5; ++rep){
        Poscode* A = readCodes(filepath, n); // leemos los códigos desde archivo
        if(!A){
            std::cerr << " Error " << filepath << " (rep=" << rep << ")\n";
            return; // si no se pudo leer, salimos
        }
        auto t0 = std::chrono::steady_clock::now(); // tiempo inicio
        sorter(A, n);                               // aplicamos el algoritmo
        auto t1 = std::chrono::steady_clock::now(); // tiempo fin
        ts.push_back(std::chrono::duration<double>(t1 - t0).count()); // guardamos duración
        deleteCodes(A); // liberamos memoria
    }
    // calculamos promedio y desviación estándar
    double mu=0, v=0; 
    for(double x:ts) mu+=x; 
    mu/=ts.size();
    for(double x:ts) v+=(x-mu)*(x-mu); 
    v/=ts.size();
    std::cout << name << ": " << mu << " ± " << std::sqrt(v) << " s\n"; // mostramos resultados
}

int main(){
    // definimos los casos de prueba: nombre, ruta del archivo y cantidad de códigos
    struct Case { const char* name; const char* path; size_t n; };
    std::vector<Case> casos = {
        {"500K", "../../codes_500K.txt",  500000},
        {"1M",   "../../codes_1M.txt",   1000000},
        {"10M",  "../../codes_10M.txt", 10000000}
    };

    // Mostrar los primeros 10 elementos ordenados con Radix
    for(const auto& cs : casos){
        Poscode* data = readCodes(cs.path, cs.n); // leemos los códigos
        must(data != nullptr, std::string("No pude leer: ") + cs.path); // aborta si no se puede leer
        radix_sort(data, cs.n); // ordenamos con Radix
        std::cout << "Primeros 10 (ordenados con Radix) de " << cs.name << ":\n";
        for(size_t i=0;i<10 && i<cs.n;++i){
            std::cout << data[i].getData() << "\n"; // mostramos los primeros 10
        }
        std::cout << "\n";
        deleteCodes(data); // liberamos memoria
    }

    // Bench: medimos tiempos de los tres algoritmos
    for(const auto& cs : casos){
        std::cout << "=== Bench 5x " << cs.name << " (" << cs.n << ", " << cs.path << ") ===\n";
        bench_5x("Radix", cs.path, cs.n, radix_sort);
        bench_5x("Quick", cs.path, cs.n, quick_sort);
        bench_5x("Merge", cs.path, cs.n, merge_sort);
        std::cout << "\n";
    }
    return 0;
}
