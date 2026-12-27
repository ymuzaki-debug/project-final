#include "modul4_database.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

// ===================== KONFIGURASI =====================
const string FILE_USERS = "users.csv";
const string FILE_TUGAS = "tugas.csv";
const double TARGET_JAM_BELAJAR_MINGGU = 28.0; // 4 jam/hari x 7 hari
const int LEBAR = 58;

// ===================== GLOBAL STATE =====================
vector<User> daftarUser;
vector<Tugas> daftarTugas;
int nextTugasId = 1;
string currentUser = "";
string currentNama = "";

// ===================== HELPER UMUM & VALIDASI =====================
string trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }
    size_t end = s.size();
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }
    return s.substr(start, end - start);
}

string keLower(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

string bersihkanCSV(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == ',') s[i] = ';';
        if (s[i] == '\r' || s[i] == '\n') s[i] = ' ';
    }
    return trim(s);
}

vector<string> splitCSV(const string& line) {
    vector<string> cols;
    stringstream ss(line);
    string field;
    while (getline(ss, field, ',')) {
        if (!field.empty() && field.back() == '\r') field.pop_back();
        cols.push_back(field);
    }
    if (!line.empty() && line.back() == ',') {
        cols.push_back("");
    }
    return cols;
}

string potongTeks(const string& s, size_t maxLen) {
    if (s.size() <= maxLen) return s;
    if (maxLen <= 2) return s.substr(0, maxLen);
    return s.substr(0, maxLen - 2) + "..";
}

void cetakGaris(char ch) {
    cout << string(LEBAR, ch) << "\n";
}

bool bacaBaris(string& out) {
    if (!getline(cin, out)) return false;
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
}

bool parseIntStrict(const string& s, int& out) {
    string t = trim(s);
    if (t.empty()) return false;
    stringstream ss(t);
    char sisa;
    if (!(ss >> out) || (ss >> sisa)) return false;
    return true;
}

bool parseDoubleStrict(const string& s, double& out) {
    string t = trim(s);
    if (t.empty()) return false;
    stringstream ss(t);
    char sisa;
    if (!(ss >> out) || (ss >> sisa)) return false;
    return isfinite(out);
}

string inputTeksWajib(const string& prompt) {
    while (true) {
        cout << prompt;
        string s;
        if (!bacaBaris(s)) return "";
        s = trim(s);
        if (!s.empty()) return s;
        cout << "  [!] Input tidak boleh kosong.\n";
    }
}

int inputIntRentang(const string& prompt, int minVal, int maxVal) {
    while (true) {
        cout << prompt;
        string s;
        if (!bacaBaris(s)) return minVal;
        int val = 0;
        if (parseIntStrict(s, val) && val >= minVal && val <= maxVal) {
            return val;
        }
        cout << "  [!] Masukkan angka bulat " << minVal << " sampai " << maxVal << ".\n";
    }
}

double inputDoublePositif(const string& prompt) {
    while (true) {
        cout << prompt;
        string s;
        if (!bacaBaris(s)) return 1.0;
        double val = 0.0;
        if (parseDoubleStrict(s, val) && val > 0.0) {
            return val;
        }
        cout << "  [!] Masukkan angka > 0 (pakai titik, misal 2.5).\n";
    }
}

void tekanEnter() {
    cout << "\nTekan Enter untuk lanjut...";
    string dummy;
    bacaBaris(dummy);
}

string tanggalDenganOffset(int offsetHari) {
    time_t now = time(nullptr);
    tm t = *localtime(&now);
    t.tm_hour = 0;
    t.tm_min = 0;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    t.tm_mday += offsetHari;
    mktime(&t);

    char buf[16];
    strftime(buf, sizeof(buf), "%Y-%m-%d", &t);
    return string(buf);
}

bool parseTanggal(const string& raw, tm& out) {
    string s = trim(raw);
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
    }

    int y = 0, m = 0, d = 0;
    if (!parseIntStrict(s.substr(0, 4), y)) return false;
    if (!parseIntStrict(s.substr(5, 2), m)) return false;
    if (!parseIntStrict(s.substr(8, 2), d)) return false;
    if (y < 1970 || y > 2100 || m < 1 || m > 12 || d < 1 || d > 31) return false;

    out = {};
    out.tm_year = y - 1900;
    out.tm_mon = m - 1;
    out.tm_mday = d;
    out.tm_hour = 0;
    out.tm_min = 0;
    out.tm_sec = 0;
    out.tm_isdst = -1;

    time_t tt = mktime(&out);
    if (tt == static_cast<time_t>(-1)) return false;
    return (out.tm_year + 1900 == y && out.tm_mon + 1 == m && out.tm_mday == d);
}

string inputTanggalValid(const string& prompt) {
    while (true) {
        string raw = inputTeksWajib(prompt);
        if (raw.empty()) return tanggalDenganOffset(1);
        tm dummy = {};
        if (parseTanggal(raw, dummy)) return trim(raw);
        cout << "  [!] Format salah. Pakai YYYY-MM-DD (misal "
            << tanggalDenganOffset(1) << ").\n";
    }
}

