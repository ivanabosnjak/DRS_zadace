/*2. Za slanje ranga procesa 0 upotrijebljen je MPI::Comm.Bcast svim procesima unutar komunikatora. Nakon primitka procesi vraćaju procesu 0 naziv računala koje je primilo poruku. Proces 0 prima poruku od ostalih procesa MPI::Comm.Irecv. Ispisati na zaslon da su primljene poruke na strani procesa 0. Program napisati korištenjem C++ funkcija.  */

#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std;

int main(int argc, char** argv) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    if (size < 2) {
        if (rank == 0)
            cout << "Potrebna su barem dva procesa za ovaj program.\n";
    } else {
        int data = 0;
        char hostname[MPI_MAX_PROCESSOR_NAME];
        int len;

        // Bcast od procesa 0
        MPI::COMM_WORLD.Bcast(&data, 1, MPI::INT, 0);

        // Ostali procesi dohvate hostname i šalju natrag
        if (rank != 0) {
            MPI_Get_processor_name(hostname, &len);
            MPI::COMM_WORLD.Send(hostname, len + 1, MPI::CHAR, 0, 0);
        } else {
            // Proces 0 prima sve poruke
            vector<string> messages;
            for (int i = 1; i < size; i++) {
                char recvbuf[MPI_MAX_PROCESSOR_NAME];
                MPI::COMM_WORLD.Recv(recvbuf, MPI_MAX_PROCESSOR_NAME, MPI::CHAR, i, 0);
                messages.push_back(string(recvbuf));
            }

            cout << "Primljene poruke na strani procesa 0:" << endl;
            for (const string& msg : messages) {
                cout << msg << endl;
            }
        }
    }

    MPI::Finalize();
    return 0;
}