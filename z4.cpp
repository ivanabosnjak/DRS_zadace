/*4. Uporabom MPI-a izraditi simulaciju raspodijeljenog problema n filozofa. Pri svakoj promjeni program mora vizualno prikazati
 za sve filozofe što oni rade. Npr. kada filozof 4 ide jesti, tada treba ispis izgledati otprilike ovako: "Stanje filozofa: X o O X o" 
 (X-jede, O-razmišlja, o-čeka na vilice). Problem pet filozofa. Filozofi obavljaju samo dvije različite aktivnosti: misle ili jedu. 
 To rade na poseban način. Na jednom okruglom stolu nalazi se pet tanjura te pet štapića (između svaka dva tanjura po jedan).
 Filozof prilazi stolu, uzima lijevi štapić, pa desni te jede. Zatim vraća štapiće na stol i odlazi misliti. 
 Program napisati korištenjem C++ funkcija. Ako rad filozofa predstavimo jednim zadatkom onda se on može opisati na sljedeći način:
 filozof i
 ponavljati         
 misliti;         
 jesti;     
do zauvijek; 
*/

#include <mpi.h>
#include <iostream>
#include <unistd.h>

using namespace std;

#define N 5

// stanja
// 'O' - razmišlja
// 'o' - čeka
// 'X' - jede

int left(int i) { return (i + N - 1) % N; }
int right(int i) { return (i + 1) % N; }

int main(int argc, char** argv) {
    MPI::Init(argc, argv);

    int rank, size;
    rank = MPI::COMM_WORLD.Get_rank();
    size = MPI::COMM_WORLD.Get_size();

    if (size != N + 1) {
        if (rank == 0)
            cout << "Program se mora pokrenuti s 6 procesa (1 konobar + 5 filozofa)\n";
        MPI::Finalize();
        return 0;
    }

    // Konobar
    if (rank == 0) {
        char state[N] = {'O','O','O','O','O'};
        MPI::Status status;

        while (true) {
            int philosopher;
            MPI::COMM_WORLD.Recv(&philosopher, 1, MPI::INT, MPI::ANY_SOURCE, 0, status);

            int id = philosopher - 1;

            // zahtjev za jelo
            if (state[id] == 'O') {
                state[id] = 'o';

                if (state[left(id)] != 'X' && state[right(id)] != 'X') {
                    state[id] = 'X';
                }
            }
            // završio s jelom
            else if (state[id] == 'X') {
                state[id] = 'O';
            }

            // ispis stanja
            cout << "Stanje filozofa: ";
            for (int i = 0; i < N; i++)
                cout << state[i] << " ";
            cout << endl;
        }
    }

    // Filozofi
    else {
        while (true) {
            sleep(2); // razmišljanje
            MPI::COMM_WORLD.Send(&rank, 1, MPI::INT, 0, 0);

            sleep(2); // jedenje
            MPI::COMM_WORLD.Send(&rank, 1, MPI::INT, 0, 0);
        }
    }

    MPI::Finalize();
    return 0;
}
