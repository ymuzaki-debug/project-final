#include "modul4_database.h"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace std;

const string FILE_USERS = "users.csv", FILE_TUGAS = "tugas.csv";
const double TARGET_JAM_BELAJAR_MINGGU = 28.0;
const int LEBAR = 58;
vector<User> daftarUser;
vector<Tugas> daftarTugas;
int nextTugasId = 1;
string currentUser = "", currentNama = "";

string trim(string s) {
    int a = 0, b = (int)s.size();
    for (; a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'); a++);
    for (; b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'); b--);
    return s.substr(a, b - a);
}
string keLower(string s) {
    for (int i = 0; i < (int)s.size(); i++) if (s[i] >= 'A' && s[i] <= 'Z') s[i] += 32;
    return s;
}
string bersihkanCSV(string s) {
    for (int i = 0; i < (int)s.size(); i++) { if (s[i] == ',') s[i] = ';'; if (s[i] == '\r' || s[i] == '\n') s[i] = ' '; }
    return trim(s);
}
vector<string> splitCSV(string line) {
    vector<string> cols; string temp = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == '\r') continue;
        if (line[i] == ',') { cols.push_back(temp); temp = ""; } else temp += line[i];
    }
    cols.push_back(temp); return cols;
}
string potongTeks(string s, int maxLen) {
    return ((int)s.size() <= maxLen) ? s : (maxLen <= 2 ? s.substr(0, maxLen) : s.substr(0, maxLen - 2) + "..");
}
void cetakGaris(char ch) { for (int i = 0; i < LEBAR; i++) cout << ch; cout << "\n"; }
bool bacaBaris(string& out) {
    if (!getline(cin, out)) return false;
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
}
bool parseIntStrict(string s, int& out) {
    s = trim(s); if (s.empty() || (s == "-")) return false;
    for (int i = (s[0] == '-'); i < (int)s.size(); i++) if (s[i] < '0' || s[i] > '9') return false;
    try { out = stoi(s); return true; } catch (...) { return false; }
}
bool parseDoubleStrict(string s, double& out) {
    s = trim(s); int dot = 0; bool d = false;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '.') { if (++dot > 1) return false; } else if (s[i] >= '0' && s[i] <= '9') d = true; else return false;
    }
    if (!d) return false;
    try { out = stod(s); return true; } catch (...) { return false; }
}
string inputTeksWajib(string prompt) {
    for (;;) { cout << prompt; string s; if (!bacaBaris(s)) return ""; if (!trim(s).empty()) return trim(s); cout << "  [!] Input tidak boleh kosong.\n"; }
}
int inputIntRentang(string prompt, int minVal, int maxVal) {
    for (;;) { cout << prompt; string s; int v = 0; if (!bacaBaris(s)) return minVal; if (parseIntStrict(s, v) && v >= minVal && v <= maxVal) return v; cout << "  [!] Masukkan angka bulat " << minVal << " sampai " << maxVal << ".\n"; }
}
double inputDoublePositif(string prompt) {
    for (;;) { cout << prompt; string s; double v = 0.0; if (!bacaBaris(s)) return 1.0; if (parseDoubleStrict(s, v) && v > 0.0) return v; cout << "  [!] Masukkan angka > 0 (pakai titik, misal 2.5).\n"; }
}
void tekanEnter() { cout << "\nTekan Enter untuk lanjut..."; string d; bacaBaris(d); }

int jumlahHariDalamBulan(int y, int m) {
    int h[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))) ? 29 : h[m];
}
void getTanggalSekarang(int& y, int& m, int& d) {
    time_t now = time(0); tm* t = localtime(&now); y = t->tm_year + 1900; m = t->tm_mon + 1; d = t->tm_mday;
}
bool parseTanggal(string raw, int& y, int& m, int& d) {
    string s = trim(raw);
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    if (!parseIntStrict(s.substr(0, 4), y) || !parseIntStrict(s.substr(5, 2), m) || !parseIntStrict(s.substr(8, 2), d)) return false;
    return (y >= 1970 && y <= 2100 && m >= 1 && m <= 12 && d >= 1 && d <= jumlahHariDalamBulan(y, m));
}
int hitungTotalHari(int y, int m, int d) {
    int total = d;
    for (int th = 1970; th < y; th++) total += ((th % 4 == 0 && th % 100 != 0) || (th % 400 == 0)) ? 366 : 365;
    for (int bl = 1; bl < m; bl++) total += jumlahHariDalamBulan(y, bl);
    return total;
}
string tanggalDenganOffset(int offsetHari) {
    int y, m, d; getTanggalSekarang(y, m, d); d += offsetHari;
    for (; d > jumlahHariDalamBulan(y, m); ) { d -= jumlahHariDalamBulan(y, m); if (++m > 12) { m = 1; y++; } }
    return to_string(y) + "-" + (m < 10 ? "0" : "") + to_string(m) + "-" + (d < 10 ? "0" : "") + to_string(d);
}
string inputTanggalValid(string prompt) {
    for (;;) {
        string raw = inputTeksWajib(prompt); int y, m, d;
        if (raw.empty()) return tanggalDenganOffset(1);
        if (parseTanggal(raw, y, m, d)) return trim(raw);
        cout << "  [!] Format salah. Pakai YYYY-MM-DD (misal " << tanggalDenganOffset(1) << ").\n";
    }
}

