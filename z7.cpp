/* 7. Treba napraviti Kvazi šahovsku igru. Igra se odvija na kvadratnoj ploči dimenzija 𝑚 × 𝑚
 U igri sudjeluju tri vrste figura: top, lovac i pijun. Top se kreće kao i u standardnoj 
šahovskoj igri, tj. vertikalno ili horizontalno za proizvoljan broj mjesta. Lovcu je 
dozvoljena kretnja samo po jedno mjesto dijagonalno od mjesta na kome se trenutno nalazi,
 a pijunu samo po jedno mjesto vertikalno ili horizontalno. Top je jači od lovca,
 lovac je jači od pijuna, a pijun je jači od topa. Kada se dvije različite figure 
nađu na istom polju, ostaje ona koja je jača.  
Ukoliko neka figura odigra na polje gdje se već nalazi figura istog tipa, ta figura jede
 dolazeću figuru, tj. uzima se da je jača jer brani svoju teritoriju. Figure se proizvoljno 
kreću po ploči u ovisnosti od svog tipa, i ne mogu odigrati potez izvan ploče. Ukoliko figura
 ipak izabere da se kreće izvan ploče, ostaje u mjestu. Igra se završava kada na ploči ostane
 jedna figura, i ta figura je označena kao pobjednik. Program napisati korištenjem C++ funkcija.
 
U MPI programu prvo kreirati strukture:
 Figura: int id – id figure,
 int x – globalna x koordinata figure, 
int y – globalna y koordinata figure, 
int tip – tip figure, 
0-top, 1-lovac, 2-pijun, 
int brojPojedenih – koliko je figura pojela drugih figura,
 int brojPoteza – broj odigranih poteza figure,  i 
Polje:
 int id – id figure koja se nalazi na polju (-1 označava da je polje prazno), 
int tip – tip figure koja se nalazi na danom polju 

Učitati dimenziju ploče m. Smatrati da je m djeljivo brojem procesa. Učitati i broj figura na svakom procesu. 
Inicijalno, svaki proces treba postaviti sve figure na dijelu ploče za 
koji je zadužen, vodeći računa o tome da se na jednom polju može naći samo jedna figura. 
Koordinate x i y figure su globalne. U svakom koraku igre svaka figura odigra po jedan 
potez sve dok se igra ne završi, odnosno dok ne ostane jedna figura na ploči. Ispisati
 koja je figura pobjednik i koliko je ta figura pojela drugih figura.*/


#include <mpi.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <unistd.h>

using namespace std;

struct Figura {
    int id;
    int x, y;
    int tip; // 0-top, 1-lovac, 2-pijun
    int brojPojedenih;
    int brojPoteza;
    int ziva; // pomocno polje (1=ziva, 0=mrtva)
};

struct Polje {
    int id;  // id figure (-1 = prazno)
    int tip; // tip figure
};

// Provjerava je li figura a jača od figure b
// Top (0) > Lovac (1) > Pijun (2) > Top (0) - kružna hijerarhija
bool jaJaca(int tipA, int tipB) {
    return (tipA == 0 && tipB == 1) ||  // top jači od lovca
           (tipA == 1 && tipB == 2) ||  // lovac jači od pijuna
           (tipA == 2 && tipB == 0);    // pijun jači od topa
}