// ===================== MODUL 4: DATABASE CSV =====================
string hashPassword(const string& password) {
    // Hash FNV-1a 64-bit sederhana untuk kebutuhan pembelajaran
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < password.size(); i++) {
        hash ^= static_cast<unsigned char>(password[i]);
        hash *= 1099511628211ULL;
    }
    ostringstream oss;
    oss << hex << hash;
    return oss.str();
}

void simpanUsers() {
    ofstream file(FILE_USERS);
    if (!file.is_open()) {
        cout << "[!] Gagal menyimpan ke " << FILE_USERS << "\n";
        return;
    }
    file << "username,password_hash,nama_lengkap\n";
    for (size_t i = 0; i < daftarUser.size(); i++) {
        file << bersihkanCSV(daftarUser[i].username) << ","
            << bersihkanCSV(daftarUser[i].passwordHash) << ","
            << bersihkanCSV(daftarUser[i].namaLengkap) << "\n";
    }
}

bool loadUsers() {
    ifstream file(FILE_USERS);
    if (!file.is_open()) return false;

    daftarUser.clear();
    string line;
    bool barisPertama = true;
    while (getline(file, line)) {
        if (barisPertama) {
            barisPertama = false;
            continue;
        }
        if (trim(line).empty()) continue;
        vector<string> cols = splitCSV(line);
        if (cols.size() < 3) continue;

        User u;
        u.username = keLower(trim(cols[0]));
        u.passwordHash = trim(cols[1]);
        u.namaLengkap = trim(cols[2]);
        if (u.username.empty() || u.passwordHash.empty()) continue;
        daftarUser.push_back(u);
    }
    return true;
}

void simpanTugas() {
    ofstream file(FILE_TUGAS);
    if (!file.is_open()) {
        cout << "[!] Gagal menyimpan ke " << FILE_TUGAS << "\n";
        return;
    }
    file << "id,owner,nama,mata_kuliah,deadline,estimasi_jam,bobot_sks,kesulitan,progres\n";
    for (size_t i = 0; i < daftarTugas.size(); i++) {
        const Tugas& t = daftarTugas[i];
        file << t.id << ","
            << bersihkanCSV(t.owner) << ","
            << bersihkanCSV(t.nama) << ","
            << bersihkanCSV(t.mataKuliah) << ","
            << bersihkanCSV(t.deadline) << ","
            << fixed << setprecision(1) << t.estimasiJam << ","
            << t.bobotSks << ","
            << t.kesulitan << ","
            << t.progres << "\n";
    }
}

bool loadTugas() {
    ifstream file(FILE_TUGAS);
    if (!file.is_open()) return false;

    daftarTugas.clear();
    nextTugasId = 1;
    string line;
    bool barisPertama = true;
    while (getline(file, line)) {
        if (barisPertama) {
            barisPertama = false;
            if (line.find("owner") == string::npos) {
                cout << "[!] Format tugas.csv lama terdeteksi, membuat ulang data.\n";
                return false;
            }
            continue;
        }
        if (trim(line).empty()) continue;
        vector<string> cols = splitCSV(line);
        if (cols.size() < 9) continue;

        Tugas t;
        if (!parseIntStrict(cols[0], t.id)) continue;
        t.owner = keLower(trim(cols[1]));
        t.nama = trim(cols[2]);
        t.mataKuliah = trim(cols[3]);
        t.deadline = trim(cols[4]);
        if (!parseDoubleStrict(cols[5], t.estimasiJam) || t.estimasiJam < 0.0) continue;
        if (!parseIntStrict(cols[6], t.bobotSks)) continue;
        if (!parseIntStrict(cols[7], t.kesulitan)) continue;
        if (!parseIntStrict(cols[8], t.progres)) continue;

        if (t.progres < 0) t.progres = 0;
        if (t.progres > 100) t.progres = 100;

        daftarTugas.push_back(t);
        if (t.id >= nextTugasId) nextTugasId = t.id + 1;
    }
    return true;
}

void isiDataSimulasiAwalUsers() {
    daftarUser = {
        {"admin", hashPassword("1234"), "Mahasiswa Demo"}
    };
    simpanUsers();
}

void isiDataSimulasiAwalTugas() {
    daftarTugas = {
        {1, "admin", "Final Projek C++",       "Algoritma & Pemrograman", tanggalDenganOffset(2), 12.0, 4, 5, 40},
        {2, "admin", "Resume Demokrasi & HAM", "Demokrasi & HAM",         tanggalDenganOffset(3),  4.0, 2, 2, 25},
        {3, "admin", "Latihan Struct & Array", "Algoritma & Pemrograman", tanggalDenganOffset(6),  6.0, 3, 3, 50}
    };
    nextTugasId = 4;
    simpanTugas();
}
