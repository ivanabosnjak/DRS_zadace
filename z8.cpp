/* 8. Svaki procesor ima niz podataka od 100 elemenata (vektor). Svaki od tih lokalnih vektora je dio jednog većeg, globalnog.
 Potrebno je izračunati srednju vrijednost svih elemenata u globalnom vektoru. Preferirani postupak jest taj, da se podaci daju 
 matičnom procesu pomoću MPI::Comm.Gather funkcije, zbroje elementi dobivenog vektora, podijele s ukupnim brojem elemenata i 
 rezultat se pošalje svim procesima. Napišite program koji će izvršiti naveden postupak u C++ programskom jeziku. */

#include <mpi.h>
#include <iostream>
#include <vector>

using namespace std;

const int LOCAL_SIZE = 100;

// Inicijalizacija lokalnog vektora
void inicijalizirajLokalniVektor(vector<double>& localData, int rank) {
    for (int i = 0; i < LOCAL_SIZE; i++) {
        localData[i] = rank * LOCAL_SIZE + i + 1;
    }
}

// Izračun lokalne sume (opcionalno, za provjeru)
double izracunajLokalnuSumu(const vector<double>& localData) {
    double suma = 0.0;
    for (double x : localData)
        suma += x;
    return suma;
}

// Prikupljanje svih lokalnih vektora na root proces
vector<double> prikupiGlobalniVektor(const vector<double>& localData,
                                     int rank, int size) {
    vector<double> globalData;

    if (rank == 0)
        globalData.resize(size * LOCAL_SIZE);

    MPI::COMM_WORLD.Gather(
        localData.data(),
        LOCAL_SIZE,
        MPI::DOUBLE,
        globalData.data(),
        LOCAL_SIZE,
        MPI::DOUBLE,
        0
    );

    return globalData;
}

// Izračun globalnog prosjeka (samo root)
double izracunajGlobalniProsjek(const vector<double>& globalData,
                                int ukupnoElemenata) {
    double suma = 0.0;
    for (double x : globalData)
        suma += x;

    return suma / ukupnoElemenata;
}

int main(int argc, char* argv[]) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    // Lokalni vektor svakog procesa
    vector<double> localData(LOCAL_SIZE);

    // 1. Inicijalizacija lokalnih podataka
    inicijalizirajLokalniVektor(localData, rank);

    // Lokalni prosjek (informativno)
    double localSum = izracunajLokalnuSumu(localData);
    double localAvg = localSum / LOCAL_SIZE;

    cout << "Proces " << rank
         << " ima lokalni prosjek: " << localAvg << endl;

    // 2. Gather – prikupljanje svih vektora na root
    vector<double> globalData =
        prikupiGlobalniVektor(localData, rank, size);

    double globalAvg = 0.0;

    // 3. Root računa globalni prosjek
    if (rank == 0) {
        int ukupnoElemenata = size * LOCAL_SIZE;
        globalAvg = izracunajGlobalniProsjek(globalData, ukupnoElemenata);

        cout << "\n=== REZULTAT NA ROOT PROCESU ===\n";
        cout << "Ukupan broj elemenata: " << ukupnoElemenata << endl;
        cout << "Globalni prosjek: " << globalAvg << endl;
        cout << "================================\n";
    }

    // 4. Broadcast rezultata svim procesima
    MPI::COMM_WORLD.Bcast(&globalAvg, 1, MPI::DOUBLE, 0);

    // 5. Svi procesi ispisuju rezultat
    cout << "Proces " << rank
         << " primio globalni prosjek: " << globalAvg << endl;

    MPI::Finalize();
    return 0;
}
