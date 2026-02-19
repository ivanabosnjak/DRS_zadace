/*3. Generirati proizvoljnu matricu. Distribuirati pojedni redak pojedinom računalu(procesu). Formirati donju trokutastu matricu sa ispisom naziva računala(procesa) koji je ispisao pojedini redak. Program napisati korištenjem C++ funkcija.*/

#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std;

int main(int argc, char** argv) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    vector<vector<int>> matrix = {
        {1,2,3,4},
        {4,5,6,7},
        {9,8,7,6},
        {5,4,7,6}
    };

    int n = matrix.size();

    if (size < n + 1) {
        if (rank == 0)
            cout << "Potrebno je barem " << n+1 << " procesa.\n";
        MPI::Finalize();
        return 0;
    }

    if (rank == 0) {
        // proces 0 šalje svaki red
        for (int i = 0; i < n; i++) {
            MPI::COMM_WORLD.Send(matrix[i].data(), n, MPI::INT, i+1, 0);
        }
    }
    else if (rank <= n) {
        vector<int> row(n);
        MPI::COMM_WORLD.Recv(row.data(), n, MPI::INT, 0, 0);

        // donja trokutasta matrica
        for (int j = rank; j < n; j++) {
            row[j] = 0;
        }

        cout << "Proces " << rank << " ispisuje red: ";
        for (int x : row)
            cout << x << " ";
        cout << endl;
    }

    MPI::Finalize();
    return 0;
}