string hashPassword(string password) {
    long long h = 0;
    for (int i = 0; i < (int)password.size(); i++) h = (h * 31 + (unsigned char)password[i]) % 1000000007LL;
    return to_string(h);
}
void simpanUsers() {
    ofstream f(FILE_USERS); if (!f.is_open()) return;
    f << "username,password_hash,nama_lengkap\n";
    for (int i = 0; i < (int)daftarUser.size(); i++) f << bersihkanCSV(daftarUser[i].username) << "," << bersihkanCSV(daftarUser[i].passwordHash) << "," << bersihkanCSV(daftarUser[i].namaLengkap) << "\n";
}
bool loadUsers() {
    ifstream f(FILE_USERS); if (!f.is_open()) return false;
    daftarUser.clear(); string line; bool head = true;
    for (; getline(f, line); ) {
        if (head) { head = false; continue; }
        vector<string> c = splitCSV(line);
        if (c.size() >= 3 && !trim(c[0]).empty() && !trim(c[1]).empty()) daftarUser.push_back({ keLower(trim(c[0])), trim(c[1]), trim(c[2]) });
    }
    return true;
}
void simpanTugas() {
    ofstream f(FILE_TUGAS); if (!f.is_open()) return;
    f << "id,owner,nama,mata_kuliah,deadline,estimasi_jam,bobot_sks,kesulitan,progres\n";
    for (int i = 0; i < (int)daftarTugas.size(); i++) {
        Tugas t = daftarTugas[i];
        f << t.id << "," << bersihkanCSV(t.owner) << "," << bersihkanCSV(t.nama) << "," << bersihkanCSV(t.mataKuliah) << ","
          << bersihkanCSV(t.deadline) << "," << fixed << setprecision(1) << t.estimasiJam << "," << t.bobotSks << "," << t.kesulitan << "," << t.progres << "\n";
    }
}
bool loadTugas() {
    ifstream f(FILE_TUGAS); if (!f.is_open()) return false;
    daftarTugas.clear(); nextTugasId = 1; string line; bool head = true;
    for (; getline(f, line); ) {
        if (head) { head = false; if (line.find("owner") == string::npos) return false; continue; }
        vector<string> c = splitCSV(line); Tugas t;
        if (c.size() < 9 || !parseIntStrict(c[0], t.id) || !parseDoubleStrict(c[5], t.estimasiJam) || t.estimasiJam < 0.0) continue;
        if (!parseIntStrict(c[6], t.bobotSks) || !parseIntStrict(c[7], t.kesulitan) || !parseIntStrict(c[8], t.progres)) continue;
        t.owner = keLower(trim(c[1])); t.nama = trim(c[2]); t.mataKuliah = trim(c[3]); t.deadline = trim(c[4]);
        if (t.progres < 0) t.progres = 0; if (t.progres > 100) t.progres = 100;
        daftarTugas.push_back(t); if (t.id >= nextTugasId) nextTugasId = t.id + 1;
    }
    return true;
}
void isiDataSimulasiAwalUsers() { daftarUser = { {"admin", hashPassword("1234"), "Mahasiswa Demo"} }; simpanUsers(); }
void isiDataSimulasiAwalTugas() {
    daftarTugas = { {1, "admin", "Final Projek C++", "Algoritma & Pemrograman", tanggalDenganOffset(2), 12.0, 4, 5, 40},
                    {2, "admin", "Resume Demokrasi & HAM", "Demokrasi & HAM", tanggalDenganOffset(3), 4.0, 2, 2, 25},
                    {3, "admin", "Latihan Struct & Array", "Algoritma & Pemrograman", tanggalDenganOffset(6), 6.0, 3, 3, 50} };
    nextTugasId = 4; simpanTugas();
}
