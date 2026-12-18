#define _CRT_SECURE_NO_WARNINGS
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ===================== KONFIGURASI =====================
const string FILE_USERS = "users.csv";
const string FILE_TUGAS = "tugas.csv";
const double TARGET_JAM_BELAJAR_MINGGU = 28.0; // 4 jam/hari x 7 hari
const int LEBAR = 58;

// ===================== STRUKTUR DATA =====================
struct User {
    string username;
    string passwordHash;
    string namaLengkap;
};

struct Tugas {
    int id;
    string owner;      // Username pemilik tugas
    string nama;
    string mataKuliah;
    string deadline;   // Format YYYY-MM-DD
    double estimasiJam;
    int bobotSks;      // Skala 1 - 6
    int kesulitan;     // Skala 1 - 5
    int progres;       // Skala 0 - 100 (%)
};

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

void cetakGaris(char ch = '-') {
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

// ===================== MODUL 1: LOGIN & REGISTER =====================
bool usernameAda(const string& username) {
    string target = keLower(trim(username));
    for (size_t i = 0; i < daftarUser.size(); i++) {
        if (keLower(daftarUser[i].username) == target) return true;
    }
    return false;
}

void aksiRegister() {
    cout << "\n";
    cetakGaris('=');
    cout << "                    DAFTAR AKUN BARU\n";
    cetakGaris('=');

    string uname;
    while (true) {
        uname = keLower(inputTeksWajib("Username (min 3 huruf, tanpa spasi): "));
        if (uname.empty()) return;
        if (uname.size() < 3) {
            cout << "  [!] Username minimal 3 karakter.\n";
        }
        else if (uname.find(' ') != string::npos ||
            uname.find('\t') != string::npos ||
            uname.find(',') != string::npos) {
            cout << "  [!] Username tidak boleh pakai spasi atau koma.\n";
        }
        else if (usernameAda(uname)) {
            cout << "  [!] Username sudah dipakai, pilih yang lain.\n";
        }
        else {
            break;
        }
    }

    string nama = inputTeksWajib("Nama Lengkap                       : ");
    if (nama.empty()) return;

    string pass;
    while (true) {
        cout << "Password (min 4 karakter)          : ";
        if (!bacaBaris(pass)) return;
        if (trim(pass).empty() || pass.size() < 4) {
            cout << "  [!] Password minimal 4 karakter.\n";
        }
        else {
            break;
        }
    }

    string konfirm;
    cout << "Ulangi Password                    : ";
    if (!bacaBaris(konfirm)) return;
    if (konfirm != pass) {
        cout << "[!] Konfirmasi password tidak cocok. Batal mendaftar.\n";
        return;
    }

    User u = { uname, hashPassword(pass), nama };
    daftarUser.push_back(u);
    simpanUsers();
    cout << "\n[OK] Akun '" << uname << "' berhasil dibuat! Silakan login.\n";
}

bool aksiLogin() {
    cout << "\n";
    cetakGaris('=');
    cout << "                        LOGIN\n";
    cetakGaris('=');
    cout << "(Akun demo -> username: admin | password: 1234)\n\n";

    int percobaan = 0;
    while (percobaan < 3) {
        string uname = keLower(inputTeksWajib("Username : "));
        if (uname.empty()) return false;

        cout << "Password : ";
        string pass;
        if (!bacaBaris(pass)) return false;

        string hPass = hashPassword(pass);
        for (size_t i = 0; i < daftarUser.size(); i++) {
            if (keLower(daftarUser[i].username) == uname &&
                daftarUser[i].passwordHash == hPass) {
                currentUser = daftarUser[i].username;
                currentNama = daftarUser[i].namaLengkap;
                cout << "\n[OK] Selamat datang, " << currentNama << "!\n";
                return true;
            }
        }

        percobaan++;
        cout << "[!] Username atau password salah. Sisa percobaan: "
            << (3 - percobaan) << "\n\n";
    }

    cout << "[!] Gagal login 3 kali. Kembali ke menu awal.\n";
    return false;
}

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

    for (size_t i = 0; i < data.size(); i++) {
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
    }
    else if (status == "PADAT") {
        cout << "Saran: Beban cukup padat. Jaga konsistensi belajar\n"
            << "       harian supaya tidak mepet deadline.\n";
    }
    else {
        cout << "Saran: Beban terkendali. Waktu luang bisa dipakai\n"
            << "       mencicil tugas dengan skor tertinggi.\n";
    }
    cetakGaris('=');
}

// ===================== MENU UTAMA & MAIN =====================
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