#include "modul2_prioritas.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>

using namespace std;

// ===================== MODUL 2: PRIORITAS & PROGRES =====================
int hitungSisaHari(const string& deadlineStr) {
    tm target = {};
    if (!parseTanggal(deadlineStr, target)) return 999;

    time_t now = time(nullptr);
    tm hariIni = *localtime(&now);
    hariIni.tm_hour = 0;
    hariIni.tm_min = 0;
    hariIni.tm_sec = 0;
    hariIni.tm_isdst = -1;

    time_t tNow = mktime(&hariIni);
    time_t tTarget = mktime(&target);
    double selisihDetik = difftime(tTarget, tNow);
    return static_cast<int>(llround(selisihDetik / 86400.0));
}

double hitungSisaJamTugas(const Tugas& t) {
    if (t.progres >= 100) return 0.0;
    return t.estimasiJam * (100.0 - t.progres) / 100.0;
}

string getStatusTugas(const Tugas& t) {
    if (t.progres >= 100) return "SELESAI";
    int sisa = hitungSisaHari(t.deadline);
    if (sisa < 0) return "TERLAMBAT";
    if (sisa <= 2) return "KRITIS";
    if (sisa <= 3) return "MENDESAK";
    if (sisa <= 7) return "NORMAL";
    return "SANTAI";
}

double hitungSkorPrioritas(const Tugas& t) {
    if (t.progres >= 100) return 0.0;
    int sisa = hitungSisaHari(t.deadline);
    double urgensi = 1.5;
    if (sisa <= 0) urgensi = 10.0;
    else if (sisa == 1) urgensi = 8.0;
    else if (sisa == 2) urgensi = 7.0;
    else if (sisa == 3) urgensi = 5.0;
    else if (sisa <= 7) urgensi = 3.0;

    double sisaJam = hitungSisaJamTugas(t);
    double faktorJam = min(sisaJam, 20.0) * 0.5;
    return (urgensi * 4.0) + (t.bobotSks * 2.5) + (t.kesulitan * 2.0) + faktorJam;
}

void urutkanTugasVec(vector<Tugas>& data) {
    sort(data.begin(), data.end(), [](const Tugas& a, const Tugas& b) {
        bool selesaiA = (a.progres >= 100);
        bool selesaiB = (b.progres >= 100);
        if (selesaiA != selesaiB) return !selesaiA;

        double skorA = hitungSkorPrioritas(a);
        double skorB = hitungSkorPrioritas(b);
        if (fabs(skorA - skorB) > 1e-6) return skorA > skorB;

        int sisaA = hitungSisaHari(a.deadline);
        int sisaB = hitungSisaHari(b.deadline);
        if (sisaA != sisaB) return sisaA < sisaB;

        return a.id < b.id;
        });
}

vector<Tugas> ambilTugasUserAktif() {
    vector<Tugas> hasil;
    for (size_t i = 0; i < daftarTugas.size(); i++) {
        if (daftarTugas[i].owner == currentUser) {
            hasil.push_back(daftarTugas[i]);
        }
    }
    urutkanTugasVec(hasil);
    return hasil;
}

int cariIndeksById(int id) {
    for (size_t i = 0; i < daftarTugas.size(); i++) {
        if (daftarTugas[i].id == id && daftarTugas[i].owner == currentUser) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void tampilBannerPengingat() {
    vector<Tugas> milikUser = ambilTugasUserAktif();
    vector<Tugas> mepet;
    for (size_t i = 0; i < milikUser.size(); i++) {
        string st = getStatusTugas(milikUser[i]);
        if (st == "TERLAMBAT" || st == "KRITIS" || st == "MENDESAK") {
            mepet.push_back(milikUser[i]);
        }
    }

    if (mepet.empty()) {
        cout << "[OK] Tidak ada tugas dengan deadline mepet.\n";
        return;
    }

    cetakGaris('!');
    cout << "PENGINGAT DEADLINE MEPET:\n";
    for (size_t i = 0; i < mepet.size(); i++) {
        int sisa = hitungSisaHari(mepet[i].deadline);
        string teksSisa = (sisa < 0) ? ("Telat " + to_string(-sisa) + " hr")
            : (sisa == 0) ? "Hari ini!"
            : (to_string(sisa) + " hr lagi");
        cout << "  - [" << getStatusTugas(mepet[i]) << "] "
            << potongTeks(mepet[i].nama, 38) << "\n"
            << "    " << mepet[i].deadline << " | " << teksSisa
            << " | Prog " << mepet[i].progres << "%\n";
    }
    cetakGaris('!');
}

void tampilTabelTugas() {
    vector<Tugas> data = ambilTugasUserAktif();
    cout << "\n";
    cetakGaris('=');
    cout << "         DAFTAR TUGAS (URUT PRIORITAS TERTINGGI)\n";
    cetakGaris('=');

    if (data.empty()) {
        cout << "  (Belum ada tugas di akun ini.)\n";
        cetakGaris('=');
        return;
    }

    cout << left
        << setw(3) << "ID"
        << setw(20) << "Tugas"
        << setw(11) << "Deadline"
        << setw(6) << "Skor"
        << setw(6) << "Prog"
        << "Status\n";
    cetakGaris('-');

    for (size_t i = 0; i < data.size(); i++) {
        const Tugas& t = data[i];
        int sisa = hitungSisaHari(t.deadline);
        string teksSisa = (t.progres >= 100) ? "Selesai"
            : (sisa < 0) ? ("Telat " + to_string(-sisa) + " hr")
            : (sisa == 0) ? "Hari ini"
            : (to_string(sisa) + " hr lagi");

        cout << left
            << setw(3) << t.id
            << setw(20) << potongTeks(t.nama, 18)
            << setw(11) << t.deadline
            << fixed << setprecision(1) << setw(6) << hitungSkorPrioritas(t)
            << setw(6) << (to_string(t.progres) + "%")
            << getStatusTugas(t) << "\n"
            << "   " << potongTeks(t.mataKuliah, 22)
            << " | " << teksSisa
            << " | Sisa " << fixed << setprecision(1) << hitungSisaJamTugas(t) << "j\n";
    }
    cetakGaris('=');
}

void aksiUpdateProgres() {
    tampilTabelTugas();
    if (ambilTugasUserAktif().empty()) return;

    int id = inputIntRentang("\nID tugas yang diupdate (0 batal): ", 0, 1000000);
    if (id == 0) return;

    int idx = cariIndeksById(id);
    if (idx == -1) {
        cout << "[!] ID tugas " << id << " tidak ditemukan di akunmu.\n";
        return;
    }

    cout << "Tugas   : " << daftarTugas[idx].nama
        << " (sekarang " << daftarTugas[idx].progres << "%)\n";
    daftarTugas[idx].progres = inputIntRentang("Progres baru (0-100 %): ", 0, 100);
    Tugas updated = daftarTugas[idx];
    simpanTugas();

    cout << fixed << setprecision(1)
        << "[OK] Progres -> " << updated.progres << "% | "
        << "Status: " << getStatusTugas(updated)
        << " | Skor: " << hitungSkorPrioritas(updated) << "\n";
    if (updated.progres == 100) {
        cout << "     Tugas SELESAI dan turun ke urutan paling bawah.\n";
    }
}