// Generira validan potez za datu figuru
void generirajPotez(Figura& fig, int m, int& dx, int& dy) {
    dx = 0;
    dy = 0;
    
    if (fig.tip == 0) { // TOP - vertikalno ili horizontalno više polja
        int dir = rand() % 4;
        int dist = rand() % (m - 1) + 1; // 1 do m-1 polja
        if (dir == 0) dx = dist;       // desno
        else if (dir == 1) dx = -dist; // lijevo
        else if (dir == 2) dy = dist;  // dolje
        else dy = -dist;               // gore
    }
    else if (fig.tip == 1) { // LOVAC - dijagonalno 1 polje
        int dir = rand() % 4;
        if (dir == 0) { dx = 1; dy = 1; }
        else if (dir == 1) { dx = 1; dy = -1; }
        else if (dir == 2) { dx = -1; dy = 1; }
        else { dx = -1; dy = -1; }
    }
    else { // PIJUN - vertikalno ili horizontalno 1 polje
        int dir = rand() % 4;
        if (dir == 0) dx = 1;
        else if (dir == 1) dx = -1;
        else if (dir == 2) dy = 1;
        else dy = -1;
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    srand(time(NULL) + rank * 1000 + getpid());
    
    int m, brojFiguraPoProcesu;
    
    if (rank == 0) {
        cout << "Unesite dimenziju ploče m: ";
        cin >> m;
        cout << "Unesite broj figura po procesu: ";
        cin >> brojFiguraPoProcesu;
    }
    
    MPI_Bcast(&m, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&brojFiguraPoProcesu, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    int ukupnoFigura = size * brojFiguraPoProcesu;
    
    // Kreiranje MPI tipa za Figura
    MPI_Datatype MPI_FIGURA;
    int blocklengths[7] = {1, 1, 1, 1, 1, 1, 1};
    MPI_Aint offsets[7];
    offsets[0] = offsetof(Figura, id);
    offsets[1] = offsetof(Figura, x);
    offsets[2] = offsetof(Figura, y);
    offsets[3] = offsetof(Figura, tip);
    offsets[4] = offsetof(Figura, brojPojedenih);
    offsets[5] = offsetof(Figura, brojPoteza);
    offsets[6] = offsetof(Figura, ziva);
    MPI_Datatype types[7] = {MPI_INT, MPI_INT, MPI_INT, MPI_INT, MPI_INT, MPI_INT, MPI_INT};
    MPI_Type_create_struct(7, blocklengths, offsets, types, &MPI_FIGURA);
    MPI_Type_commit(&MPI_FIGURA);
    
    vector<Figura> sveFigure(ukupnoFigura);
    vector<vector<Polje>> ploca(m, vector<Polje>(m));
    
    // Inicijalizacija na root procesu
    if (rank == 0) {
        // Inicijalizuj praznu ploču
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < m; j++) {
                ploca[i][j].id = -1;
                ploca[i][j].tip = -1;
            }
        }
        
        // Postavi figure
        int figId = 0;
        for (int proc = 0; proc < size; proc++) {
            for (int f = 0; f < brojFiguraPoProcesu; f++) {
                int x, y;
                // Nađi slobodno mjesto
                do {
                    x = rand() % m;
                    y = rand() % m;
                } while (ploca[x][y].id != -1);
                
                sveFigure[figId].id = figId;
                sveFigure[figId].x = x;
                sveFigure[figId].y = y;
                sveFigure[figId].tip = figId % 3; // rotira tipove
                sveFigure[figId].brojPojedenih = 0;
                sveFigure[figId].brojPoteza = 0;
                sveFigure[figId].ziva = 1;
                
                ploca[x][y].id = figId;
                ploca[x][y].tip = sveFigure[figId].tip;
                
                figId++;
            }
        }
        
        cout << "\nPočetna pozicija:\n";
        for (int i = 0; i < ukupnoFigura; i++) {
            if (sveFigure[i].ziva) {
                string tipNaziv = (sveFigure[i].tip == 0) ? "Top" : 
                                  (sveFigure[i].tip == 1) ? "Lovac" : "Pijun";
                cout << "Figura " << i << " (" << tipNaziv 
                     << ") na poziciji (" << sveFigure[i].x << "," << sveFigure[i].y << ")\n";
            }
        }
        cout << "\n";
    }
    
    // Simulacija igre
    int korak = 0;
    while (true) {
        korak++;
        
        // Broadcast trenutnog stanja
        MPI_Bcast(sveFigure.data(), ukupnoFigura, MPI_FIGURA, 0, MPI_COMM_WORLD);
        
        // Svaki proces generira poteze za svoje figure
        struct Potez {
            int dx, dy;
        };
        vector<Potez> mojiPotezi(brojFiguraPoProcesu);
        
        for (int i = 0; i < brojFiguraPoProcesu; i++) {
            int figId = rank * brojFiguraPoProcesu + i;
            if (figId < ukupnoFigura && sveFigure[figId].ziva) {
                generirajPotez(sveFigure[figId], m, mojiPotezi[i].dx, mojiPotezi[i].dy);
            } else {
                mojiPotezi[i].dx = 0;
                mojiPotezi[i].dy = 0;
            }
        }
        
        // Skupi sve poteze na root (koristi Gather umjesto Reduce)
        vector<Potez> sviPotezi(ukupnoFigura);
        MPI_Gather(mojiPotezi.data(), brojFiguraPoProcesu * 2, MPI_INT, 
                   sviPotezi.data(), brojFiguraPoProcesu * 2, MPI_INT, 
                   0, MPI_COMM_WORLD);
        
        if (rank == 0) {
            if (korak % 10 == 0) {
                int zivih = 0;
                for (int i = 0; i < ukupnoFigura; i++) {
                    if (sveFigure[i].ziva) zivih++;
                }
                cout << "Korak " << korak << ": preostalo " << zivih << " figura\n";
            }
            
            // Odigraj sve poteze
            for (int i = 0; i < ukupnoFigura; i++) {
                if (!sveFigure[i].ziva) continue;
                
                int dx = sviPotezi[i].dx;
                int dy = sviPotezi[i].dy;
                
                int nx = sveFigure[i].x + dx;
                int ny = sveFigure[i].y + dy;
                
                // Provjeri granice
                if (nx < 0 || nx >= m || ny < 0 || ny >= m) {
                    continue; // ostaje na mjestu
                }
                
                sveFigure[i].brojPoteza++;
                
                int drugiId = ploca[nx][ny].id;
                
                if (drugiId == -1) {
                    // Prazno polje - pomjeri figuru
                    ploca[sveFigure[i].x][sveFigure[i].y].id = -1;
                    ploca[sveFigure[i].x][sveFigure[i].y].tip = -1;
                    sveFigure[i].x = nx;
                    sveFigure[i].y = ny;
                    ploca[nx][ny].id = i;
                    ploca[nx][ny].tip = sveFigure[i].tip;
                }
                else if (drugiId != i) {
                    // Sudara se sa drugom figurom
                    if (sveFigure[i].tip == sveFigure[drugiId].tip) {
                        // Isti tip - brani teritoriju (drugi jede prvog)
                        sveFigure[i].ziva = 0;
                        sveFigure[drugiId].brojPojedenih++;
                        ploca[sveFigure[i].x][sveFigure[i].y].id = -1;
                        ploca[sveFigure[i].x][sveFigure[i].y].tip = -1;
                    }
                    else if (jaJaca(sveFigure[i].tip, sveFigure[drugiId].tip)) {
                        // i je jača - pojede drugu
                        sveFigure[drugiId].ziva = 0;
                        sveFigure[i].brojPojedenih++;
                        ploca[sveFigure[i].x][sveFigure[i].y].id = -1;
                        ploca[sveFigure[i].x][sveFigure[i].y].tip = -1;
                        sveFigure[i].x = nx;
                        sveFigure[i].y = ny;
                        ploca[nx][ny].id = i;
                        ploca[nx][ny].tip = sveFigure[i].tip;
                    }
                    else {
                        // drugi je jači - pojede prvog
                        sveFigure[i].ziva = 0;
                        sveFigure[drugiId].brojPojedenih++;
                        ploca[sveFigure[i].x][sveFigure[i].y].id = -1;
                        ploca[sveFigure[i].x][sveFigure[i].y].tip = -1;
                    }
                }
            }
            
            // Provjeri kraj igre
            int zivih = 0;
            int pobjednikId = -1;
            for (int i = 0; i < ukupnoFigura; i++) {
                if (sveFigure[i].ziva) {
                    zivih++;
                    pobjednikId = i;
                }
            }
            
            if (zivih <= 1) {
                cout << "\n========================================\n";
                cout << "KRAJ IGRE nakon " << korak << " koraka\n";
                cout << "========================================\n";
                if (pobjednikId >= 0) {
                    string tipNaziv = (sveFigure[pobjednikId].tip == 0) ? "Top" : 
                                      (sveFigure[pobjednikId].tip == 1) ? "Lovac" : "Pijun";
                    cout << "POBJEDNIK: Figura " << pobjednikId << " (" << tipNaziv << ")\n";
                    cout << "Broj pojedenih figura: " << sveFigure[pobjednikId].brojPojedenih << "\n";
                    cout << "Broj poteza: " << sveFigure[pobjednikId].brojPoteza << "\n";
                    cout << "Pozicija: (" << sveFigure[pobjednikId].x << "," << sveFigure[pobjednikId].y << ")\n";
                } else {
                    cout << "Nema pobjednika (sve figure eliminirane)\n";
                }
                cout << "========================================\n";
                break;
            }
            
            // Sigurnosni limit za prevenciju beskonačne petlje
            if (korak > 10000) {
                cout << "\nDostignut maksimalan broj koraka (10000)\n";
                break;
            }
        }
        
        // Sinhroniziraj sve procese
        int nastaviti = 1;
        if (rank == 0) {
            int zivih = 0;
            for (int i = 0; i < ukupnoFigura; i++) {
                if (sveFigure[i].ziva) zivih++;
            }
            nastaviti = (zivih > 1) ? 1 : 0;
        }
        MPI_Bcast(&nastaviti, 1, MPI_INT, 0, MPI_COMM_WORLD);
        
        if (!nastaviti) break;
        
        MPI_Barrier(MPI_COMM_WORLD);
    }
    
    MPI_Type_free(&MPI_FIGURA);
    MPI_Finalize();
    return 0;
}
