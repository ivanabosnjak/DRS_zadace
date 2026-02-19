/* 6. Napišite program u kojem će svi procesi generirati jedan nasumičan broj, nakon čega će jedan od procesa
 načiniti aritmetičku sumu brojeva svih procesa koristeći operaciju redukcije, te će dobivenu aritmetičku 
 srednju vrijednost poslati svim ostalim procesima. Procesi će nakon toga izračunati odstupanje u postocima u odnosu na 
 dobivenu srednju vrijednost. Koristite isključivo kolektivnu komunikaciju. Program napisati korištenjem C++ funkcija. */

#include <iostream>
#include <cstdlib>
#include <cmath>
#include <mpi.h>

using namespace std;

int main(int argc, char* argv[]) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    srand((unsigned)time(NULL) + rank * 1000); // bolji seed
    double c = rand() % 100;                  // nasumični broj
    double sum = 0;
    double prosjek = 0;

    // Redukcija (sumiranje svih brojeva)
    MPI::COMM_WORLD.Reduce(&c, &sum, 1, MPI::DOUBLE, MPI::SUM, 0);

    // Proces 0 računa prosjek
    if (rank == 0) {
        prosjek = sum / size;
    }

    // Prosjek šalje svima
    MPI::COMM_WORLD.Bcast(&prosjek, 1, MPI::DOUBLE, 0);

    // Računanje odstupanja u postocima
    double odstupanje = fabs((c - prosjek) / prosjek * 100.0);

    cout << "Proces " << rank 
         << " generirani broj: " << c 
         << ", prosjek: " << prosjek 
         << ", odstupanje: " << odstupanje << "%" << endl;

    MPI::Finalize();
    return 0;
}
