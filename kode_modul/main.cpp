#include "modul1_auth.h"
#include "modul2_prioritas.h"
#include "modul3_tugas_beban.h"
#include "modul4_database.h"

#include <iostream>
#include <string>

using namespace std;

// ===================== MODUL 4: MENU UTAMA & MAIN =====================
void menuUtama() {
    while (true) {
        cout << "\n";
        cetakGaris('=');
        cout << "        SECRET DOOR - MANAJEMEN TUGAS (C++ CLI)\n";
        cout << "        Akun: " << currentNama << " (@" << currentUser << ")\n";
        cetakGaris('=');
        tampilBannerPengingat();
        cout << "\nMENU UTAMA:\n"
            << "  1. Lihat Semua Tugas (Urut Prioritas)\n"
            << "  2. Tambah Tugas Baru\n"
            << "  3. Update Progres Tugas (0-100%)\n"
            << "  4. Hapus Tugas\n"
            << "  5. Ringkasan Beban Mingguan\n"
            << "  0. Logout\n";
        cetakGaris('-');

        cout << "Pilih menu (0-5): ";
        string rawPilihan;
        if (!bacaBaris(rawPilihan)) break;

        int pilihan = -1;
        if (!parseIntStrict(rawPilihan, pilihan)) {
            cout << "[!] Masukkan angka 0 sampai 5.\n";
            continue;
        }

        switch (pilihan) {
        case 1: tampilTabelTugas();     tekanEnter(); break;
        case 2: aksiTambahTugas();      tekanEnter(); break;
        case 3: aksiUpdateProgres();    tekanEnter(); break;
        case 4: aksiHapusTugas();       tekanEnter(); break;
        case 5: tampilRingkasanBeban(); tekanEnter(); break;
        case 0:
            simpanTugas();
            cout << "\n[OK] Logout dari @" << currentUser << ".\n";
            currentUser = "";
            currentNama = "";
            return;
        default:
            cout << "[!] Pilihan tidak valid (0-5).\n";
            break;
        }
    }
}

int main() {
    if (!loadUsers() || daftarUser.empty()) {
        isiDataSimulasiAwalUsers();
    }
    if (!loadTugas()) {
        isiDataSimulasiAwalTugas();
    }

    while (true) {
        cout << "\n";
        cetakGaris('=');
        cout << "     SECRET DOOR - APLIKASI MANAJEMEN TUGAS (C++)\n";
        cetakGaris('=');
        cout << "  1. Login\n"
            << "  2. Daftar Akun Baru\n"
            << "  0. Keluar\n";
        cetakGaris('-');

        cout << "Pilih menu (0-2): ";
        string rawPilihan;
        if (!bacaBaris(rawPilihan)) break;

        int pilihan = -1;
        if (!parseIntStrict(rawPilihan, pilihan)) {
            cout << "[!] Masukkan angka 0 sampai 2.\n";
            continue;
        }

        if (pilihan == 1) {
            if (aksiLogin()) menuUtama();
        }
        else if (pilihan == 2) {
            aksiRegister();
            tekanEnter();
        }
        else if (pilihan == 0) {
            simpanUsers();
            simpanTugas();
            cout << "\nData tersimpan di " << FILE_USERS << " dan "
                << FILE_TUGAS << ". Sampai jumpa!\n";
            return 0;
        }
        else {
            cout << "[!] Pilihan tidak valid (0-2).\n";
        }
    }

    return 0;
}
