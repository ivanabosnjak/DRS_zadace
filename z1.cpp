/*1. Napišite program korištenjem C++ funkcija u kojem će jedan proces poslati vektor od 100 elemenata
 svim ostalim procesima, nakon čega će svaki proces vratiti taj vektor procesu pošiljatelju, 
ali uvećan za N+1, gdje je N broj procesa. Pripazite na količinu vraćenih podataka. */

#include <mpi.h>
#include <iostream>
#include <vector>

using namespace std;

const int VEL = 100;

// Funkcija za inicijalizaciju vektora (samo root)
void inicijalizirajVektor(vector<int>& vektor, int rank) {
    if (rank == 0) {
        for (int i = 0; i < VEL; ++i)
            vektor[i] = i + 1;
    }
}

// Funkcija za uvećavanje vektora za N+1
void uvecajVektor(vector<int>& vektor, int size) {
    for (int& el : vektor)
        el += size + 1;
}

// Funkcija za broadcast vektora
void posaljiVektor(vector<int>& vektor) {
    MPI::COMM_WORLD.Bcast(vektor.data(), VEL, MPI::INT, 0);
}

// Funkcija za prikupljanje svih vektora na root
vector<int> prikupiSveVektore(const vector<int>& lokalniVektor, int rank, int size) {
    vector<int> sviVektori;
    if (rank == 0)
        sviVektori.resize(size * VEL);

    MPI::COMM_WORLD.Gather(
        lokalniVektor.data(),
        VEL,
        MPI::INT,
        sviVektori.data(),
        VEL,
        MPI::INT,
        0
    );

    return sviVektori;
}

// Funkcija za ispis prvih 10 elemenata svakog vektora
void ispisiVektore(const vector<int>& sviVektori, int size) {
    for (int p = 0; p < size; ++p) {
        cout << "Proces " << p << ": ";
        for (int i = 0; i < 10; ++i)
            cout << sviVektori[p * VEL + i] << " ";
        cout << "...\n";
    }
}

int main(int argc, char* argv[])
{
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    vector<int> vektor(VEL);

    inicijalizirajVektor(vektor, rank);

    posaljiVektor(vektor);

    uvecajVektor(vektor, size);

    vector<int> sviVektori = prikupiSveVektore(vektor, rank, size);

    if (rank == 0) {
        ispisiVektore(sviVektori, size);
    }

    MPI::Finalize();
    return 0;
}
