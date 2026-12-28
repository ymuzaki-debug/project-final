#include "modul1_auth.h"
#include "modul4_database.h"

#include <iostream>

using namespace std;

// ===================== MODUL 1: LOGIN & REGISTER =====================
bool usernameAda(string username) {
    string target = keLower(trim(username));
    for (int i = 0; i < (int)daftarUser.size(); i++) {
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
    for (;;) {
        uname = keLower(inputTeksWajib("Username (min 3 huruf, tanpa spasi): "));
        if (uname.empty()) return;

        if (uname.size() < 3) {
            cout << "  [!] Username minimal 3 karakter.\n";
        } else if (uname.find(' ') != string::npos ||
                   uname.find('\t') != string::npos ||
                   uname.find(',') != string::npos) {
            cout << "  [!] Username tidak boleh pakai spasi atau koma.\n";
        } else if (usernameAda(uname)) {
            cout << "  [!] Username sudah dipakai, pilih yang lain.\n";
        } else {
            break;
        }
    }

    string nama = inputTeksWajib("Nama Lengkap                       : ");
    if (nama.empty()) return;

    string pass;
    for (;;) {
        cout << "Password (min 4 karakter)          : ";
        if (!bacaBaris(pass)) return;
        if (trim(pass).empty() || pass.size() < 4) {
            cout << "  [!] Password minimal 4 karakter.\n";
        } else {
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

    for (int percobaan = 0; percobaan < 3; percobaan++) {
        string uname = keLower(inputTeksWajib("Username : "));
        if (uname.empty()) return false;

        cout << "Password : ";
        string pass;
        if (!bacaBaris(pass)) return false;

        string hPass = hashPassword(pass);
        for (int i = 0; i < (int)daftarUser.size(); i++) {
            if (keLower(daftarUser[i].username) == uname &&
                daftarUser[i].passwordHash == hPass) {
                currentUser = daftarUser[i].username;
                currentNama = daftarUser[i].namaLengkap;
                cout << "\n[OK] Selamat datang, " << currentNama << "!\n";
                return true;
            }
        }

        cout << "[!] Username atau password salah. Sisa percobaan: "
             << (2 - percobaan) << "\n\n";
    }

    cout << "[!] Gagal login 3 kali. Kembali ke menu awal.\n";
    return false;
}
