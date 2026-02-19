/* 5. Napišite program korištenjem C++ funkcija u kojem će svi procesi učitati podatke
iz proizvoljne datoteke, sinkronizirati se na barijeri, te zatim ispisati učitane elemente, 
i to na način da proces 0 ispiše prvi, proces 1 drugi itd. 
Program mora biti moguće izvršiti na proizvoljnom broju procesa bez gubitka funkcionalnosti.
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <mpi.h>

using namespace std;

int main(int argc, char* argv[]) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    vector<int> data;
    int num;

    ifstream file("podaci.txt");
    while (file >> num) {
        data.push_back(num);
    }
    file.close();

    // svi čekaju da učitavanje završi
    MPI::COMM_WORLD.Barrier();

    // ispis po redu procesa
    for (int p = 0; p < size; p++) {
        if (rank == p) {
            for (int i = rank; i < data.size(); i += size) {
                cout << "Proces " << rank << " je procitao: " << data[i] << endl;
            }
        }
        MPI::COMM_WORLD.Barrier(); // čeka sljedeći proces
    }

    MPI::Finalize();
    return 0;
}
