#ifndef MODUL4_DATABASE_H
#define MODUL4_DATABASE_H

#define _CRT_SECURE_NO_WARNINGS
#include <string>
#include <vector>

// ===================== KONFIGURASI =====================
extern const std::string FILE_USERS;
extern const std::string FILE_TUGAS;
extern const double TARGET_JAM_BELAJAR_MINGGU;
extern const int LEBAR;

// ===================== STRUKTUR DATA =====================
struct User {
    std::string username;
    std::string passwordHash;
    std::string namaLengkap;
};

struct Tugas {
    int id;
    std::string owner;
    std::string nama;
    std::string mataKuliah;
    std::string deadline;   // Format YYYY-MM-DD
    double estimasiJam;
    int bobotSks;           // 1 - 6
    int kesulitan;          // 1 - 5
    int progres;            // 0 - 100 (%)
};

// ===================== VARIABEL GLOBAL =====================
extern std::vector<User> daftarUser;
extern std::vector<Tugas> daftarTugas;
extern int nextTugasId;
extern std::string currentUser;
extern std::string currentNama;

// ===================== HELPER & VALIDASI =====================
std::string trim(std::string s);
std::string keLower(std::string s);
std::string bersihkanCSV(std::string s);
std::vector<std::string> splitCSV(std::string line);
std::string potongTeks(std::string s, int maxLen);
void cetakGaris(char ch = '-');
bool bacaBaris(std::string& out);
bool parseIntStrict(std::string s, int& out);
bool parseDoubleStrict(std::string s, double& out);
std::string inputTeksWajib(std::string prompt);
int inputIntRentang(std::string prompt, int minVal, int maxVal);
double inputDoublePositif(std::string prompt);
void tekanEnter();

// ===================== TANGGAL SEDERHANA =====================
void getTanggalSekarang(int& y, int& m, int& d);
bool parseTanggal(std::string raw, int& y, int& m, int& d);
int hitungTotalHari(int y, int m, int d);
std::string tanggalDenganOffset(int offsetHari);
std::string inputTanggalValid(std::string prompt);

// ===================== DATABASE CSV & HASH =====================
std::string hashPassword(std::string password);
void simpanUsers();
bool loadUsers();
void simpanTugas();
bool loadTugas();
void isiDataSimulasiAwalUsers();
void isiDataSimulasiAwalTugas();

#endif // MODUL4_DATABASE_H
