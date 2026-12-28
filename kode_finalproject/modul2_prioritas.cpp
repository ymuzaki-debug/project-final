#include "modul2_prioritas.h"
#include <iomanip>
#include <iostream>
using namespace std;

int hitungSisaHari(string deadlineStr) {
    int yT, mT, dT, yN, mN, dN;
    if (!parseTanggal(deadlineStr, yT, mT, dT)) return 999;
    getTanggalSekarang(yN, mN, dN);
    return hitungTotalHari(yT, mT, dT) - hitungTotalHari(yN, mN, dN);
}

double hitungSisaJamTugas(Tugas t) {
    return (t.progres >= 100) ? 0.0 : t.estimasiJam * (100.0 - t.progres) / 100.0;
}

string getStatusTugas(Tugas t) {
    if (t.progres >= 100) return "SELESAI";
    int sisa = hitungSisaHari(t.deadline);
    if (sisa < 0) return "TERLAMBAT";
    if (sisa <= 2) return "KRITIS";
    if (sisa <= 3) return "MENDESAK";
    return (sisa <= 7) ? "NORMAL" : "SANTAI";
}

double hitungSkorPrioritas(Tugas t) {
    if (t.progres >= 100) return 0.0;
    int sisa = hitungSisaHari(t.deadline);
    double urg = (sisa <= 0) ? 10.0 : (sisa == 1) ? 8.0 : (sisa == 2) ? 7.0 : (sisa == 3) ? 5.0 : (sisa <= 7) ? 3.0 : 1.5;
    double jam = hitungSisaJamTugas(t);
    if (jam > 20.0) jam = 20.0;
    return (urg * 4.0) + (t.bobotSks * 2.5) + (t.kesulitan * 2.0) + (jam * 0.5);
}

bool perluDitukar(Tugas a, Tugas b) {
    if ((a.progres >= 100) != (b.progres >= 100)) return (a.progres >= 100);
    double sA = hitungSkorPrioritas(a), sB = hitungSkorPrioritas(b);
    if (sA != sB) return sA < sB;
    int hA = hitungSisaHari(a.deadline), hB = hitungSisaHari(b.deadline);
    return (hA != hB) ? (hA > hB) : (a.id > b.id);
}

void urutkanTugasVec(vector<Tugas>& data) {
    int n = (int)data.size();
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (perluDitukar(data[j], data[j + 1])) { Tugas tmp = data[j]; data[j] = data[j + 1]; data[j + 1] = tmp; }
}

vector<Tugas> ambilTugasUserAktif() {
    vector<Tugas> hasil;
    for (int i = 0; i < (int)daftarTugas.size(); i++)
        if (daftarTugas[i].owner == currentUser) hasil.push_back(daftarTugas[i]);
    urutkanTugasVec(hasil);
    return hasil;
}

int cariIndeksById(int id) {
    for (int i = 0; i < (int)daftarTugas.size(); i++)
        if (daftarTugas[i].id == id && daftarTugas[i].owner == currentUser) return i;
    return -1;
}

string teksSisaHari(Tugas t) {
    if (t.progres >= 100) return "Selesai";
    int sisa = hitungSisaHari(t.deadline);
    if (sisa < 0) return "Telat " + to_string(-sisa) + " hr";
    return (sisa == 0) ? "Hari ini" : (to_string(sisa) + " hr lagi");
}

void tampilBannerPengingat() {
    vector<Tugas> data = ambilTugasUserAktif(), mepet;
    for (int i = 0; i < (int)data.size(); i++) {
        string st = getStatusTugas(data[i]);
        if (st == "TERLAMBAT" || st == "KRITIS" || st == "MENDESAK") mepet.push_back(data[i]);
    }
    if (mepet.empty()) { cout << "[OK] Tidak ada tugas dengan deadline mepet.\n"; return; }
    cetakGaris('!'); cout << "PENGINGAT DEADLINE MEPET:\n";
    for (int i = 0; i < (int)mepet.size(); i++)
        cout << "  - [" << getStatusTugas(mepet[i]) << "] " << potongTeks(mepet[i].nama, 38) << "\n"
             << "    " << mepet[i].deadline << " | " << teksSisaHari(mepet[i]) << " | Prog " << mepet[i].progres << "%\n";
    cetakGaris('!');
}

void tampilTabelTugas() {
    vector<Tugas> data = ambilTugasUserAktif();
    cout << "\n"; cetakGaris('='); cout << "         DAFTAR TUGAS (URUT PRIORITAS TERTINGGI)\n"; cetakGaris('=');
    if (data.empty()) { cout << "  (Belum ada tugas di akun ini.)\n"; cetakGaris('='); return; }
    cout << left << setw(3) << "ID" << setw(20) << "Tugas" << setw(11) << "Deadline" << setw(6) << "Skor" << setw(6) << "Prog" << "Status\n";
    cetakGaris('-');
    for (int i = 0; i < (int)data.size(); i++) {
        Tugas t = data[i];
        cout << left << setw(3) << t.id << setw(20) << potongTeks(t.nama, 18) << setw(11) << t.deadline
             << fixed << setprecision(1) << setw(6) << hitungSkorPrioritas(t) << setw(6) << (to_string(t.progres) + "%") << getStatusTugas(t) << "\n"
             << "   " << potongTeks(t.mataKuliah, 22) << " | " << teksSisaHari(t) << " | Sisa " << fixed << setprecision(1) << hitungSisaJamTugas(t) << "j\n";
    }
    cetakGaris('=');
}

void aksiUpdateProgres() {
    tampilTabelTugas();
    if (ambilTugasUserAktif().empty()) return;
    int id = inputIntRentang("\nID tugas yang diupdate (0 batal): ", 0, 1000000);
    if (id == 0) return;
    int idx = cariIndeksById(id);
    if (idx == -1) { cout << "[!] ID tugas " << id << " tidak ditemukan di akunmu.\n"; return; }
    cout << "Tugas   : " << daftarTugas[idx].nama << " (sekarang " << daftarTugas[idx].progres << "%)\n";
    daftarTugas[idx].progres = inputIntRentang("Progres baru (0-100 %): ", 0, 100);
    Tugas u = daftarTugas[idx]; simpanTugas();
    cout << fixed << setprecision(1) << "[OK] Progres -> " << u.progres << "% | Status: " << getStatusTugas(u) << " | Skor: " << hitungSkorPrioritas(u) << "\n";
    if (u.progres == 100) cout << "     Tugas SELESAI dan turun ke urutan paling bawah.\n";
}
