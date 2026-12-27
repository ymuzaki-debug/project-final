#ifndef MODUL4_DATABASE_H
#define MODUL4_DATABASE_H

#define _CRT_SECURE_NO_WARNINGS
#include <ctime>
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
    std::string owner;      // Username pemilik tugas
    std::string nama;
    std::string mataKuliah;
    std::string deadline;   // Format YYYY-MM-DD
    double estimasiJam;
    int bobotSks;           // Skala 1 - 6
    int kesulitan;          // Skala 1 - 5
    int progres;            // Skala 0 - 100 (%)
};

// ===================== GLOBAL STATE =====================
extern std::vector<User> daftarUser;
extern std::vector<Tugas> daftarTugas;
extern int nextTugasId;
extern std::string currentUser;
extern std::string currentNama;

// ===================== HELPER UMUM & VALIDASI =====================
std::string trim(const std::string& s);
std::string keLower(std::string s);
std::string bersihkanCSV(std::string s);
std::vector<std::string> splitCSV(const std::string& line);
std::string potongTeks(const std::string& s, size_t maxLen);
void cetakGaris(char ch = '-');
bool bacaBaris(std::string& out);
bool parseIntStrict(const std::string& s, int& out);
bool parseDoubleStrict(const std::string& s, double& out);
std::string inputTeksWajib(const std::string& prompt);
int inputIntRentang(const std::string& prompt, int minVal, int maxVal);
double inputDoublePositif(const std::string& prompt);
void tekanEnter();
std::string tanggalDenganOffset(int offsetHari);
bool parseTanggal(const std::string& raw, tm& out);
std::string inputTanggalValid(const std::string& prompt);

// ===================== DATABASE CSV & HASH =====================
std::string hashPassword(const std::string& password);
void simpanUsers();
bool loadUsers();
void simpanTugas();
bool loadTugas();
void isiDataSimulasiAwalUsers();
void isiDataSimulasiAwalTugas();

#endif // MODUL4_DATABASE_H
