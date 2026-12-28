#include "modul3_tugas_beban.h"
#include "modul2_prioritas.h"
#include "modul4_database.h"

#include <iomanip>
#include <iostream>
#include <vector>

using namespace std;

// ===================== MODUL 3: TAMBAH, HAPUS & BEBAN =====================
void aksiTambahTugas() {
    cout << "\n";
    cetakGaris('-');
    cout << "TAMBAH TUGAS BARU\n";
    cetakGaris('-');

    string nama = inputTeksWajib("Nama Tugas                : ");
    if (nama.empty()) return;
    string mk = inputTeksWajib("Mata Kuliah               : ");
    if (mk.empty()) return;
    string deadline = inputTanggalValid("Deadline (YYYY-MM-DD)     : ");
    double estimasi = inputDoublePositif("Estimasi Kerja (jam)      : ");
    int sks = inputIntRentang("Bobot SKS (1-6)           : ", 1, 6);
    int kesulitan = inputIntRentang("Kesulitan (1-5)           : ", 1, 5);
    int progres = inputIntRentang("Progres Awal (0-100 %)    : ", 0, 100);

    Tugas t = { nextTugasId++, currentUser, nama, mk, deadline, estimasi, sks, kesulitan, progres };
    daftarTugas.push_back(t);
    simpanTugas();

    cout << fixed << setprecision(1)
         << "\n[OK] Tugas tersimpan di " << FILE_TUGAS << ".\n"
         << "     Skor: " << hitungSkorPrioritas(t)
         << " | Status: " << getStatusTugas(t) << "\n";
}

void aksiHapusTugas() {
    tampilTabelTugas();
    if (ambilTugasUserAktif().empty()) return;

    int id = inputIntRentang("\nID tugas yang dihapus (0 batal): ", 0, 1000000);
    if (id == 0) return;

    int idx = cariIndeksById(id);
    if (idx == -1) {
        cout << "[!] ID tugas " << id << " tidak ditemukan di akunmu.\n";
        return;
    }

    string nama = daftarTugas[idx].nama;
    daftarTugas.erase(daftarTugas.begin() + idx);
    simpanTugas();
    cout << "[OK] Tugas '" << nama << "' berhasil dihapus.\n";
}

string getStatusBeban(double totalSisaJam, double& persenBeban) {
    persenBeban = (totalSisaJam / TARGET_JAM_BELAJAR_MINGGU) * 100.0;
    if (persenBeban > 85.0) return "OVERLOAD";
    if (persenBeban >= 60.0) return "PADAT";
    return "AMAN";
}

void tampilRingkasanBeban() {
    vector<Tugas> data = ambilTugasUserAktif();
    int aktif = 0, selesai = 0;
    double totalSisaJam = 0.0;

    for (int i = 0; i < (int)data.size(); i++) {
        if (data[i].progres >= 100) selesai++;
        else aktif++;
        totalSisaJam += hitungSisaJamTugas(data[i]);
    }

    double persen = 0.0;
    string status = getStatusBeban(totalSisaJam, persen);

    cout << "\n";
    cetakGaris('=');
    cout << "            RINGKASAN BEBAN TUGAS MINGGUAN\n";
    cetakGaris('=');
    cout << fixed << setprecision(1)
         << "Akun            : " << currentNama << " (@" << currentUser << ")\n"
         << "Total Tugas     : " << data.size() << " (" << aktif
         << " aktif, " << selesai << " selesai)\n"
         << "Target Belajar  : " << TARGET_JAM_BELAJAR_MINGGU << " jam/minggu (4.0 jam/hr)\n"
         << "Sisa Jam Tugas  : " << totalSisaJam << " jam\n"
         << "Persen Beban    : " << persen << "% -> [" << status << "]\n"
         << "Target Harian   : " << (totalSisaJam / 7.0) << " jam/hari\n";
    cetakGaris('-');

    if (status == "OVERLOAD") {
        cout << "Saran: Beban melebihi target! Dahulukan tugas KRITIS\n"
             << "       dan cicil bertahap mulai hari ini.\n";
    } else if (status == "PADAT") {
        cout << "Saran: Beban cukup padat. Jaga konsistensi belajar\n"
             << "       harian supaya tidak mepet deadline.\n";
    } else {
        cout << "Saran: Beban terkendali. Waktu luang bisa dipakai\n"
             << "       mencicil tugas dengan skor tertinggi.\n";
    }
    cetakGaris('=');
}
