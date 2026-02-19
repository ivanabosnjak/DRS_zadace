/* 9. Razmak između uzastopnih prostih brojeva 2 i 3 je samo 1, dok je razmak između 
uzastopnih prostih brojeva 7 i 11 je 4. Napiši paralelni program za određivanje 
svih cijelih brojeva manjih od 1.000.000, sa najvećim razmakom između para 
uzastopnih prostih brojeva.
*/

#include <mpi.h>
#include <iostream>
#include <vector>
#include <cmath>

using namespace std;

const int N = 1000000;

// Struktura za čuvanje razmaka
struct GapInfo {
    int gap;
    int p1;
    int p2;
};

// Jednostavno Eratostenovo sito (do sqrt(N))
vector<int> simpleSieve(int limit) {
    vector<bool> isPrime(limit + 1, true);
    vector<int> primes;

    for (int i = 2; i <= limit; i++) {
        if (isPrime[i]) {
            primes.push_back(i);
            for (long long j = 1LL * i * i; j <= limit; j += i)
                isPrime[j] = false;
        }
    }
    return primes;
}

// Segmentirano sito za raspon [start, end]
vector<int> segmentedSieve(int start, int end, const vector<int>& basePrimes) {
    vector<bool> isPrime(end - start + 1, true);
    vector<int> primes;

    for (int p : basePrimes) {
        int first = max(p * p, ((start + p - 1) / p) * p);
        for (int j = first; j <= end; j += p)
            isPrime[j - start] = false;
    }

    for (int i = 0; i < (int)isPrime.size(); i++) {
        if (isPrime[i] && start + i >= 2)
            primes.push_back(start + i);
    }

    return primes;
}

// Pronalaženje najvećeg lokalnog razmaka
GapInfo findLocalMaxGap(const vector<int>& primes) {
    GapInfo g{0, 0, 0};

    for (size_t i = 1; i < primes.size(); i++) {
        int gap = primes[i] - primes[i - 1];
        if (gap > g.gap) {
            g.gap = gap;
            g.p1 = primes[i - 1];
            g.p2 = primes[i];
        }
    }
    return g;
}


int main(int argc, char* argv[]) {
    MPI::Init(argc, argv);

    int rank = MPI::COMM_WORLD.Get_rank();
    int size = MPI::COMM_WORLD.Get_size();

    double startTime = MPI::Wtime();

    // Osnovni prosti brojevi do sqrt(N)
    int sqrtN = static_cast<int>(sqrt(N));
    vector<int> basePrimes = simpleSieve(sqrtN);

    // Podjela opsega
    int chunk = (N - 1) / size;
    int start = rank * chunk + 2;
    int end = (rank == size - 1) ? N : (rank + 1) * chunk + 1;

    cout << "Proces " << rank
         << " obrađuje [" << start << ", " << end << "]" << endl;

    // Lokalni prosti brojevi
    vector<int> localPrimes = segmentedSieve(start, end, basePrimes);

    // Lokalni maksimalni razmak
    GapInfo localGap = findLocalMaxGap(localPrimes);

    int sendData[3] = {localGap.gap, localGap.p1, localGap.p2};
    vector<int> recvData;

    if (rank == 0)
        recvData.resize(size * 3);

    // Gather rezultata
    MPI::COMM_WORLD.Gather(
        sendData, 3, MPI::INT,
        recvData.data(), 3, MPI::INT,
        0
    );

    // Root proces
    if (rank == 0) {
        int maxGap = 0;

        // Za točnost – sekvencijalna provjera granica
        vector<int> allPrimes = simpleSieve(N);

        for (size_t i = 1; i < allPrimes.size(); i++) {
            int gap = allPrimes[i] - allPrimes
